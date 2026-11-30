// symtab.hpp - the symbol table (REQ-12): a tree of scopes, each holding its
// symbols. Scopes are kept after they close, so the whole table can be shown.
#ifndef NOVA_SYMTAB_HPP
#define NOVA_SYMTAB_HPP

#include <cstdio>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "ast.hpp"

enum class SymKind { Variable, Constant, Parameter, Object, Field, Method,
                     Constructor, Function, Class };

struct Scope;

struct Symbol {
    std::string name;
    SymKind kind;
    std::string type;            // variable type, or return type of a function
    int line = 0;
    Scope *scope = nullptr;
    std::string qname;           // unique name used in the quadruples
    bool isConst = false;
    Access access = Access::Default;
    bool initialized = false;    // has a value when declared
    int reads = 0;
    int writes = 0;
    std::string constValue;      // known compile-time value ("" if none)
    std::vector<Node *> params;  // functions, methods, constructors
    std::string owner;           // class that declares this member

    bool isCallable() const {
        return kind == SymKind::Function || kind == SymKind::Method ||
               kind == SymKind::Constructor;
    }
    bool isStorage() const { return !isCallable() && kind != SymKind::Class; }
};

struct Scope {
    int id;
    std::string kind;            // global, class, function, block
    std::string name;
    Scope *parent;
    std::vector<Symbol *> symbols;           // in declaration order
    std::map<std::string, Symbol *> byName;

    Symbol *find(const std::string &n) const {
        auto it = byName.find(n);
        return it == byName.end() ? nullptr : it->second;
    }
};

struct ClassInfo {
    std::string name;
    std::string base;            // "" if none
    Scope *members = nullptr;
    Symbol *symbol = nullptr;
    Symbol *ctor = nullptr;      // nullptr = only the implicit constructor
    Node *node = nullptr;
};

class SymbolTable {
public:
    SymbolTable();

    Scope *global() const { return scopes_.front().get(); }
    Scope *current() const { return current_; }
    Scope *open(const std::string &kind, const std::string &name);
    void enter(Scope *scope) { current_ = scope; }   // re-enter a class scope
    void close() { current_ = current_->parent; }

    // Declares in the current scope. Returns nullptr if the name already
    // exists in that scope.
    Symbol *declare(const std::string &name, SymKind kind,
                    const std::string &type, int line);
    // A symbol that is not entered under its name (constructors).
    Symbol *detached(const std::string &name, SymKind kind,
                     const std::string &type, int line);

    ClassInfo *addClass(const std::string &name);
    ClassInfo *findClass(const std::string &name);
    // Searches a class and its base classes.
    Symbol *findMember(const std::string &cls, const std::string &member);
    bool derivesFrom(const std::string &cls, const std::string &base);
    const std::vector<std::string> &classOrder() const { return classOrder_; }

    const std::vector<std::unique_ptr<Scope>> &scopes() const { return scopes_; }
    void print(FILE *out) const;

private:
    std::string uniqueName(const std::string &name);

    std::vector<std::unique_ptr<Scope>> scopes_;
    std::vector<std::unique_ptr<Symbol>> symbols_;
    std::map<std::string, ClassInfo> classes_;
    std::vector<std::string> classOrder_;
    std::map<std::string, int> nameCount_;
    Scope *current_;
};

#endif
