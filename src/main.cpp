// main.cpp - Nova compiler driver (Phase 1: lexer + parser).
//
// Usage:  nova [file]      (reads stdin when no file is given)
// Output: "parsed OK" (exit 0), or error messages on stderr (exit 1).
//         Exit 2 if the file cannot be opened.

#include <cstdio>

extern int yyparse(void);
extern FILE *yyin;
extern int yylineno;
extern char *yytext;
extern int lex_errors;

// Called by the bison parser on a syntax error. With parse.error detailed,
// msg already says which token was unexpected and what was expected.
void yyerror(const char *msg) {
    if (yytext && yytext[0] != '\0')
        std::fprintf(stderr, "line %d: %s (near '%s')\n", yylineno, msg, yytext);
    else
        std::fprintf(stderr, "line %d: %s (at end of input)\n", yylineno, msg);
}

int main(int argc, char **argv) {
    if (argc > 2) {
        std::fprintf(stderr, "usage: %s [source-file]\n", argv[0]);
        return 2;
    }
    if (argc == 2) {
        yyin = std::fopen(argv[1], "r");
        if (!yyin) {
            std::perror(argv[1]);
            return 2;
        }
    }

    int syntax_failed = yyparse();  // 0 = the input matched the grammar

    if (argc == 2)
        std::fclose(yyin);

    if (syntax_failed || lex_errors > 0)
        return 1;
    std::puts("parsed OK");
    return 0;
}
