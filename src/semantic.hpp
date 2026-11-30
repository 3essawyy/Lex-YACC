// semantic.hpp - walks the syntax tree: fills the symbol table, checks the
// rules of ADR-006 (REQ-20 ... REQ-29) and annotates the tree for codegen.
#ifndef NOVA_SEMANTIC_HPP
#define NOVA_SEMANTIC_HPP

#include "ast.hpp"
#include "symtab.hpp"

void analyze(Node *program, SymbolTable &table);

#endif
