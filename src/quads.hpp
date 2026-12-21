// quads.hpp - quadruple generation (REQ-13). The instruction set is listed in
// docs/ws/decisions.md (ADR-007) and in the report.
#ifndef NOVA_QUADS_HPP
#define NOVA_QUADS_HPP

#include <cstdio>
#include <string>
#include <vector>

#include "ast.hpp"
#include "symtab.hpp"

struct Quad {
    std::string op, arg1, arg2, result;   // "" = unused
};

// Only valid on a tree that passed the semantic analysis without errors.
std::vector<Quad> generateQuads(Node *program, SymbolTable &table);
void printQuads(const std::vector<Quad> &quads, FILE *out);

#endif
