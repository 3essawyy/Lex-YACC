// semantic.cpp - the semantic analyzer. Rules: docs/ws/decisions.md (ADR-006).
//
// Two passes over the tree:
//   1. declare every class, class member and function, so they can be used
//      before their definition appears in the file;
//   2. walk the program in source order: declare variables, check types and
//      names, and track which variables have a value ("flow").
#include "semantic.hpp"

#include <cstdio>
#include <cstdlib>
#include <set>

#include "diag.hpp"
#include "types.hpp"

namespace {

// Which variables have a value at the current point of the program.
struct Flow {
    std::set<Symbol *> definite;   // assigned on every path to here
    std::set<Symbol *> possible;   // assigned on at least one path
    bool live = true;              // false after return / break / continue
};

Flow merge(const Flow &a, const Flow &b) {
    if (!a.live && !b.live) return a;
    if (!a.live) return b;
    if (!b.live) return a;
    Flow out;
    for (Symbol *s : a.definite)
        if (b.definite.count(s)) out.definite.insert(s);
    out.possible = a.possible;
    out.possible.insert(b.possible.begin(), b.possible.end());
    return out;
}

Flow dead() {
    Flow f;
    f.live = false;
    return f;
}

// Where a break / continue sends the flow.
struct Jumps {
    bool isLoop;
    Flow breaks = dead();
    Flow continues = dead();
};

std::string q(const std::string &s) { return "'" + s + "'"; }

class Analyzer {
public:
    explicit Analyzer(SymbolTable &t) : table(t) {}

    void run(Node *program) {
        collectAssignedInFunctions(program, false);
        declareClasses(program);
        declareFunctions(program);
        for (Node *item : program->kids) {
            if (item->kind == Kind::ClassDecl) classBody(item);
            else if (item->kind == Kind::FuncDef) functionBody(item);
            else statement(item);
        }
        unusedWarnings();
    }

private:
    SymbolTable &table;
    Flow flow;
    std::vector<Jumps> jumps;
    ClassInfo *currentClass = nullptr;
    Symbol *currentFunction = nullptr;        // nullptr at top level
    std::set<Symbol *> functionLocals;
    std::set<std::string> assignedInFunctions;
    std::set<Node *> rejected;                // duplicate declarations

    void error(int line, const std::string &msg) { report(Diag::Semantic, line, msg); }
    void warn(int line, const std::string &msg) { report(Diag::Warning, line, msg); }

    // ===================== pass 1: classes and functions =====================

    // Globals that some function assigns: a call may initialize them, so
    // "used before initialized" is not reported for them.
    void collectAssignedInFunctions(Node *n, bool inFunction) {
        if (!n) return;
        if (n->kind == Kind::FuncDef || n->kind == Kind::CtorDef) inFunction = true;
        if (inFunction && n->kind == Kind::Assign && n->kids[0]->kind == Kind::Ident)
            assignedInFunctions.insert(n->kids[0]->name);
        for (Node *k : n->kids) collectAssignedInFunctions(k, inFunction);
    }

    void declareClasses(Node *program) {
        std::vector<ClassInfo *> classes;
        for (Node *item : program->kids) {
            if (item->kind != Kind::ClassDecl) continue;
            ClassInfo *info = table.addClass(item->name);
            if (!info) {
                error(item->line, "duplicate declaration of class " + q(item->name));
                rejected.insert(item);
                continue;
            }
            info->node = item;
            info->base = item->text;
            info->symbol = table.declare(item->name, SymKind::Class, "", item->line);
            item->sym = info->symbol;
            classes.push_back(info);
        }
        for (ClassInfo *c : classes) {          // base classes must exist
            if (c->base.empty()) continue;
            if (!table.findClass(c->base)) {
                error(c->node->line, "undeclared base class " + q(c->base));
                c->base.clear();
                continue;
            }
            std::set<std::string> seen{c->name};
            for (ClassInfo *b = table.findClass(c->base); b; b = table.findClass(b->base))
                if (!seen.insert(b->name).second) {
                    error(c->node->line, "circular inheritance involving class " + q(c->name));
                    c->base.clear();
                    break;
                }
        }
        for (ClassInfo *c : classes) declareMembers(c);
    }

    void declareMembers(ClassInfo *c) {
        if (c->members) return;
        if (ClassInfo *base = table.findClass(c->base)) declareMembers(base);
        c->members = table.open("class", c->name);
        Access section = Access::Public;
        for (Node *m : c->node->kids) {
            if (m->kind == Kind::AccessLabel) {
                section = m->access;
                continue;
            }
            Access access = m->access == Access::Default ? section : m->access;
            if (m->kind == Kind::VarDecl) {
                checkDeclaredType(m->type, m->line, "attribute");
                for (Node *d : m->kids) declareField(c, m, d, access);
            } else if (m->kind == Kind::FuncDef) {
                declareMethod(c, m, access);
            } else if (m->kind == Kind::CtorDef) {
                declareCtor(c, m, access);
            }
        }
        table.close();
    }

