// quads.cpp - walks the annotated tree and emits quadruples.
//
// Every expression function returns the "place" holding its value: a literal,
// a variable's quad name, or a temporary $tN ('$' cannot appear in a Nova
// identifier, so temporaries never clash with variables).
//
// Layout of the output: class descriptions, then the top-level statements
// ending in HALT, then one FUNC ... ENDFUNC block per function and method.
#include "quads.hpp"

#include <cctype>
#include <set>

#include "types.hpp"

namespace {

class Generator {
public:
    explicit Generator(SymbolTable &t) : table(t) {}

    std::vector<Quad> run(Node *program) {
        for (Node *item : program->kids)
            if (item->kind == Kind::ClassDecl) describeClass(item);
        std::vector<Node *> later;
        for (Node *item : program->kids) {
            if (item->kind == Kind::ClassDecl || item->kind == Kind::FuncDef)
                later.push_back(item);
            else
                statement(item);
        }
        emit("HALT");
        for (Node *item : later) {
            if (item->kind == Kind::FuncDef) function(item, item->name);
            else classCode(item);
        }
        return code;
    }

private:
    struct Target {                 // where break / continue jump to
        std::string breakLabel, continueLabel;
    };

    // an assignable location: a variable, or attribute `name` of `object`
    struct Place {
        std::string object;         // "" for a plain variable
        std::string name;
    };

    SymbolTable &table;
    std::vector<Quad> code;
    std::vector<Target> targets;
    std::set<std::string> hasInit;  // classes with attribute initializers
    int temps = 0;
    int labels = 0;

    void emit(const std::string &op, const std::string &a = "",
              const std::string &b = "", const std::string &r = "") {
        code.push_back({op, a, b, r});
    }
    std::string temp() { return "$t" + std::to_string(++temps); }
    std::string label() { return "L" + std::to_string(++labels); }
    void place(const std::string &l) { emit("LABEL", l); }

    std::string unary(const std::string &op, const std::string &a) {
        std::string t = temp();
        emit(op, a, "", t);
        return t;
    }
    std::string binary(const std::string &op, const std::string &a, const std::string &b) {
        std::string t = temp();
        emit(op, a, b, t);
        return t;
    }

    // ===================== classes and functions =====================

    void describeClass(Node *n) {
        ClassInfo *c = table.findClass(n->name);
        emit("CLASS", n->name, c->base);
        for (const Symbol *s : c->members->symbols)
            if (s->kind == SymKind::Field) emit("FIELD", s->type, "", s->name);
        emit("ENDCLASS", n->name);
        for (Node *m : n->kids)
            if (m->kind == Kind::VarDecl)
                for (Node *d : m->kids)
                    if (d->kids[0]) hasInit.insert(n->name);
    }

    void classCode(Node *n) {
        if (hasInit.count(n->name)) {
            emit("FUNC", n->name + ".<init>");
            for (Node *m : n->kids)
                if (m->kind == Kind::VarDecl)
                    for (Node *d : m->kids)
                        if (d->kids[0]) emit("SETF", value(d->kids[0]), d->name, "this");
            emit("RET");
            emit("ENDFUNC", n->name + ".<init>");
        }
        for (Node *m : n->kids)
            if (m->kind == Kind::FuncDef || m->kind == Kind::CtorDef)
                function(m, n->name + "." + m->name);
    }

    void function(Node *n, const std::string &name) {
        emit("FUNC", name);
        for (Node *p : n->kids[0]->kids) emit("FPARAM", p->type, "", p->sym->qname);
        for (Node *s : n->kids[1]->kids) statement(s);
        if (code.back().op != "RET") emit("RET");
        emit("ENDFUNC", name);
    }

    // ===================== statements =====================

