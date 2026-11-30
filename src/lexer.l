/*
 * lexer.l - Nova lexical analyzer (flex).
 *
 * Turns source text into the tokens defined in parser.y. Token values go in
 * yylval (see %union in parser.y). Spec: docs/architecture/HLD.md section 3.
 *
 * Generated as a C scanner and compiled with g++ (ADR-002).
 */

%option noyywrap yylineno nounput noinput

%{
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include "diag.hpp"
#include "parser.tab.hpp"

/* The scanner is raw_yylex(). The parser calls yylex() (end of parser.y),
 * which wraps it to remember token lines and to print tokens for --tokens. */
#define YY_DECL int raw_yylex(void)

/* every token remembers its line, for messages and the syntax tree */
#define YY_USER_ACTION yylloc.first_line = yylloc.last_line = yylineno;

static int comment_line = 0;  /* line where the current block comment opened */

/* a bad char literal is reported, then passed on as a valid one so the
 * parser does not add a second, confusing error for the same mistake */
static int bad_char(const std::string &message) {
    report(Diag::Lexical, yylineno, message);
    yylval.sval = strdup("'?'");
    return CHAR_LIT;
}
%}

DIGIT       [0-9]
LETTER      [A-Za-z_]
ID          {LETTER}({LETTER}|{DIGIT})*
INT_LIT     {DIGIT}+
EXP         [eE][+-]?{DIGIT}+
FLOAT_LIT   {DIGIT}+"."{DIGIT}+{EXP}?|{DIGIT}+{EXP}
CHAR_LIT    '(\\.|[^\\'\n])'
STRING_LIT  \"(\\.|[^\\"\n])*\"

/* exclusive start condition: inside a block comment only COMMENT rules apply */
%x COMMENT

%%

 /* ---------- comments and whitespace ---------- */
"//".*                  ;
"/*"                    { comment_line = yylineno; BEGIN(COMMENT); }
<COMMENT>"*/"           { BEGIN(INITIAL); }
<COMMENT>\n             ;
<COMMENT>.              ;
<COMMENT><<EOF>>        {
                          report(Diag::Lexical, comment_line, "unterminated comment");
                          BEGIN(INITIAL);
                          return 0;
                        }
[ \t\r\n]+              ;   /* \r so Windows (CRLF) files work */

 /* ---------- keywords (before ID, so they win the tie) ---------- */
"int"                   return INT;
"float"                 return FLOAT;
"bool"                  return BOOL;
"char"                  return CHAR;
"string"                return STRING;
"void"                  return VOID;
"const"                 return CONST;
"class"                 return CLASS;
"public"                return PUBLIC;
"private"               return PRIVATE;
"this"                  return THIS;
"new"                   return NEW;
"if"                    return IF;
"else"                  return ELSE;
"while"                 return WHILE;
"do"                    return DO;
"for"                   return FOR;
"repeat"                return REPEAT;
"until"                 return UNTIL;
"switch"                return SWITCH;
"case"                  return CASE;
"default"               return DEFAULT;
"break"                 return BREAK;
"continue"              return CONTINUE;
"return"                return RETURN;
"print"                 return PRINT;
"true"                  return TRUE;
"false"                 return FALSE;

 /* ---------- literals and identifiers ---------- */
{FLOAT_LIT}             { yylval.sval = strdup(yytext); return FLOAT_LIT; }   /* 2.5, 1.5e2, 1e5 */
{INT_LIT}               {
                          if (strlen(yytext) > 10 || atoll(yytext) > 2147483647LL)
                              report(Diag::Lexical, yylineno,
                                     std::string("integer literal out of range: ") + yytext);
                          yylval.sval = strdup(yytext);
                          return INT_LIT;
                        }
{CHAR_LIT}              { yylval.sval = strdup(yytext); return CHAR_LIT; }   /* raw, quotes included */
"''"                    { return bad_char("empty char literal"); }
'(\\.|[^\\'\n])+'       { return bad_char(std::string("char literal holds more than one character: ") + yytext); }
 /* no closing quote: stop before ';' so the statement still ends */
'(\\.|[^\\'\n;])*       { return bad_char("unterminated char literal"); }
{STRING_LIT}            { yylval.sval = strdup(yytext); return STRING_LIT; } /* raw, quotes included */
\"(\\.|[^\\"\n])*       {
                          report(Diag::Lexical, yylineno, "unterminated string");
                        }
{ID}                    { yylval.sval = strdup(yytext); return ID; }

 /* ---------- multi-character operators (longest match wins) ---------- */
"<<="                   return SHL_ASSIGN;
">>="                   return SHR_ASSIGN;
"++"                    return INC;
"--"                    return DEC;
"=="                    return EQ;
"!="                    return NE;
"<="                    return LE;
">="                    return GE;
"&&"                    return AND;
"||"                    return OR;
"<<"                    return SHL;
">>"                    return SHR;
"+="                    return ADD_ASSIGN;
"-="                    return SUB_ASSIGN;
"*="                    return MUL_ASSIGN;
"/="                    return DIV_ASSIGN;
"%="                    return MOD_ASSIGN;
"&="                    return AND_ASSIGN;
"|="                    return OR_ASSIGN;
"^="                    return XOR_ASSIGN;

 /* ---------- single-character tokens: returned as their own char code ---------- */
[-+*/%=<>!~&|^.,;:(){}] return yytext[0];

 /* ---------- anything else is a lexical error; skip it and keep going ---------- */
.                       {
                          report(Diag::Lexical, yylineno,
                                 std::string("unexpected character '") + yytext + "'");
                        }

%%
