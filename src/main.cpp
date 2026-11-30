// main.cpp - Nova compiler driver.
//
// Usage:  nova [--symbols] [--quads] [--tokens] [file]
//         (reads stdin without a file; without --symbols/--quads prints both
//         sections; --tokens also prints the token stream first)
// Output: errors and warnings on stderr; symbol table and quadruples on stdout.
// Exit:   0 compiled, 1 the program has errors, 2 bad usage / cannot open file.

#include <cstdio>
#include <cstring>
#include <string>

#include "ast.hpp"
#include "diag.hpp"
#include "quads.hpp"
#include "semantic.hpp"
#include "symtab.hpp"

extern int yyparse(void);
extern FILE *yyin;
extern int yylineno;
extern bool dumpTokens;   // parser.y

// Bison calls this only for internal failures (e.g. parser stack exhausted);
// ordinary syntax errors go through yyreport_syntax_error in parser.y.
void yyerror(const char *msg) {
    report(Diag::Syntax, yylineno, msg);
}

int main(int argc, char **argv) {
    bool wantSymbols = false, wantQuads = false;
    const char *path = nullptr;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--symbols") == 0) wantSymbols = true;
        else if (std::strcmp(argv[i], "--quads") == 0) wantQuads = true;
        else if (std::strcmp(argv[i], "--tokens") == 0) dumpTokens = true;
        else if (argv[i][0] != '-' && !path) path = argv[i];
        else {
            std::fprintf(stderr, "usage: %s [--symbols] [--quads] [--tokens] [source-file]\n", argv[0]);
            return 2;
        }
    }
    if (!wantSymbols && !wantQuads) wantSymbols = wantQuads = true;
    if (path) {
        yyin = std::fopen(path, "r");
        if (!yyin) {
            std::perror(path);
            return 2;
        }
    }

    int gaveUp = yyparse();          // nonzero: could not recover from an error
    if (path) std::fclose(yyin);
    if (dumpTokens) std::puts("");

    // A tree with syntax errors is incomplete, so checking it would only
    // produce false errors: stop here.
    if (gaveUp || totalErrors() > 0 || !astRoot) {
        printDiagnostics(stderr);
        std::fprintf(stderr, "compilation failed: %d error(s)\n", totalErrors());
        return 1;
    }

    SymbolTable table;
    analyze(astRoot, table);
    printDiagnostics(stderr);

    if (wantSymbols) {
        std::puts("== Symbol table ==");
        table.print(stdout);
    }
    if (totalErrors() > 0) {
        std::fflush(stdout);
        std::fprintf(stderr, "compilation failed: %d error(s), %d warning(s); "
                     "no quadruples generated\n", totalErrors(), warningCount());
        return 1;
    }
    if (wantQuads) {
        if (wantSymbols) std::puts("");
        std::puts("== Quadruples ==");
        printQuads(generateQuads(astRoot, table), stdout);
    }
    std::fflush(stdout);
    std::fprintf(stderr, "compiled OK: %d warning(s)\n", warningCount());
    return 0;
}