    void statement(Node *n) {
        switch (n->kind) {
            case Kind::VarDecl:
                for (Node *d : n->kids) {
                    std::string init = d->kids[0] ? value(d->kids[0]) : "";
                    emit("DECL", d->sym->type, "", d->sym->qname);
                    if (!init.empty()) emit("ASSIGN", init, "", d->sym->qname);
                }
                break;
            case Kind::ExprStmt: value(n->kids[0]); break;
            case Kind::Block:
                for (Node *s : n->kids) statement(s);
                break;
            case Kind::If:       ifStatement(n); break;
            case Kind::While:    whileStatement(n); break;
            case Kind::DoWhile:  postTestLoop(n, "JNZ"); break;   // again while true
            case Kind::Repeat:   postTestLoop(n, "JZ"); break;    // again until true
            case Kind::For:      forStatement(n); break;
            case Kind::Switch:   switchStatement(n); break;
            case Kind::Break:    emit("JMP", "", "", targets.back().breakLabel); break;
            case Kind::Continue:
                for (auto it = targets.rbegin(); it != targets.rend(); ++it)
                    if (!it->continueLabel.empty()) {
                        emit("JMP", "", "", it->continueLabel);
                        break;
                    }
                break;
            case Kind::Return:
                emit("RET", n->kids[0] ? value(n->kids[0]) : "");
                break;
            case Kind::Print:
                for (const std::string &p : values(n->kids, 0)) emit("PRINT", p);
                emit("PRINTLN");
                break;
            default: break;
        }
    }

    void ifStatement(Node *n) {
        std::string otherwise = label();
        emit("JZ", value(n->kids[0]), "", otherwise);
        statement(n->kids[1]);
        if (n->kids[2]) {
            std::string end = label();
            emit("JMP", "", "", end);
            place(otherwise);
            statement(n->kids[2]);
            place(end);
        } else {
            place(otherwise);
        }
    }

    void loopBody(Node *body, const std::string &breakTo, const std::string &continueTo) {
        targets.push_back({breakTo, continueTo});
        statement(body);
        targets.pop_back();
    }

    void whileStatement(Node *n) {
        std::string top = label(), end = label();
        place(top);
        emit("JZ", value(n->kids[0]), "", end);
        loopBody(n->kids[1], end, top);
        emit("JMP", "", "", top);
        place(end);
    }

    void postTestLoop(Node *n, const std::string &jumpBack) {
        std::string top = label(), test = label(), end = label();
        place(top);
        loopBody(n->kids[0], end, test);
        place(test);
        emit(jumpBack, value(n->kids[1]), "", top);
        place(end);
    }

    void forStatement(Node *n) {
        if (n->kids[0]) statement(n->kids[0]);
        std::string top = label(), step = label(), end = label();
        place(top);
        if (n->kids[1]) emit("JZ", value(n->kids[1]), "", end);
        loopBody(n->kids[3], end, step);
        place(step);
        if (n->kids[2]) value(n->kids[2]);
        emit("JMP", "", "", top);
        place(end);
    }

    // compare with every label first, then the case bodies in source order so
    // that falling through works
    void switchStatement(Node *n) {
        std::string subject = value(n->kids[0]);
        std::string end = label(), fallback = end;
        std::vector<std::string> starts;
        for (size_t i = 1; i < n->kids.size(); ++i) {
            Node *c = n->kids[i];
            starts.push_back(label());
            if (!c->kids[0]) fallback = starts.back();
            else emit("JNZ", binary("EQ", subject, c->kids[0]->constValue), "", starts.back());
        }
        emit("JMP", "", "", fallback);
        targets.push_back({end, ""});
        for (size_t i = 1; i < n->kids.size(); ++i) {
            place(starts[i - 1]);
            Node *c = n->kids[i];
            for (size_t k = 1; k < c->kids.size(); ++k) statement(c->kids[k]);
        }
        targets.pop_back();
        place(end);
    }

    // ===================== expressions =====================

    // value of an expression, including its implicit conversion
    std::string value(Node *e) {
        std::string v = raw(e);
        if (e->castTo.empty()) return v;
        std::string op = e->etype == "char" ? (e->castTo == "float" ? "CTOF" : "CTOI") : "ITOF";
        return unary(op, v);
    }

    static bool hasSideEffects(const Node *e) {
        if (!e) return false;
        if (e->kind == Kind::Assign || e->kind == Kind::Call || e->kind == Kind::New ||
            e->kind == Kind::PreIncDec || e->kind == Kind::PostIncDec)
            return true;
        for (const Node *k : e->kids)
            if (hasSideEffects(k)) return true;
        return false;
    }

