/*
 * parser.y - Nova syntax analyzer (bison).
 *
 * Recognizes the language and builds the syntax tree (ast.hpp). The semantic
 * pass and the quadruple generator walk that tree afterwards.
 * Language summary: report, section 3.
 */

%code requires {
#include "ast.hpp"
}

%{
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "diag.hpp"

int yylex(void);
void yyerror(const char *msg);
%}

/* We write the syntax error messages ourselves (yyreport_syntax_error at the
 * end of this file): bison's "detailed" text plus a clear missing-';' case. */
%define parse.error custom
/* @n is the source position of the n-th symbol; used for line numbers */
%locations

%union {
    int         ival;
    double      fval;
    char       *sval;       /* owned: freed by the action that uses it */
    const char *op;         /* static operator spelling */
    Node       *node;
}

%code {
/* new node starting at the given line */
static Node *node(Kind kind, int line) { return makeNode(kind, line); }

/* copy a lexer string into the node's field and release it */
static std::string take(char *s) {
    std::string out(s);
    std::free(s);
    return out;
}

static Node *literal(int line, const char *type, const std::string &text) {
    Node *n = node(Kind::Literal, line);
    n->type = type;
    n->text = text;
    return n;
}

static Node *binary(int line, const char *op, Node *left, Node *right) {
    Node *n = node(Kind::Binary, line);
    n->text = op;
    return n->add(left)->add(right);
}

static Node *unary(int line, Kind kind, const char *op, Node *operand) {
    Node *n = node(kind, line);
    n->text = op;
    return n->add(operand);
}

/* move the children of `list` after the children already in `n` */
static Node *adopt(Node *n, Node *list) {
    n->kids.insert(n->kids.end(), list->kids.begin(), list->kids.end());
    return n;
}
}

/* strings thrown away during error recovery must still be freed */
%destructor { std::free($$); } <sval>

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

%type <sval> type_spec
%type <op>   assign_op
%type <ival> access access_opt
%type <node> program top_item class_decl member_list member ctor_def
%type <node> decl_core var_decl declarator_list declarator
%type <node> func_def params_opt param_list param
%type <node> stmt block stmt_list for_init expr_opt case_list case_clause
%type <node> expr assign_expr or_expr and_expr bor_expr xor_expr band_expr
%type <node> eq_expr rel_expr shift_expr add_expr mul_expr unary_expr
%type <node> postfix_expr primary args_opt arg_list

/* Dangling else: an `if` without else (IFX) ranks below ELSE, so the parser
 * shifts `else` and attaches it to the nearest `if`. Operator precedence is
 * encoded in the expression levels below, not with %left/%right. */
%precedence IFX
%precedence ELSE

/* Any shift/reduce or reduce/reduce conflict fails the build. */
%expect 0

%start program

%%

/* ======================= program ======================= */

program
    : %empty                      { $$ = astRoot = node(Kind::Program, 1); }
    | program top_item            { $$ = $1->add($2); }
    ;

top_item
    : class_decl
    | func_def
    | stmt
    ;

/* ======================= types and declarations ======================= */

type_spec
    : INT                         { $$ = strdup("int"); }
    | FLOAT                       { $$ = strdup("float"); }
    | BOOL                        { $$ = strdup("bool"); }
    | CHAR                        { $$ = strdup("char"); }
    | STRING                      { $$ = strdup("string"); }
    | VOID                        { $$ = strdup("void"); }
    | ID                          /* class name */
    ;

decl_core
    : type_spec declarator_list   { $$ = adopt(node(Kind::VarDecl, @1.first_line), $2);
                                    $$->type = take($1); }
    | CONST type_spec declarator_list
                                  { $$ = adopt(node(Kind::VarDecl, @1.first_line), $3);
                                    $$->type = take($2); $$->isConst = true; }
    ;

var_decl
    : decl_core ';'
    ;

declarator_list
    : declarator                  { $$ = node(Kind::VarDecl, @1.first_line)->add($1); }
    | declarator_list ',' declarator
                                  { $$ = $1->add($3); }
    ;

declarator
    : ID                          { $$ = node(Kind::Declarator, @1.first_line)->add(nullptr);
                                    $$->name = take($1); }
    | ID '=' assign_expr          { $$ = node(Kind::Declarator, @1.first_line)->add($3);
                                    $$->name = take($1); }
    ;

/* ======================= functions ======================= */

