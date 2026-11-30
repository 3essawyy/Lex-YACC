// main.cpp - Nova compiler driver (Phase 1: lexer + parser).
//
// Usage:  nova [--tokens] [file]   (reads stdin when no file is given)
//         --tokens  also print every token the lexer produces (stdout)
// Output: "parsed OK" (exit 0), or every lexical and syntax error, ordered by
//         line, on stderr (exit 1). Exit 2: bad usage or the file cannot be opened.

#include <cstdio>
#include <cstring>

#include "diag.hpp"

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
    const char *path = nullptr;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--tokens") == 0) dumpTokens = true;
        else if (argv[i][0] != '-' && !path) path = argv[i];
        else {
            std::fprintf(stderr, "usage: %s [--tokens] [source-file]\n", argv[0]);
            return 2;
        }
    }
    if (path) {
        yyin = std::fopen(path, "r");
        if (!yyin) {
            std::perror(path);
            return 2;
        }
    }

    int gaveUp = yyparse();   // nonzero: could not recover from an error
    if (path) std::fclose(yyin);
    std::fflush(stdout);      // token dump first, then the errors

    if (gaveUp || totalErrors() > 0) {
        printDiagnostics(stderr);
        std::fprintf(stderr, "parsing failed: %d error(s)\n", totalErrors());
        return 1;
    }
    std::puts("parsed OK");
    return 0;
}
