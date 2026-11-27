/*
 * parser.y - Nova syntax analyzer (bison).
 *
 * Phase 1: recognizes the whole language (no actions yet). Spec and the
 * reasoning behind each rule: docs/architecture/HLD.md section 4-5.
 *
 * Phase 2 (ADR-004): rules get %type <node> and actions that build an AST.
 */

%{
#include <cstdio>

int yylex(void);
void yyerror(const char *msg);
%}

/* error messages name the unexpected token and what was expected */
%define parse.error detailed

/* Token values set by the lexer (Phase 2 will add AST node pointers here). */
%union {
    int    ival;
    double fval;
    char   cval;
    char  *sval;
}

/* ---------- literals and identifiers ---------- */
%token <ival> INT_LIT
%token <fval> FLOAT_LIT
%token <cval> CHAR_LIT
%token <sval> STRING_LIT ID

/* ---------- keywords ---------- */
%token INT FLOAT BOOL CHAR STRING VOID CONST
%token CLASS PUBLIC PRIVATE THIS NEW
%token IF ELSE WHILE DO FOR REPEAT UNTIL SWITCH CASE DEFAULT
%token BREAK CONTINUE RETURN PRINT TRUE FALSE

/* ---------- multi-character operators ---------- */
%token INC DEC EQ NE LE GE AND OR SHL SHR
%token ADD_ASSIGN SUB_ASSIGN MUL_ASSIGN DIV_ASSIGN MOD_ASSIGN
%token AND_ASSIGN OR_ASSIGN XOR_ASSIGN SHL_ASSIGN SHR_ASSIGN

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

class_decl
    : CLASS ID base_opt '{' member_list '}'
    ;

base_opt
    : %empty
    | ':' ID                                /* single inheritance */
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
    ;

block
    : '{' stmt_list '}'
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
