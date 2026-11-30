/*
 * parser.y - Nova syntax analyzer (bison).
 *
 * Phase 1: recognizes the whole language (no actions yet) and recovers from
 * syntax errors so that every error in a file is reported, not only the first.
 * Spec and the reasoning behind each rule: docs/architecture/HLD.md section 4-5, 8.
 *
 * Phase 2 (ADR-004): rules get %type <node> and actions that build an AST.
 */

%{
#include <cstdio>
#include <cstring>
#include <string>

#include "diag.hpp"

int yylex(void);
void yyerror(const char *msg);
%}

/* We write the syntax error messages ourselves (yyreport_syntax_error at the
 * end of this file): bison's "detailed" text plus a clear missing-';' case. */
%define parse.error custom
/* @n is the source position of the n-th symbol (lines set in lexer.l) */
%locations

/* Token values set by the lexer: the source spelling of the token. */
%union {
    char *sval;
}

/* The quoted names are what error messages and --tokens print. */

/* ---------- literals and identifiers ---------- */
%token <sval> INT_LIT "integer" FLOAT_LIT "float literal" CHAR_LIT "char literal"
%token <sval> STRING_LIT "string literal" ID "identifier"

/* ---------- keywords ---------- */
%token INT "int" FLOAT "float" BOOL "bool" CHAR "char" STRING "string" VOID "void" CONST "const"
%token CLASS "class" PUBLIC "public" PRIVATE "private" THIS "this" NEW "new"
%token IF "if" ELSE "else" WHILE "while" DO "do" FOR "for" REPEAT "repeat" UNTIL "until"
%token SWITCH "switch" CASE "case" DEFAULT "default"
%token BREAK "break" CONTINUE "continue" RETURN "return" PRINT "print" TRUE "true" FALSE "false"

/* ---------- multi-character operators ---------- */
%token INC "++" DEC "--" EQ "==" NE "!=" LE "<=" GE ">=" AND "&&" OR "||" SHL "<<" SHR ">>"
%token ADD_ASSIGN "+=" SUB_ASSIGN "-=" MUL_ASSIGN "*=" DIV_ASSIGN "/=" MOD_ASSIGN "%="
%token AND_ASSIGN "&=" OR_ASSIGN "|=" XOR_ASSIGN "^=" SHL_ASSIGN "<<=" SHR_ASSIGN ">>="

/* Dangling else: an `if` without else (IFX) ranks below ELSE, so the parser
 * shifts `else` and attaches it to the nearest `if`. Operator precedence is
 * encoded in the expression levels below, not with %left/%right. */
%precedence IFX
%precedence ELSE

/* Any shift/reduce or reduce/reduce conflict fails the build (ADR-005). */
%expect 0

%start program

%%

/* ======================= program ======================= */

program
    : %empty
    | program top_item
    ;

top_item
    : class_decl
    | func_def
    | stmt
    ;

/* ======================= types and declarations ======================= */

type_spec
    : INT | FLOAT | BOOL | CHAR | STRING | VOID
    | ID                                    /* class name */
    ;

decl_core
    : type_spec declarator_list
    | CONST type_spec declarator_list
    ;

var_decl
    : decl_core ';'
    ;

declarator_list
    : declarator
    | declarator_list ',' declarator
    ;

declarator
    : ID
    | ID '=' assign_expr
    ;

/* ======================= functions ======================= */

func_def
    : type_spec ID '(' params_opt ')' block
    ;

params_opt
    : %empty
    | param_list
    ;

param_list
    : param
    | param_list ',' param
    ;

param
    : type_spec ID
    | type_spec ID '=' assign_expr          /* default value */
    ;

/* ======================= classes ======================= */

/* The base class is written out in a second rule (not an optional base_opt):
 * with the `CLASS error` recovery rule, an empty base_opt would conflict. */
class_decl
    : CLASS ID '{' member_list '}'
    | CLASS ID ':' ID '{' member_list '}'   /* single inheritance */
    | CLASS error '{' member_list '}'       /* recovery: bad class header */
                                            { yyerrok; }
    ;

