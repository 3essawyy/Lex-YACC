// ast.hpp - the syntax tree the parser builds (ADR-004).
//
// One node type for everything: `kind` says what it is, `kids` holds the
// children in the order listed beside each kind (a missing optional child is
// nullptr). The semantic pass adds annotations that the quad generator reads.
#ifndef NOVA_AST_HPP
#define NOVA_AST_HPP

#include <string>
#include <vector>

struct Symbol;

enum class Kind {
    Program,      // kids: top-level items
    ClassDecl,    // name, text = base class ("" if none); kids: members
    AccessLabel,  // access = Public/Private ("public:" section)
    VarDecl,      // type, isConst, access; kids: Declarator
    Declarator,   // name; kids: [init or nullptr]
    FuncDef,      // name, type = return type, access; kids: [ParamList, Block]
    CtorDef,      // name, access; kids: [ParamList, Block]
    ParamList,    // kids: Param
    Param,        // name, type; kids: [default or nullptr]

    Block,        // kids: statements
    ExprStmt,     // [expr]
    Empty,        // ";" (also what a statement with a syntax error becomes)
    If,           // [cond, then, else or nullptr]
    While,        // [cond, body]
    DoWhile,      // [body, cond]
    Repeat,       // [body, cond]   loops until cond is true
    For,          // [init or nullptr, cond or nullptr, step or nullptr, body]
    Switch,       // [expr, Case...]
    Case,         // [label or nullptr for default, statements...]
    Break,
    Continue,
    Return,       // [expr or nullptr]
    Print,        // kids: arguments

    Assign,       // text = "=", "+=", ...; [target, value]
    Binary,       // text = operator; [left, right]
    Unary,        // text = "-", "+", "!", "~"; [operand]
    PreIncDec,    // text = "++" or "--"; [target]
    PostIncDec,   // text = "++" or "--"; [target]
    Member,       // name = member; [object]
    Call,         // [callee, arguments...]
    Ident,        // name
    This,
    Literal,      // type, text = spelling in the source
    New           // name = class; kids: arguments
};

enum class Access { Default, Public, Private };

struct Node {
    Kind kind;
    int line = 0;
    std::string name;
    std::string text;
    std::string type;            // declared type, or literal type
    bool isConst = false;
    Access access = Access::Default;
    std::vector<Node *> kids;

    // ---- filled in by the semantic pass ----
    std::string etype;           // type of an expression
    std::string castTo;          // implicit conversion to apply ("" = none)
    std::string constValue;      // folded value of a case label / default arg
    Symbol *sym = nullptr;       // what an Ident/Member/Call/declaration refers to

    Node(Kind k, int ln) : kind(k), line(ln) {}

    Node *add(Node *child) {
        kids.push_back(child);
        return this;
    }
};

// All nodes live in one arena and are freed together at exit.
Node *makeNode(Kind kind, int line);

// Set by the parser when it reduces `program`.
extern Node *astRoot;

#endif
