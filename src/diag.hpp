// diag.hpp - one place that collects every error and warning, so they can be
// printed together, ordered by source line.
#ifndef NOVA_DIAG_HPP
#define NOVA_DIAG_HPP

#include <cstdio>
#include <string>

enum class Diag { Lexical, Syntax, Semantic, Warning };

void report(Diag kind, int line, const std::string &message);
int errorCount(Diag kind);
int totalErrors();               // everything except warnings
int warningCount();
void printDiagnostics(FILE *out);

#endif