    void declareField(ClassInfo *c, Node *decl, Node *d, Access access) {
        if (!c->base.empty() && table.findMember(c->base, d->name)) {
            error(d->line, "attribute " + q(d->name) + " is already declared in a base class");
            rejected.insert(d);
            return;
        }
        Symbol *s = table.declare(d->name, SymKind::Field, decl->type, d->line);
        if (!s) {
            error(d->line, "duplicate member " + q(d->name) + " in class " + q(c->name));
            rejected.insert(d);
            return;
        }
        s->isConst = decl->isConst;
        s->access = access;
        s->owner = c->name;
        s->initialized = d->kids[0] != nullptr;
        d->sym = s;
    }

    void declareMethod(ClassInfo *c, Node *m, Access access) {
        checkReturnType(m->type, m->line);
        checkParams(m);
        if (m->name == c->name) {
            error(m->line, "a method cannot have the same name as its class " + q(c->name) +
                  " (a constructor has no return type)");
            rejected.insert(m);
            return;
        }
        Symbol *inherited = c->base.empty() ? nullptr : table.findMember(c->base, m->name);
        Symbol *s = table.declare(m->name, SymKind::Method, m->type, m->line);
        if (!s) {
            error(m->line, "duplicate member " + q(m->name) + " in class " + q(c->name));
            rejected.insert(m);
            return;
        }
        s->access = access;
        s->owner = c->name;
        s->params = m->kids[0]->kids;
        m->sym = s;
        if (inherited && (inherited->kind != SymKind::Method || !sameSignature(inherited, s)))
            error(m->line, "method " + q(m->name) +
                  " does not match the signature of the inherited member");
    }

    static bool sameSignature(const Symbol *a, const Symbol *b) {
        if (a->type != b->type || a->params.size() != b->params.size()) return false;
        for (size_t i = 0; i < a->params.size(); ++i)
            if (a->params[i]->type != b->params[i]->type) return false;
        return true;
    }

    void declareCtor(ClassInfo *c, Node *m, Access access) {
        if (m->name != c->name) {
            error(m->line, "constructor name " + q(m->name) + " does not match class " +
                  q(c->name) + " (a method needs a return type)");
            rejected.insert(m);
            return;
        }
        checkParams(m);
        if (c->ctor) {
            error(m->line, "duplicate constructor in class " + q(c->name));
            rejected.insert(m);
            return;
        }
        Symbol *s = table.detached(m->name, SymKind::Constructor, "", m->line);
        s->access = access;
        s->owner = c->name;
        s->params = m->kids[0]->kids;
        c->ctor = s;
        m->sym = s;
    }

    void declareFunctions(Node *program) {
        for (Node *item : program->kids) {
            if (item->kind != Kind::FuncDef) continue;
            checkReturnType(item->type, item->line);
            checkParams(item);
            Symbol *s = table.declare(item->name, SymKind::Function, item->type, item->line);
            if (!s) {
                error(item->line, "redeclaration of " + q(item->name));
                rejected.insert(item);
                continue;
            }
            s->params = item->kids[0]->kids;
            item->sym = s;
        }
    }

    void checkDeclaredType(const std::string &type, int line, const std::string &what) {
        if (type == "void") error(line, "a " + what + " cannot have type void");
        else if (!isBuiltin(type) && !table.findClass(type))
            error(line, "undeclared class " + q(type));
    }

    void checkReturnType(const std::string &type, int line) {
        if (!isBuiltin(type) && !table.findClass(type))
            error(line, "undeclared class " + q(type));
    }

    void checkParams(Node *func) {
        bool defaulted = false;
        for (Node *p : func->kids[0]->kids) {
            checkDeclaredType(p->type, p->line, "parameter");
            if (p->kids[0]) defaulted = true;
            else if (defaulted)
                error(p->line, "parameter " + q(p->name) +
                      " without a default value follows one with a default value");
        }
    }

    // ===================== pass 2: bodies =====================

    void classBody(Node *n) {
        if (rejected.count(n)) return;
        ClassInfo *c = table.findClass(n->name);
        currentClass = c;
        table.enter(c->members);
        Flow outer = flow;
        for (Node *m : n->kids) {
            if (rejected.count(m)) continue;
            if (m->kind == Kind::VarDecl) {
                for (Node *d : m->kids) {
                    if (rejected.count(d)) continue;
                    if (m->isConst && !d->kids[0])
                        error(d->line, "constant " + q(d->name) + " needs an initial value");
                    if (!d->kids[0]) continue;
                    flow = Flow();
                    expression(d->kids[0]);
                    requireAssignable(m->type, d->kids[0], d->line,
                                      "initialize attribute " + q(d->name));
                    d->sym->writes++;
                }
            } else if (m->kind == Kind::FuncDef || m->kind == Kind::CtorDef) {
                functionBody(m);
            }
        }
        flow = outer;
        table.close();
        currentClass = nullptr;
    }

