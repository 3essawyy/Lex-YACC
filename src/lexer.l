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
#include "parser.tab.hpp"

int lex_errors = 0;           /* lexical errors seen; main() fails if > 0 */
static int comment_line = 0;  /* line where the current block comment opened */
%}

DIGIT       [0-9]
LETTER      [A-Za-z_]
ID          {LETTER}({LETTER}|{DIGIT})*
INT_LIT     {DIGIT}+
EXP         [eE][+-]?{DIGIT}+
FLOAT_LIT   {DIGIT}+"."{DIGIT}+{EXP}?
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
                          fprintf(stderr, "line %d: unterminated comment\n", comment_line);
                          lex_errors++;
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
{FLOAT_LIT}             { yylval.fval = atof(yytext);   return FLOAT_LIT; }
{INT_LIT}               { yylval.ival = atoi(yytext);   return INT_LIT; }
{CHAR_LIT}              { yylval.cval = yytext[1];      return CHAR_LIT; }   /* raw: '\n' keeps the backslash */
{STRING_LIT}            { yylval.sval = strdup(yytext); return STRING_LIT; } /* raw, quotes included */
\"(\\.|[^\\"\n])*       {
                          fprintf(stderr, "line %d: unterminated string\n", yylineno);
                          lex_errors++;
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
                          fprintf(stderr, "line %d: unexpected character '%s'\n", yylineno, yytext);
                          lex_errors++;
                        }

%%
