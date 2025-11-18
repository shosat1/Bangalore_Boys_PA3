%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Bangalore_Boys_PA3.tab.h"

static char *dup_text(const char *src) {
    if (!src) return NULL;
    size_t len = strlen(src);
    char *copy = (char *)malloc(len + 1);
    if (!copy) {
        fprintf(stderr, "Out of memory in lexer\n");
        exit(EXIT_FAILURE);
    }
    memcpy(copy, src, len + 1);
    return copy;
}
%}

%%

[ \t\r]+                  ;
\n                        ;

\{[^\n]*\}                ;

"<="                      { return LEQ; }
">="                      { return GEQ; }
":="                      { return ASSIGN; }
"<>"                      { return NEQ; }
"=="                      { return EQEQ; }

"*"                       { return MUL; }
"/"                       { return DIVIDE; }
"+"                       { return PLUS; }
"-"                       { return MINUS; }
"<"                       { return LT; }
">"                       { return GT; }
"="                       { return EQUAL; }
":"                       { return COLON; }
"("                       { return LPAREN; }
")"                       { return RPAREN; }
","                       { return COMMA; }
";"                       { return SEMI; }
"\."                      { return DOT; }

"PROGRAM"                 { return PROGRAM; }
"FUNCTION"                { return FUNCTION; }
"VAR"                     { return VAR; }
"INTEGER"                 { return INTEGER; }
"STRING"                  { return STRING; }
"WHILE"                   { return WHILE; }
"DO"                      { return DO; }
"IF"                      { return IF; }
"THEN"                    { return THEN; }
"ELSE"                    { return ELSE; }
"BEGIN"                   { return BEGIN_KW; }
"END"                     { return END_KW; }
"READ"                    { return READ; }
"PRINT"                   { return PRINT; }

[a-z]+                    { yylval.text = dup_text(yytext); return IDENTIFIER; }

[+-]?[1-9][0-9]*          { yylval.text = dup_text(yytext); return CONSTANT; }
0                         { yylval.text = dup_text(yytext); return CONSTANT; }

\'[^']*\'                 { yylval.text = dup_text(yytext); return STRING_LITERAL; }

.                         ;

%%

int yywrap() {
    return 1;
}