    void functionBody(Node *n) {
        if (rejected.count(n)) return;
        Symbol *f = n->sym;
        for (Node *p : f->params) defaultValue(p);

        Flow outerFlow = flow;
        std::vector<Jumps> outerJumps;
        outerJumps.swap(jumps);
        flow = Flow();
        currentFunction = f;
        functionLocals.clear();

        table.open("function", f->owner.empty() ? f->name : f->owner + "." + f->name);
        for (Node *p : f->params) {
            Symbol *s = table.declare(p->name, SymKind::Parameter, p->type, p->line);
            if (!s) {
                error(p->line, "duplicate parameter " + q(p->name));
                continue;
            }
            s->initialized = true;
            p->sym = s;
            functionLocals.insert(s);
        }
        statements(n->kids[1]->kids, 0);      // body shares the parameter scope
        if (flow.live && n->kind == Kind::FuncDef && f->type != "void")
            warn(n->line, "function " + q(f->name) +
                 " can reach its end without returning a value");
        table.close();

        currentFunction = nullptr;
        flow = outerFlow;
        jumps.swap(outerJumps);
    }

    void defaultValue(Node *p) {
        Node *value = p->kids[0];
        if (!value) return;
        expression(value);
        requireAssignable(p->type, value, p->line, "use as default of " + q(p->name));
        if (value->etype == ERROR_TYPE) return;
        p->constValue = constantOf(value);
        if (p->constValue.empty())
            error(p->line, "default value of " + q(p->name) + " must be a constant");
    }

    void statements(const std::vector<Node *> &list, size_t from) {
        bool warned = false;
        for (size_t i = from; i < list.size(); ++i) {
            if (!flow.live && !warned && list[i]->kind != Kind::Empty) {
                warn(list[i]->line, "unreachable code");
                warned = true;
            }
            statement(list[i]);
        }
    }

    // body of if / loops: always a new scope
    void body(Node *n) {
        table.open("block", "");
        if (n->kind == Kind::Block) statements(n->kids, 0);
        else statement(n);
        table.close();
    }

    void condition(Node *e, const std::string &construct) {
        expression(e);
        if (e->etype != "bool" && e->etype != ERROR_TYPE)
            error(e->line, "condition of " + q(construct) + " must be bool, not " + e->etype);
    }

    static bool alwaysTrue(const Node *e) {
        return !e || (e->kind == Kind::Literal && e->text == "true");
    }

    void statement(Node *n) {
        switch (n->kind) {
            case Kind::VarDecl:  declaration(n); break;
            case Kind::ExprStmt: expression(n->kids[0]); break;
            case Kind::Empty:    break;
            case Kind::Block:    body(n); break;
            case Kind::If:       ifStatement(n); break;
            case Kind::While:    whileStatement(n); break;
            case Kind::DoWhile:
            case Kind::Repeat:   postTestLoop(n); break;
            case Kind::For:      forStatement(n); break;
            case Kind::Switch:   switchStatement(n); break;
            case Kind::Break:
                if (jumps.empty()) {
                    error(n->line, "'break' is only allowed inside a loop or switch");
                    break;
                }
                jumps.back().breaks = merge(jumps.back().breaks, flow);
                flow.live = false;
                break;
            case Kind::Continue: continueStatement(n); break;
            case Kind::Return:   returnStatement(n); break;
            case Kind::Print:
                for (Node *a : n->kids) {
                    expression(a);
                    if (a->etype == "void" || (!isBuiltin(a->etype) && a->etype != ERROR_TYPE))
                        error(a->line, "cannot print a value of type " + a->etype);
                }
                break;
            default: break;
        }
    }

