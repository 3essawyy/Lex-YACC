// semantic.hpp - walks the syntax tree: fills the symbol table, checks the
// typing and scoping rules and annotates the tree for codegen.
#ifndef NOVA_SEMANTIC_HPP
#define NOVA_SEMANTIC_HPP

#include "ast.hpp"
#include "symtab.hpp"

void analyze(Node *program, SymbolTable &table);

#endif