member_list
    : %empty
    | member_list member
    ;

member
    : access ':'                            /* C++-style section: public: */
    | access_opt var_decl                   /* field(s) */
    | access_opt func_def                   /* method */
    | access_opt ctor_def                   /* constructor */
    | error ';'                             /* recovery: bad member */
                                            { yyerrok; }
    ;

access
    : PUBLIC
    | PRIVATE
    ;

access_opt
    : %empty
    | access
    ;

ctor_def
    : ID '(' params_opt ')' block
    ;

/* ======================= statements ======================= */

stmt
    : var_decl
    | expr ';'
    | ';'                                   /* empty statement */
    | block
    | IF '(' expr ')' stmt %prec IFX
    | IF '(' expr ')' stmt ELSE stmt
    | WHILE '(' expr ')' stmt
    | DO stmt WHILE '(' expr ')' ';'
    | REPEAT stmt UNTIL '(' expr ')' ';'
    | FOR '(' for_init ';' expr_opt ';' expr_opt ')' stmt
    | SWITCH '(' expr ')' '{' case_list '}'
    | BREAK ';'
    | CONTINUE ';'
    | RETURN ';'
    | RETURN expr ';'
    | PRINT '(' args_opt ')' ';'
    /* ---- error recovery: report, skip to a safe token, keep parsing ---- */
    | error ';'                             { yyerrok; }
    | IF '(' error ')' stmt %prec IFX       { yyerrok; }
    | WHILE '(' error ')' stmt              { yyerrok; }
    | FOR '(' error ')' stmt                { yyerrok; }
    | SWITCH '(' error ')' block            { yyerrok; }
    ;

block
    : '{' stmt_list '}'
    | '{' stmt_list error '}'               /* recovery: junk before the closing brace */
                                            { yyerrok; }
    ;

stmt_list
    : %empty
    | stmt_list stmt
    ;

for_init
    : %empty
    | expr
    | decl_core                             /* for (int i = 0; ...) */
    ;

expr_opt
    : %empty
    | expr
    ;

case_list
    : %empty
    | case_list case_clause
    ;

case_clause
    : CASE expr ':' stmt_list
    | DEFAULT ':' stmt_list
    ;

/* ======================= expressions =======================
 * One nonterminal per precedence level, lowest first (E -> E + T | T).
 * Left recursion = left associative; assignment recurses right = right
 * associative. The assignment target is a unary_expr (ANSI C technique);
 * whether it is assignable is a Phase 2 semantic check.
 */

expr
    : assign_expr
    ;

assign_expr
    : or_expr
    | unary_expr assign_op assign_expr
    ;

assign_op
    : '=' | ADD_ASSIGN | SUB_ASSIGN | MUL_ASSIGN | DIV_ASSIGN | MOD_ASSIGN
    | AND_ASSIGN | OR_ASSIGN | XOR_ASSIGN | SHL_ASSIGN | SHR_ASSIGN
    ;

or_expr
    : and_expr
    | or_expr OR and_expr
    ;

and_expr
    : bor_expr
    | and_expr AND bor_expr
    ;

bor_expr
    : xor_expr
    | bor_expr '|' xor_expr
    ;

xor_expr
    : band_expr
    | xor_expr '^' band_expr
    ;

band_expr
    : eq_expr
    | band_expr '&' eq_expr
    ;

eq_expr
    : rel_expr
    | eq_expr EQ rel_expr
    | eq_expr NE rel_expr
    ;

rel_expr
    : shift_expr
    | rel_expr '<' shift_expr
    | rel_expr '>' shift_expr
    | rel_expr LE shift_expr
    | rel_expr GE shift_expr
    ;

shift_expr
    : add_expr
    | shift_expr SHL add_expr
    | shift_expr SHR add_expr
    ;

add_expr
    : mul_expr
    | add_expr '+' mul_expr
    | add_expr '-' mul_expr
    ;