    void declaration(Node *n) {
        checkDeclaredType(n->type, n->line, "variable");
        bool knownType = n->type != "void" && (isBuiltin(n->type) || table.findClass(n->type));
        for (Node *d : n->kids) {
            Node *init = d->kids[0];
            if (init) {                       // checked before the name exists
                expression(init);
                if (knownType)
                    requireAssignable(n->type, init, d->line, "initialize " + q(d->name));
            } else if (n->isConst) {
                error(d->line, "constant " + q(d->name) + " needs an initial value");
            }
            SymKind kind = n->isConst ? SymKind::Constant
                           : isBuiltin(n->type) ? SymKind::Variable : SymKind::Object;
            Symbol *s = table.declare(d->name, kind, knownType ? n->type : ERROR_TYPE, d->line);
            if (!s) {
                Symbol *first = table.current()->find(d->name);
                error(d->line, "redeclaration of " + q(d->name) +
                      " (first declared at line " + std::to_string(first->line) + ")");
                continue;
            }
            s->isConst = n->isConst;
            s->initialized = init != nullptr;
            d->sym = s;
            if (currentFunction) functionLocals.insert(s);
            if (init || n->isConst) {         // a bad const is already reported
                if (init) s->writes++;
                flow.definite.insert(s);
                flow.possible.insert(s);
                if (n->isConst && init && init->etype != ERROR_TYPE) s->constValue = constantOf(init);
            } else {
                // a loop body declares a fresh variable each time round
                flow.definite.erase(s);
                flow.possible.erase(s);
            }
        }
    }

    void ifStatement(Node *n) {
        condition(n->kids[0], "if");
        Flow before = flow;
        body(n->kids[1]);
        Flow thenFlow = flow;
        flow = before;
        if (n->kids[2]) body(n->kids[2]);
        flow = merge(thenFlow, flow);
    }

    // flow after a loop that tests before the body (while, for)
    void afterPreTestLoop(const Flow &before, const Flow &end, const Jumps &j, bool endless) {
        if (endless) {
            flow = j.breaks;
        } else {
            flow = merge(before, j.breaks);
        }
        flow.possible.insert(end.possible.begin(), end.possible.end());
    }

    void whileStatement(Node *n) {
        condition(n->kids[0], "while");
        Flow before = flow;
        jumps.push_back({true});
        body(n->kids[1]);
        Flow end = merge(flow, jumps.back().continues);
        Jumps j = jumps.back();
        jumps.pop_back();
        afterPreTestLoop(before, end, j, alwaysTrue(n->kids[0]));
    }

    void forStatement(Node *n) {
        table.open("block", "");
        if (n->kids[0]) statement(n->kids[0]);
        if (n->kids[1]) condition(n->kids[1], "for");
        Flow before = flow;
        jumps.push_back({true});
        body(n->kids[3]);
        flow = merge(flow, jumps.back().continues);
        if (n->kids[2]) {
            bool live = flow.live;
            flow.live = true;
            expression(n->kids[2]);
            flow.live = live;
        }
        Flow end = flow;
        Jumps j = jumps.back();
        jumps.pop_back();
        afterPreTestLoop(before, end, j, alwaysTrue(n->kids[1]));
        table.close();
    }

    // do { } while (c);   and   repeat { } until (c);
    void postTestLoop(Node *n) {
        bool repeat = n->kind == Kind::Repeat;
        jumps.push_back({true});
        body(n->kids[0]);
        flow = merge(flow, jumps.back().continues);
        condition(n->kids[1], repeat ? "until" : "while");
        Jumps j = jumps.back();
        jumps.pop_back();
        const Node *c = n->kids[1];
        bool endless = c->kind == Kind::Literal && c->text == (repeat ? "false" : "true");
        flow = endless ? j.breaks : merge(flow, j.breaks);
    }

    void continueStatement(Node *n) {
        for (auto it = jumps.rbegin(); it != jumps.rend(); ++it)
            if (it->isLoop) {
                it->continues = merge(it->continues, flow);
                flow.live = false;
                return;
            }
        error(n->line, "'continue' is only allowed inside a loop");
    }

    void switchStatement(Node *n) {
        Node *subject = n->kids[0];
        expression(subject);
        std::string type = subject->etype;
        if (type != "int" && type != "char" && type != "string" && type != "bool" &&
            type != ERROR_TYPE) {
            error(subject->line, "cannot switch on a value of type " + type);
            type = ERROR_TYPE;
        }
        Flow entry = flow;
        Flow fall = dead();
        bool hasDefault = false;
        std::set<std::string> labels;
        jumps.push_back({false});
        for (size_t i = 1; i < n->kids.size(); ++i) {
            Node *c = n->kids[i];
            flow = merge(entry, fall);
            Node *label = c->kids[0];
            if (!label) {
                if (hasDefault) error(c->line, "more than one 'default' in switch");
                hasDefault = true;
            } else {
                expression(label);
                if (type != ERROR_TYPE && label->etype != ERROR_TYPE) caseLabel(label, type, labels);
            }
            table.open("block", "");
            statements(c->kids, 1);
            table.close();
            fall = flow;
        }
        Jumps j = jumps.back();
        jumps.pop_back();
        flow = merge(fall, j.breaks);
        if (!hasDefault) flow = merge(flow, entry);
    }