func_def
    : type_spec ID '(' params_opt ')' block
                                  { $$ = node(Kind::FuncDef, @2.first_line)->add($4)->add($6);
                                    $$->type = take($1); $$->name = take($2); }
    ;

params_opt
    : %empty                      { $$ = node(Kind::ParamList, @$.first_line); }
    | param_list
    ;

param_list
    : param                       { $$ = node(Kind::ParamList, @1.first_line)->add($1); }
    | param_list ',' param        { $$ = $1->add($3); }
    ;

param
    : type_spec ID                { $$ = node(Kind::Param, @2.first_line)->add(nullptr);
                                    $$->type = take($1); $$->name = take($2); }
    | type_spec ID '=' assign_expr          /* default value */
                                  { $$ = node(Kind::Param, @2.first_line)->add($4);
                                    $$->type = take($1); $$->name = take($2); }
    ;

/* ======================= classes ======================= */

class_decl
    : CLASS ID '{' member_list '}'
                                  { $$ = adopt(node(Kind::ClassDecl, @2.first_line), $4);
                                    $$->name = take($2); }
    | CLASS ID ':' ID '{' member_list '}'   /* single inheritance */
                                  { $$ = adopt(node(Kind::ClassDecl, @2.first_line), $6);
                                    $$->name = take($2); $$->text = take($4); }
    | CLASS ID '{' member_list error '}'    /* recovery: junk before the closing brace */
                                  { $$ = node(Kind::Empty, @1.first_line); std::free($2); yyerrok; }
    | CLASS ID ':' ID '{' member_list error '}'
                                  { $$ = node(Kind::Empty, @1.first_line);
                                    std::free($2); std::free($4); yyerrok; }
    | CLASS error '{' member_list '}'       /* recovery: bad class header */
                                  { $$ = node(Kind::Empty, @1.first_line); yyerrok; }
    ;

member_list
    : %empty                      { $$ = node(Kind::Block, @$.first_line); }
    | member_list member          { $$ = $1->add($2); }
    ;

member
    : access ':'                  /* C++-style section: public: */
                                  { $$ = node(Kind::AccessLabel, @1.first_line);
                                    $$->access = static_cast<Access>($1); }
    | access_opt var_decl         { $$ = $2; $$->access = static_cast<Access>($1); }
    | access_opt func_def         { $$ = $2; $$->access = static_cast<Access>($1); }
    | access_opt ctor_def         { $$ = $2; $$->access = static_cast<Access>($1); }
    | error ';'                   /* recovery: bad member */
                                  { $$ = node(Kind::Empty, @1.first_line); yyerrok; }
    ;

access
    : PUBLIC                      { $$ = static_cast<int>(Access::Public); }
    | PRIVATE                     { $$ = static_cast<int>(Access::Private); }
    ;

access_opt
    : %empty                      { $$ = static_cast<int>(Access::Default); }
    | access
    ;

ctor_def
    : ID '(' params_opt ')' block { $$ = node(Kind::CtorDef, @1.first_line)->add($3)->add($5);
                                    $$->name = take($1); }
    ;

/* ======================= statements ======================= */