    static bool isVariable(const std::string &p) {
        if (p.empty() || p == "this" || p == "true" || p == "false") return false;
        unsigned char c = p[0];
        return std::isalpha(c) || c == '_';
    }

    // Copy a variable into a temporary if code that runs later (but before the
    // value is used) could change it, as in  x + x++.
    std::string protect(const std::string &p, bool needed) {
        return needed && isVariable(p) ? unary("ASSIGN", p) : p;
    }

    // evaluate a list left to right
    std::vector<std::string> values(const std::vector<Node *> &list, size_t from) {
        std::vector<std::string> out;
        for (size_t i = from; i < list.size(); ++i) {
            bool later = false;
            for (size_t k = i + 1; k < list.size(); ++k) later = later || hasSideEffects(list[k]);
            out.push_back(protect(value(list[i]), later));
        }
        return out;
    }

    std::string raw(Node *e) {
        switch (e->kind) {
            case Kind::Literal: return e->text;
            case Kind::This:    return "this";
            case Kind::Ident:
                if (e->sym->kind == SymKind::Field) return field("this", e->name);
                return e->sym->qname;
            case Kind::Member:  return field(value(e->kids[0]), e->name);
            case Kind::Call:    return call(e);
            case Kind::New:     return creation(e);
            case Kind::Assign:  return assignment(e);
            case Kind::PreIncDec:  return incDec(e, false);
            case Kind::PostIncDec: return incDec(e, true);
            case Kind::Unary: {
                std::string v = value(e->kids[0]);
                if (e->text == "+") return v;
                return unary(e->text == "-" ? "NEG" : e->text == "!" ? "NOT" : "BNOT", v);
            }
            case Kind::Binary:  return binaryExpression(e);
            default:            return "";
        }
    }

    std::string field(const std::string &object, const std::string &name) {
        return binary("GETF", object, name);
    }

    static std::string opcode(const std::string &op) {
        if (op == "+") return "ADD";
        if (op == "-") return "SUB";
        if (op == "*") return "MUL";
        if (op == "/") return "DIV";
        if (op == "%") return "MOD";
        if (op == "&") return "BAND";
        if (op == "|") return "BOR";
        if (op == "^") return "BXOR";
        if (op == "<<") return "SHL";
        if (op == ">>") return "SHR";
        if (op == "<") return "LT";
        if (op == ">") return "GT";
        if (op == "<=") return "LE";
        if (op == ">=") return "GE";
        if (op == "==") return "EQ";
        return "NE";
    }

    std::string binaryExpression(Node *e) {
        Node *l = e->kids[0], *r = e->kids[1];
        if (e->text == "&&" || e->text == "||") {      // short circuit
            std::string result = temp(), done = label();
            emit("ASSIGN", value(l), "", result);
            emit(e->text == "&&" ? "JZ" : "JNZ", result, "", done);
            emit("ASSIGN", value(r), "", result);
            place(done);
            return result;
        }
        std::string a = protect(value(l), hasSideEffects(r));
        std::string b = value(r);
        if (e->text == "+" && e->etype == "string") return binary("CONCAT", a, b);
        return binary(opcode(e->text), a, b);
    }

    // evaluate the object part of an assignment target
    Place locate(Node *t, bool later) {
        if (t->kind == Kind::Member)
            return {protect(value(t->kids[0]), later), t->name};
        if (t->sym->kind == SymKind::Field) return {"this", t->name};
        return {"", t->sym->qname};
    }

    std::string load(const Place &p) {
        return p.object.empty() ? p.name : field(p.object, p.name);
    }

    void store(const Place &p, const std::string &v) {
        if (p.object.empty()) emit("ASSIGN", v, "", p.name);
        else emit("SETF", v, p.name, p.object);
    }

    std::string assignment(Node *e) {
        Node *t = e->kids[0], *v = e->kids[1];
        Place where = locate(t, hasSideEffects(v));
        std::string rhs = value(v);
        if (e->text == "=") {
            store(where, rhs);
            return where.object.empty() ? where.name : rhs;
        }
        std::string type = t->etype;
        std::string old = load(where);
        if (type == "char") old = unary("CTOI", old);
        std::string arithmetic = e->text.substr(0, e->text.size() - 1);
        std::string result = binary(type == "string" ? "CONCAT" : opcode(arithmetic), old, rhs);
        if (type == "char") result = unary("ITOC", result);
        store(where, result);
        return where.object.empty() ? where.name : result;
    }