    void caseLabel(Node *label, const std::string &type, std::set<std::string> &labels) {
        requireAssignable(type, label, label->line, "use as a case label of");
        if (label->etype == ERROR_TYPE) return;
        label->constValue = constantOf(label);
        if (label->constValue.empty()) {
            error(label->line, "case label must be a constant");
            return;
        }
        // compare by value: 'A' and 65 are the same label in an int switch
        std::string key = label->constValue;
        if (key[0] == '\'' && type != "char") key = std::to_string(charValue(key));
        if (!labels.insert(key).second)
            error(label->line, "duplicate case label " + label->constValue);
    }

    void returnStatement(Node *n) {
        Node *value = n->kids[0];
        if (value) expression(value);
        if (!currentFunction) {
            error(n->line, "'return' is only allowed inside a function");
            return;
        }
        if (currentFunction->kind == SymKind::Constructor) {
            if (value) error(n->line, "a constructor cannot return a value");
        } else if (currentFunction->type == "void") {
            if (value) error(n->line, "void function " + q(currentFunction->name) +
                             " cannot return a value");
        } else if (!value) {
            error(n->line, "function " + q(currentFunction->name) + " must return a value of type " +
                  currentFunction->type);
        } else {
            requireAssignable(currentFunction->type, value, n->line, "return from a function of type");
        }
        flow.live = false;
    }

    // ===================== expressions =====================

    // Can the value of `e` be stored where `target` is expected? Records the
    // widening conversion the quad generator has to emit.
    bool convertible(const std::string &target, Node *e) {
        const std::string &source = e->etype;
        if (source == ERROR_TYPE || target == ERROR_TYPE || source == target) return true;
        if (isNumeric(source) && isNumeric(target) && rank(source) < rank(target)) {
            e->castTo = target;
            return true;
        }
        return table.findClass(source) && table.findClass(target) &&
               table.derivesFrom(source, target);
    }

    void requireAssignable(const std::string &target, Node *e, int line, const std::string &what) {
        if (!convertible(target, e))
            error(line, "type mismatch: cannot " + what + " (" + target + ") with a value of type " +
                  e->etype);
    }

    Symbol *lookup(const std::string &name) {
        for (Scope *s = table.current(); s; s = s->parent) {
            Symbol *found = s->kind == "class" ? table.findMember(s->name, name) : s->find(name);
            if (found) return found;
        }
        return nullptr;
    }

    void canAccess(Symbol *member, int line) {
        if (member->access == Access::Private &&
            (!currentClass || currentClass->name != member->owner))
            error(line, q(member->name) + " is private in class " + q(member->owner));
    }

    void useValue(Symbol *s, int line) {
        s->reads++;
        if (s->kind == SymKind::Field || s->kind == SymKind::Parameter || !flow.live) return;
        if (flow.definite.count(s) || s->type == ERROR_TYPE) return;
        // a global used inside a function, or one a function may assign
        if (currentFunction && !functionLocals.count(s)) return;
        if (s->scope == table.global() && assignedInFunctions.count(s->name)) return;
        if (flow.possible.count(s))
            warn(line, q(s->name) + " may be used before being initialized");
        else
            error(line, q(s->name) + " is used before being initialized");
        flow.definite.insert(s);              // report once
    }

    std::string expression(Node *e) {
        e->etype = typeOf(e);
        return e->etype;
    }

    std::string typeOf(Node *e) {
        switch (e->kind) {
            case Kind::Literal: return e->type;
            case Kind::Ident:   return identifier(e);
            case Kind::This:
                if (!currentClass) {
                    error(e->line, "'this' is only allowed inside a class");
                    return ERROR_TYPE;
                }
                return currentClass->name;
            case Kind::Member:  return member(e);
            case Kind::Call:    return call(e);
            case Kind::New:     return creation(e);
            case Kind::Unary:   return unaryOp(e);
            case Kind::Binary:  return binaryOp(e);
            case Kind::Assign:  return assignment(e);
            case Kind::PreIncDec:
            case Kind::PostIncDec: return incDec(e);
            default: return ERROR_TYPE;
        }
    }

    std::string identifier(Node *e) {
        Symbol *s = lookup(e->name);
        if (!s) {
            error(e->line, "undeclared identifier " + q(e->name));
            return ERROR_TYPE;
        }
        e->sym = s;
        if (s->kind == SymKind::Class) {
            error(e->line, "class name " + q(e->name) + " used as a value");
            return ERROR_TYPE;
        }
        if (s->isCallable()) {
            error(e->line, "function " + q(e->name) + " used without calling it");
            return ERROR_TYPE;
        }
        canAccess(s, e->line);                // a base class's private member
        useValue(s, e->line);
        return s->type;
    }

