// symtab.cpp - scope tree, lookup and the printed table.
#include "symtab.hpp"

SymbolTable::SymbolTable() {
    scopes_.push_back(std::unique_ptr<Scope>(new Scope{0, "global", "global", nullptr, {}, {}}));
    current_ = scopes_.front().get();
}

Scope *SymbolTable::open(const std::string &kind, const std::string &name) {
    int id = static_cast<int>(scopes_.size());
    scopes_.push_back(std::unique_ptr<Scope>(new Scope{id, kind, name, current_, {}, {}}));
    current_ = scopes_.back().get();
    return current_;
}

// Variables that share a name (shadowing) get x, x#2, x#3 ... in the quads, so
// each quadruple operand refers to exactly one symbol.
std::string SymbolTable::uniqueName(const std::string &name) {
    int n = ++nameCount_[name];
    return n == 1 ? name : name + "#" + std::to_string(n);
}

Symbol *SymbolTable::detached(const std::string &name, SymKind kind,
                              const std::string &type, int line) {
    symbols_.push_back(std::make_unique<Symbol>());
    Symbol *s = symbols_.back().get();
    s->name = name;
    s->kind = kind;
    s->type = type;
    s->line = line;
    s->scope = current_;
    s->qname = name;
    current_->symbols.push_back(s);
    return s;
}

Symbol *SymbolTable::declare(const std::string &name, SymKind kind,
                             const std::string &type, int line) {
    if (current_->find(name)) return nullptr;
    Symbol *s = detached(name, kind, type, line);
    if (s->isStorage() && kind != SymKind::Field) s->qname = uniqueName(name);
    current_->byName[name] = s;
    return s;
}

ClassInfo *SymbolTable::addClass(const std::string &name) {
    if (classes_.count(name)) return nullptr;
    classOrder_.push_back(name);
    ClassInfo &info = classes_[name];
    info.name = name;
    return &info;
}

ClassInfo *SymbolTable::findClass(const std::string &name) {
    auto it = classes_.find(name);
    return it == classes_.end() ? nullptr : &it->second;
}

Symbol *SymbolTable::findMember(const std::string &cls, const std::string &member) {
    for (ClassInfo *c = findClass(cls); c; c = findClass(c->base)) {
        if (c->members)
            if (Symbol *s = c->members->find(member)) return s;
    }
    return nullptr;
}

bool SymbolTable::derivesFrom(const std::string &cls, const std::string &base) {
    for (ClassInfo *c = findClass(cls); c; c = findClass(c->base))
        if (c->name == base) return true;
    return false;
}

namespace {

const char *kindName(SymKind k) {
    switch (k) {
        case SymKind::Variable:    return "variable";
        case SymKind::Constant:    return "constant";
        case SymKind::Parameter:   return "parameter";
        case SymKind::Object:      return "object";
        case SymKind::Field:       return "attribute";
        case SymKind::Method:      return "method";
        case SymKind::Constructor: return "constructor";
        case SymKind::Function:    return "function";
        default:                   return "class";
    }
}

std::string details(const Symbol *s) {
    std::string out;
    auto add = [&out](const std::string &part) {
        if (!out.empty()) out += ", ";
        out += part;
    };
    if (s->isCallable()) {
        std::string sig = "(";
        for (size_t i = 0; i < s->params.size(); ++i) {
            const Node *p = s->params[i];
            if (i) sig += ", ";
            sig += p->type + " " + p->name;
            if (p->kids[0]) sig += "=" + (p->constValue.empty() ? std::string("?") : p->constValue);
        }
        add(sig + ")");
    }
    if (!s->owner.empty())
        add(s->access == Access::Private ? "private" : "public");
    if (s->isConst) add("const");
    if (!s->constValue.empty()) add("value=" + s->constValue);
    if (s->qname != s->name) add("quad name " + s->qname);
    return out;
}

}  // namespace

void SymbolTable::print(FILE *out) const {
    std::fprintf(out, "%-14s %-11s %-10s %-5s %-24s %-4s %-5s %-6s %s\n",
                 "Name", "Kind", "Type", "Line", "Scope", "Init", "Reads", "Writes", "Details");
    for (const auto &scope : scopes_) {
        std::string where = "#" + std::to_string(scope->id) + " " + scope->kind;
        if (scope->kind == "class" || scope->kind == "function") where += " " + scope->name;
        if (scope->parent && scope->kind == "block")
            where += " in #" + std::to_string(scope->parent->id);
        for (const Symbol *s : scope->symbols) {
            bool storage = s->isStorage();
            std::string type = s->type.empty() ? "-" : s->type;
            std::fprintf(out, "%-14s %-11s %-10s %-5d %-24s %-4s %-5s %-6s %s\n",
                         s->name.c_str(), kindName(s->kind), type.c_str(), s->line,
                         where.c_str(),
                         storage ? (s->initialized ? "yes" : "no") : "-",
                         storage || s->isCallable() ? std::to_string(s->reads).c_str() : "-",
                         storage ? std::to_string(s->writes).c_str() : "-",
                         details(s).c_str());
        }
    }
}