mul_expr
    : unary_expr
    | mul_expr '*' unary_expr
    | mul_expr '/' unary_expr
    | mul_expr '%' unary_expr
    ;

unary_expr
    : postfix_expr
    | INC unary_expr
    | DEC unary_expr
    | '-' unary_expr
    | '+' unary_expr
    | '!' unary_expr
    | '~' unary_expr
    ;

postfix_expr
    : primary
    | postfix_expr INC
    | postfix_expr DEC
    | postfix_expr '.' ID                   /* member access */
    | postfix_expr '(' args_opt ')'         /* function / method call */
    ;

primary
    : ID
    | THIS
    | INT_LIT
    | FLOAT_LIT
    | CHAR_LIT
    | STRING_LIT
    | TRUE
    | FALSE
    | '(' expr ')'
    | NEW ID '(' args_opt ')'               /* object creation */
    ;

args_opt
    : %empty
    | arg_list
    ;

arg_list
    : assign_expr
    | arg_list ',' assign_expr
    ;

%%

/* ======================= tokens and syntax error messages ======================= */

int raw_yylex(void);              /* the flex scanner (YY_DECL in lexer.l) */
extern int yylineno;
extern char *yytext;

bool dumpTokens = false;          /* set by --tokens (main.cpp) */
static int prevTokenLine = 1;     /* line of the token before the lookahead */
static int curTokenLine = 1;      /* line of the lookahead token */
static int prevToken = 0;         /* the token before the lookahead */
static int curToken = 0;          /* the lookahead token */

/* The parser reads every token through this wrapper. It remembers the line of
 * the previous token (for the missing-';' message) and, with --tokens, prints
 * the token stream: line, token name, source text. */
int yylex(void) {
    int token = raw_yylex();
    prevTokenLine = curTokenLine;
    curTokenLine = yylineno;
    prevToken = curToken;
    curToken = token;
    if (dumpTokens)
        std::printf("%4d  %-16s %s\n", curTokenLine,
                    yysymbol_name(YYTRANSLATE(token)), token ? yytext : "");
    return token;
}

/* Called by bison on each syntax error (parse.error custom). */
static int yyreport_syntax_error(const yypcontext_t *ctx) {
    yysymbol_kind_t lookahead = yypcontext_token(ctx);
    yysymbol_kind_t expected[YYNTOKENS];
    int count = yypcontext_expected_tokens(ctx, expected, YYNTOKENS);
    if (count < 0) count = 0;

    bool semicolonFits = false;
    for (int i = 0; i < count; ++i)
        if (expected[i] == YYTRANSLATE(';')) semicolonFits = true;
    /* A ';' always fits where a statement may start (the empty statement),
     * so only blame a missing ';' after a token that can end a statement. */
    switch (prevToken) {
        case 0: case ';': case '{': case '}': case ':': case ELSE: case DO: case REPEAT:
            semicolonFits = false;
    }

    std::string where = lookahead == YYSYMBOL_YYEOF
        ? std::string("end of input")
        : std::string("'") + yytext + "'";

    /* A ';' would have been accepted and the bad token starts a new line (or
     * the file ends): the ';' is missing at the end of the previous token's
     * line, so report it there instead of on the line of the next token. */
    if (semicolonFits && (curTokenLine > prevTokenLine || lookahead == YYSYMBOL_YYEOF)) {
        report(Diag::Syntax, prevTokenLine, "missing ';' at end of line (before " + where + ")");
        return 0;
    }

    std::string msg = "unexpected ";
    msg += lookahead == YYSYMBOL_YYEMPTY ? "token" : yysymbol_name(lookahead);
    if (count > 0 && count <= 4) {        /* longer lists are noise, as in bison */
        msg += ", expecting ";
        for (int i = 0; i < count; ++i) {
            if (i) msg += " or ";
            msg += yysymbol_name(expected[i]);
        }
    }
    msg += lookahead == YYSYMBOL_YYEOF ? " (at end of input)" : " (near " + where + ")";
    report(Diag::Syntax, curTokenLine, msg);
    return 0;
}