    // type of the object in obj.name, or ERROR_TYPE
    std::string objectType(Node *e) {
        Node *object = e->kids[0];
        if (object->kind == Kind::Ident && !lookup(object->name)) {
            error(object->line, "undeclared object " + q(object->name));
            object->etype = ERROR_TYPE;
            return ERROR_TYPE;
        }
        std::string type = expression(object);
        if (type != ERROR_TYPE && !table.findClass(type)) {
            error(e->line, "'.' used on a value of type " + type + ", which is not an object");
            return ERROR_TYPE;
        }
        return type;
    }

    std::string member(Node *e) {
        std::string cls = objectType(e);
        if (cls == ERROR_TYPE) return ERROR_TYPE;
        Symbol *s = table.findMember(cls, e->name);
        if (!s) {
            error(e->line, "class " + q(cls) + " has no attribute " + q(e->name));
            return ERROR_TYPE;
        }
        e->sym = s;
        canAccess(s, e->line);
        if (s->kind == SymKind::Method) {
            error(e->line, "method " + q(e->name) + " used without calling it");
            return ERROR_TYPE;
        }
        s->reads++;
        return s->type;
    }

    std::string call(Node *e) {
        Node *callee = e->kids[0];
        Symbol *f = nullptr;
        if (callee->kind == Kind::Ident) {
            f = lookup(callee->name);
            if (!f) error(callee->line, "undeclared function " + q(callee->name));
            else if (!f->isCallable()) {
                f->reads++;
                error(callee->line, q(callee->name) + " is not a function");
                f = nullptr;
            } else {
                canAccess(f, callee->line);
            }
        } else if (callee->kind == Kind::Member) {
            std::string cls = objectType(callee);
            if (cls != ERROR_TYPE) {
                f = table.findMember(cls, callee->name);
                if (!f) error(callee->line, "class " + q(cls) + " has no method " + q(callee->name));
                else if (f->kind != SymKind::Method) {
                    error(callee->line, q(callee->name) + " is an attribute, not a method");
                    f = nullptr;
                } else {
                    canAccess(f, callee->line);
                }
            }
        } else {
            expression(callee);
            if (callee->etype != ERROR_TYPE) error(e->line, "this expression cannot be called");
        }
        for (size_t i = 1; i < e->kids.size(); ++i) expression(e->kids[i]);
        if (!f) return ERROR_TYPE;
        callee->sym = f;
        e->sym = f;
        f->reads++;
        arguments(f, e, 1, (f->kind == SymKind::Method ? "method " : "function ") + q(f->name));
        return f->type;
    }

    // number and types of the arguments (REQ-27)
    void arguments(Symbol *f, Node *e, size_t first, const std::string &what) {
        size_t given = e->kids.size() - first;
        size_t total = f->params.size();
        size_t required = 0;
        while (required < total && !f->params[required]->kids[0]) ++required;
        if (given < required || given > total) {
            std::string expected = required == total
                ? std::to_string(total)
                : std::to_string(required) + " to " + std::to_string(total);
            error(e->line, what + " expects " + expected + " argument(s), got " +
                  std::to_string(given));
            return;
        }
        for (size_t i = 0; i < given; ++i) {
            Node *a = e->kids[first + i];
            if (!convertible(f->params[i]->type, a))
                error(a->line, "argument " + std::to_string(i + 1) + " of " + what + " must be " +
                      f->params[i]->type + ", not " + a->etype);
        }
    }

    std::string creation(Node *e) {
        for (Node *a : e->kids) expression(a);
        ClassInfo *c = table.findClass(e->name);
        if (!c) {
            error(e->line, "undeclared class " + q(e->name));
            return ERROR_TYPE;
        }
        c->symbol->reads++;
        if (c->ctor) {
            e->sym = c->ctor;
            c->ctor->reads++;
            canAccess(c->ctor, e->line);
            arguments(c->ctor, e, 0, "constructor " + q(e->name));
        } else if (!e->kids.empty()) {
            error(e->line, "class " + q(e->name) + " has no constructor that takes arguments");
        }
        return e->name;
    }

    std::string badOperands(Node *e, const std::string &types) {
        error(e->line, "operator " + q(e->text) + " cannot be applied to " + types);
        return ERROR_TYPE;
    }

    // widen both sides of an operator to the type it works in
    static void widen(Node *e, const std::string &type) {
        if (e->etype != type && isNumeric(e->etype)) e->castTo = type;
    }

    std::string unaryOp(Node *e) {
        Node *v = e->kids[0];
        std::string t = expression(v);
        if (t == ERROR_TYPE) return t;
        if (e->text == "!") return t == "bool" ? "bool" : badOperands(e, t);
        if (e->text == "~") {
            if (!isIntegral(t)) return badOperands(e, t);
            widen(v, "int");
            return "int";
        }
        if (!isNumeric(t)) return badOperands(e, t);
        std::string result = promote(t, t);
        widen(v, result);
        return result;
    }