    std::string incDec(Node *e, bool postfix) {
        Node *t = e->kids[0];
        Place where = locate(t, false);
        std::string type = t->etype;
        std::string old = load(where);
        std::string saved = postfix ? protect(old, true) : "";
        std::string work = type == "char" ? unary("CTOI", old) : old;
        std::string result = binary(e->text == "++" ? "ADD" : "SUB", work,
                                    type == "float" ? "1.0" : "1");
        if (type == "char") result = unary("ITOC", result);
        store(where, result);
        if (postfix) return saved;
        return where.object.empty() ? where.name : result;
    }

    // arguments of a call, with the omitted ones filled from the defaults
    std::vector<std::string> arguments(const Symbol *f, Node *e, size_t first) {
        std::vector<std::string> out = values(e->kids, first);
        for (size_t i = out.size(); i < f->params.size(); ++i)
            out.push_back(f->params[i]->constValue);
        return out;
    }

    void pass(const std::vector<std::string> &args) {
        for (const std::string &a : args) emit("PARAM", a);
    }

    std::string call(Node *e) {
        const Symbol *f = e->sym;
        Node *callee = e->kids[0];
        std::string result = f->type == "void" ? "" : temp();
        std::string count = std::to_string(f->params.size());
        if (f->kind == SymKind::Function) {
            pass(arguments(f, e, 1));
            emit("CALL", f->name, count, result);
        } else {
            bool later = false;
            for (size_t i = 1; i < e->kids.size(); ++i) later = later || hasSideEffects(e->kids[i]);
            std::string object = callee->kind == Kind::Member
                                     ? protect(value(callee->kids[0]), later) : "this";
            pass(arguments(f, e, 1));
            emit("CALLM", object, f->name + "/" + count, result);
        }
        return result;
    }

    static bool allDefaults(const Symbol *ctor) {
        for (const Node *p : ctor->params)
            if (!p->kids[0]) return false;
        return true;
    }

    void construct(const std::string &object, const Symbol *ctor,
                   const std::vector<std::string> &args) {
        pass(args);
        emit("CTOR", object, ctor->owner + "/" + std::to_string(args.size()));
    }

    // NEW allocates; then each class from the base down runs its attribute
    // initializers and its constructor.
    std::string creation(Node *e) {
        ClassInfo *c = table.findClass(e->name);
        std::vector<std::string> args;
        if (c->ctor) args = arguments(c->ctor, e, 0);
        std::string object = temp();
        emit("NEW", e->name, "", object);
        std::vector<ClassInfo *> chain;
        for (ClassInfo *k = c; k; k = table.findClass(k->base)) chain.insert(chain.begin(), k);
        for (ClassInfo *k : chain) {
            if (hasInit.count(k->name)) emit("INIT", object, k->name);
            if (!k->ctor) continue;
            if (k == c) {
                construct(object, k->ctor, args);
            } else if (allDefaults(k->ctor)) {
                std::vector<std::string> defaults;
                for (const Node *p : k->ctor->params) defaults.push_back(p->constValue);
                construct(object, k->ctor, defaults);
            }
        }
        return object;
    }
};

}  // namespace

std::vector<Quad> generateQuads(Node *program, SymbolTable &table) {
    return Generator(table).run(program);
}

void printQuads(const std::vector<Quad> &quads, FILE *out) {
    std::fprintf(out, "%-5s %-9s %-14s %-14s %s\n", "#", "Op", "Arg1", "Arg2", "Result");
    for (size_t i = 0; i < quads.size(); ++i) {
        const Quad &x = quads[i];
        std::fprintf(out, "%-5zu %-9s %-14s %-14s %s\n", i, x.op.c_str(),
                     x.arg1.empty() ? "-" : x.arg1.c_str(),
                     x.arg2.empty() ? "-" : x.arg2.c_str(),
                     x.result.empty() ? "-" : x.result.c_str());
    }
}