stmt
    : var_decl
    | expr ';'                    { $$ = node(Kind::ExprStmt, @1.first_line)->add($1); }
    | ';'                         { $$ = node(Kind::Empty, @1.first_line); }
    | block
    | IF '(' expr ')' stmt %prec IFX
                                  { $$ = node(Kind::If, @1.first_line)->add($3)->add($5)->add(nullptr); }
    | IF '(' expr ')' stmt ELSE stmt
                                  { $$ = node(Kind::If, @1.first_line)->add($3)->add($5)->add($7); }
    | WHILE '(' expr ')' stmt     { $$ = node(Kind::While, @1.first_line)->add($3)->add($5); }
    | DO stmt WHILE '(' expr ')' ';'
                                  { $$ = node(Kind::DoWhile, @1.first_line)->add($2)->add($5); }
    | REPEAT stmt UNTIL '(' expr ')' ';'
                                  { $$ = node(Kind::Repeat, @1.first_line)->add($2)->add($5); }
    | FOR '(' for_init ';' expr_opt ';' expr_opt ')' stmt
                                  { $$ = node(Kind::For, @1.first_line)->add($3)->add($5)->add($7)->add($9); }
    | SWITCH '(' expr ')' '{' case_list '}'
                                  { $$ = adopt(node(Kind::Switch, @1.first_line)->add($3), $6); }
    | BREAK ';'                   { $$ = node(Kind::Break, @1.first_line); }
    | CONTINUE ';'                { $$ = node(Kind::Continue, @1.first_line); }
    | RETURN ';'                  { $$ = node(Kind::Return, @1.first_line)->add(nullptr); }
    | RETURN expr ';'             { $$ = node(Kind::Return, @1.first_line)->add($2); }
    | PRINT '(' args_opt ')' ';'  { $$ = adopt(node(Kind::Print, @1.first_line), $3); }
    /* ---- error recovery: resynchronize and keep parsing ---- */
    | error ';'                   { $$ = node(Kind::Empty, @1.first_line); yyerrok; }
    | IF '(' error ')' stmt %prec IFX
                                  { $$ = node(Kind::Empty, @1.first_line); yyerrok; }
    | WHILE '(' error ')' stmt    { $$ = node(Kind::Empty, @1.first_line); yyerrok; }
    | FOR '(' error ')' stmt      { $$ = node(Kind::Empty, @1.first_line); yyerrok; }
    | SWITCH '(' error ')' block  { $$ = node(Kind::Empty, @1.first_line); yyerrok; }
    | SWITCH '(' expr ')' '{' error '}'     /* bad switch body, e.g. `case 1` without ':' */
                                  { $$ = node(Kind::Empty, @1.first_line); yyerrok; }
    ;

block
    : '{' stmt_list '}'           { $$ = $2; $$->line = @1.first_line; }
    | '{' stmt_list error '}'     /* recovery: junk before the closing brace */
                                  { $$ = $2; $$->line = @1.first_line; yyerrok; }
    ;

stmt_list
    : %empty                      { $$ = node(Kind::Block, @$.first_line); }
    | stmt_list stmt              { $$ = $1->add($2); }
    ;

for_init
    : %empty                      { $$ = nullptr; }
    | expr                        { $$ = node(Kind::ExprStmt, @1.first_line)->add($1); }
    | decl_core                   /* for (int i = 0; ...) */
    ;

expr_opt
    : %empty                      { $$ = nullptr; }
    | expr
    ;

case_list
    : %empty                      { $$ = node(Kind::Block, @$.first_line); }
    | case_list case_clause       { $$ = $1->add($2); }
    ;

case_clause
    : CASE expr ':' stmt_list     { $$ = adopt(node(Kind::Case, @1.first_line)->add($2), $4); }
    | DEFAULT ':' stmt_list       { $$ = adopt(node(Kind::Case, @1.first_line)->add(nullptr), $3); }
    ;

/* ======================= expressions =======================
 * One nonterminal per precedence level, lowest first (E -> E + T | T).
 * Left recursion = left associative; assignment recurses right = right
 * associative. The assignment target is a unary_expr (ANSI C technique);
 * whether it is assignable is checked by the semantic pass.
 */

expr
    : assign_expr
    ;

assign_expr
    : or_expr
    | unary_expr assign_op assign_expr
                                  { $$ = node(Kind::Assign, @2.first_line)->add($1)->add($3);
                                    $$->text = $2; }
    ;

assign_op
    : '='                         { $$ = "="; }
    | ADD_ASSIGN                  { $$ = "+="; }
    | SUB_ASSIGN                  { $$ = "-="; }
    | MUL_ASSIGN                  { $$ = "*="; }
    | DIV_ASSIGN                  { $$ = "/="; }
    | MOD_ASSIGN                  { $$ = "%="; }
    | AND_ASSIGN                  { $$ = "&="; }
    | OR_ASSIGN                   { $$ = "|="; }
    | XOR_ASSIGN                  { $$ = "^="; }
    | SHL_ASSIGN                  { $$ = "<<="; }
    | SHR_ASSIGN                  { $$ = ">>="; }
    ;

or_expr
    : and_expr
    | or_expr OR and_expr         { $$ = binary(@2.first_line, "||", $1, $3); }
    ;

and_expr
    : bor_expr
    | and_expr AND bor_expr       { $$ = binary(@2.first_line, "&&", $1, $3); }
    ;

bor_expr
    : xor_expr
    | bor_expr '|' xor_expr       { $$ = binary(@2.first_line, "|", $1, $3); }
    ;