    std::string binaryOp(Node *e) {
        Node *l = e->kids[0], *r = e->kids[1];
        const std::string &op = e->text;
        bool logical = op == "&&" || op == "||";
        std::string a = expression(l);
        Flow beforeRight = flow;
        std::string b = expression(r);
        if (logical) flow.definite = beforeRight.definite;   // right side may be skipped
        bool comparison = op == "==" || op == "!=" || op == "<" || op == ">" ||
                          op == "<=" || op == ">=";
        if (a == ERROR_TYPE || b == ERROR_TYPE)
            return comparison || logical ? "bool" : ERROR_TYPE;
        std::string both = a + " and " + b;

        if (logical) return a == "bool" && b == "bool" ? "bool" : badOperands(e, both);
        if (op == "==" || op == "!=") {
            if (isNumeric(a) && isNumeric(b)) {
                widen(l, promote(a, b));
                widen(r, promote(a, b));
                return "bool";
            }
            bool objects = table.findClass(a) && table.findClass(b) &&
                           (table.derivesFrom(a, b) || table.derivesFrom(b, a));
            if (objects || (a == b && (a == "bool" || a == "string"))) return "bool";
            return badOperands(e, both);
        }
        if (op == "+" && a == "string" && b == "string") return "string";
        bool integerOnly = op == "%" || op == "&" || op == "|" || op == "^" ||
                           op == "<<" || op == ">>";
        if (integerOnly ? !(isIntegral(a) && isIntegral(b)) : !(isNumeric(a) && isNumeric(b)))
            return badOperands(e, both);
        std::string type = promote(a, b);
        widen(l, type);
        widen(r, type);
        if ((op == "/" || op == "%") && isZero(r)) error(e->line, "division by zero");
        return comparison ? "bool" : type;
    }

    bool isZero(Node *e) {
        std::string v = constantOf(e);
        if (v.empty() || v[0] == '\'' || v[0] == '"' || v == "true" || v == "false") return false;
        return std::atof(v.c_str()) == 0.0;
    }

    // The target of =, +=, ++ ... must be a variable or an attribute that is
    // not constant. `reads` is true when the old value is used too.
    std::string target(Node *t, bool reads, const std::string &op) {
        Symbol *s = nullptr;
        if (t->kind == Kind::Ident) {
            s = lookup(t->name);
            if (!s) {
                error(t->line, "undeclared identifier " + q(t->name));
                return t->etype = ERROR_TYPE;
            }
            if (!s->isStorage()) {
                error(t->line, "cannot assign to " + q(t->name) + ", it is not a variable");
                return t->etype = ERROR_TYPE;
            }
            t->sym = s;
            canAccess(s, t->line);
            if (reads) useValue(s, t->line);
        } else if (t->kind == Kind::Member) {
            std::string cls = objectType(t);
            if (cls == ERROR_TYPE) return t->etype = ERROR_TYPE;
            s = table.findMember(cls, t->name);
            if (!s || s->kind != SymKind::Field) {
                error(t->line, "class " + q(cls) + " has no attribute " + q(t->name));
                return t->etype = ERROR_TYPE;
            }
            t->sym = s;
            canAccess(s, t->line);
            if (reads) s->reads++;
        } else {
            expression(t);
            error(t->line, "operator " + q(op) + " needs a variable or attribute to modify");
            return t->etype = ERROR_TYPE;
        }
        if (s->isConst)
            error(t->line, "cannot modify constant " + q(s->name));
        return t->etype = s->type;
    }

    void assigned(Node *t) {
        if (!t->sym) return;
        t->sym->writes++;
        if (t->kind == Kind::Ident && t->sym->kind != SymKind::Field) {
            flow.definite.insert(t->sym);
            flow.possible.insert(t->sym);
        }
    }

    std::string assignment(Node *e) {
        Node *t = e->kids[0], *v = e->kids[1];
        const std::string &op = e->text;
        if (op == "=") {
            expression(v);
            std::string type = target(t, false, op);
            std::string what = t->kind == Kind::Member ? "assign to attribute " + q(t->name)
                               : "assign to " + q(t->name);
            requireAssignable(type, v, e->line, what);
            assigned(t);
            return type;
        }
        std::string type = target(t, true, op);
        std::string value = expression(v);
        assigned(t);
        if (type == ERROR_TYPE || value == ERROR_TYPE) return type;
        std::string arithmetic = op.substr(0, op.size() - 1);
        bool ok;
        if (arithmetic == "+" && type == "string") {
            ok = value == "string";
        } else if (arithmetic == "+" || arithmetic == "-" || arithmetic == "*" ||
                   arithmetic == "/") {
            ok = isNumeric(type) && isNumeric(value) && rank(value) <= rank(type);
        } else {
            ok = isIntegral(type) && isIntegral(value) && rank(value) <= rank(type);
        }
        if (!ok) {
            badOperands(e, type + " and " + value);
            return type;
        }
        if (isNumeric(type)) widen(v, promote(type, value));
        if ((arithmetic == "/" || arithmetic == "%") && isZero(v)) error(e->line, "division by zero");
        return type;
    }

    std::string incDec(Node *e) {
        Node *t = e->kids[0];
        std::string type = target(t, true, e->text);
        assigned(t);
        if (type != ERROR_TYPE && !isNumeric(type)) return badOperands(e, type);
        return type;
    }

    // ===================== constants =====================

    static std::string spell(double v) {
        char buffer[40];
        std::snprintf(buffer, sizeof buffer, "%.15g", v);
        std::string s = buffer;
        if (s.find_first_of(".eEni") == std::string::npos) s += ".0";
        return s;
    }

    static std::string spell(long long v) {   // wrap to 32 bits like int
        return std::to_string(static_cast<int>(static_cast<unsigned long long>(v)));
    }

    static long long asInt(const std::string &v) {
        if (v[0] == '\'') return charValue(v);
        return std::atoll(v.c_str());
    }

    // Value of a compile-time constant after the implicit conversion on the
    // node, or "" if the expression is not constant.
    std::string constantOf(Node *e) {
        std::string v = rawConstant(e);
        if (v.empty() || e->castTo.empty()) return v;
        if (e->castTo == "int") return spell(asInt(v));
        if (e->castTo == "float")
            return spell(v[0] == '\'' ? static_cast<double>(charValue(v)) : std::atof(v.c_str()));
        return v;
    }

    std::string rawConstant(Node *e) {
        if (e->kind == Kind::Literal) return e->text;
        if (e->kind == Kind::Ident)
            return e->sym && e->sym->isConst ? e->sym->constValue : "";
        if (e->kind == Kind::Unary) {
            std::string v = constantOf(e->kids[0]);
            if (v.empty()) return "";
            if (e->text == "!") return v == "true" ? "false" : "true";
            if (e->text == "~") return spell(~asInt(v));
            if (e->text == "+") return v;
            if (e->etype == "float") return spell(-std::atof(v.c_str()));
            return spell(-asInt(v));
        }
        if (e->kind != Kind::Binary) return "";
        std::string a = constantOf(e->kids[0]), b = constantOf(e->kids[1]);
        if (a.empty() || b.empty()) return "";
        const std::string &op = e->text;
        if (e->etype == "float") {
            double x = std::atof(a.c_str()), y = std::atof(b.c_str());
            if (op == "+") return spell(x + y);
            if (op == "-") return spell(x - y);
            if (op == "*") return spell(x * y);
            if (op == "/" && y != 0) return spell(x / y);
            return "";
        }
        if (e->etype == "int") {
            long long x = asInt(a), y = asInt(b);
            if (op == "+") return spell(x + y);
            if (op == "-") return spell(x - y);
            if (op == "*") return spell(x * y);
            if (op == "/" && y != 0) return spell(x / y);
            if (op == "%" && y != 0) return spell(x % y);
            if (op == "&") return spell(x & y);
            if (op == "|") return spell(x | y);
            if (op == "^") return spell(x ^ y);
            if (op == "<<" && y >= 0 && y < 32)
                return spell(static_cast<long long>(static_cast<unsigned long long>(x) << y));
            if (op == ">>" && y >= 0 && y < 32) return spell(x >> y);
        }
        return "";   // comparisons and string operators are not folded
    }

    // ===================== end of program =====================

    void unusedWarnings() {
        for (const auto &scope : table.scopes()) {
            for (const Symbol *s : scope->symbols) {
                // free functions only: a class's methods are its interface,
                // and `main` is a C habit that nothing has to call
                if (s->kind == SymKind::Function && s->reads == 0 && s->name != "main") {
                    warn(s->line, "function " + q(s->name) + " is never used");
                    continue;
                }
                if (!s->isStorage()|| s->kind == SymKind::Field || s->reads > 0 ||
                    s->type == ERROR_TYPE) continue;
                std::string what = s->kind == SymKind::Parameter ? "parameter "
                                   : s->kind == SymKind::Constant ? "constant "
                                   : s->kind == SymKind::Object ? "object " : "variable ";
                if (s->writes > 0 && !s->initialized)
                    warn(s->line, what + q(s->name) + " is assigned but its value is never used");
                else
                    warn(s->line, what + q(s->name) + " is never used");
            }
        }
    }
};

}  // namespace

void analyze(Node *program, SymbolTable &table) {
    Analyzer(table).run(program);
}