xor_expr
    : band_expr
    | xor_expr '^' band_expr      { $$ = binary(@2.first_line, "^", $1, $3); }
    ;

band_expr
    : eq_expr
    | band_expr '&' eq_expr       { $$ = binary(@2.first_line, "&", $1, $3); }
    ;

eq_expr
    : rel_expr
    | eq_expr EQ rel_expr         { $$ = binary(@2.first_line, "==", $1, $3); }
    | eq_expr NE rel_expr         { $$ = binary(@2.first_line, "!=", $1, $3); }
    ;

rel_expr
    : shift_expr
    | rel_expr '<' shift_expr     { $$ = binary(@2.first_line, "<", $1, $3); }
    | rel_expr '>' shift_expr     { $$ = binary(@2.first_line, ">", $1, $3); }
    | rel_expr LE shift_expr      { $$ = binary(@2.first_line, "<=", $1, $3); }
    | rel_expr GE shift_expr      { $$ = binary(@2.first_line, ">=", $1, $3); }
    ;

shift_expr
    : add_expr
    | shift_expr SHL add_expr     { $$ = binary(@2.first_line, "<<", $1, $3); }
    | shift_expr SHR add_expr     { $$ = binary(@2.first_line, ">>", $1, $3); }
    ;

add_expr
    : mul_expr
    | add_expr '+' mul_expr       { $$ = binary(@2.first_line, "+", $1, $3); }
    | add_expr '-' mul_expr       { $$ = binary(@2.first_line, "-", $1, $3); }
    ;

mul_expr
    : unary_expr
    | mul_expr '*' unary_expr     { $$ = binary(@2.first_line, "*", $1, $3); }
    | mul_expr '/' unary_expr     { $$ = binary(@2.first_line, "/", $1, $3); }
    | mul_expr '%' unary_expr     { $$ = binary(@2.first_line, "%", $1, $3); }
    ;

unary_expr
    : postfix_expr
    | INC unary_expr              { $$ = unary(@1.first_line, Kind::PreIncDec, "++", $2); }
    | DEC unary_expr              { $$ = unary(@1.first_line, Kind::PreIncDec, "--", $2); }
    | '-' unary_expr              { $$ = unary(@1.first_line, Kind::Unary, "-", $2); }
    | '+' unary_expr              { $$ = unary(@1.first_line, Kind::Unary, "+", $2); }
    | '!' unary_expr              { $$ = unary(@1.first_line, Kind::Unary, "!", $2); }
    | '~' unary_expr              { $$ = unary(@1.first_line, Kind::Unary, "~", $2); }
    ;

postfix_expr
    : primary
    | postfix_expr INC            { $$ = unary(@2.first_line, Kind::PostIncDec, "++", $1); }
    | postfix_expr DEC            { $$ = unary(@2.first_line, Kind::PostIncDec, "--", $1); }
    | postfix_expr '.' ID         /* member access */
                                  { $$ = node(Kind::Member, @3.first_line)->add($1);
                                    $$->name = take($3); }
    | postfix_expr '(' args_opt ')'         /* function / method call */
                                  { $$ = adopt(node(Kind::Call, @2.first_line)->add($1), $3); }
    ;

primary
    : ID                          { $$ = node(Kind::Ident, @1.first_line); $$->name = take($1); }
    | THIS                        { $$ = node(Kind::This, @1.first_line); }
    | INT_LIT                     { $$ = literal(@1.first_line, "int", take($1)); }
    | FLOAT_LIT                   { $$ = literal(@1.first_line, "float", take($1)); }
    | CHAR_LIT                    { $$ = literal(@1.first_line, "char", take($1)); }
    | STRING_LIT                  { $$ = literal(@1.first_line, "string", take($1)); }
    | TRUE                        { $$ = literal(@1.first_line, "bool", "true"); }
    | FALSE                       { $$ = literal(@1.first_line, "bool", "false"); }
    | '(' expr ')'                { $$ = $2; }
    | NEW ID '(' args_opt ')'     /* object creation */
                                  { $$ = adopt(node(Kind::New, @1.first_line), $4);
                                    $$->name = take($2); }
    ;

args_opt
    : %empty                      { $$ = node(Kind::Block, @$.first_line); }
    | arg_list
    ;

arg_list
    : assign_expr                 { $$ = node(Kind::Block, @1.first_line)->add($1); }
    | arg_list ',' assign_expr    { $$ = $1->add($3); }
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
