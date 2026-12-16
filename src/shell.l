%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "shell.tab.h"

void yyerror(const char *s);
%}

%option noyywrap nounput noinput yylineno

WORD_CHAR   [^ \t\r\n|<>;&=]

%%

[ \t\r]+            {  }
#[^\n]*             {  }

">>"                { return APPEND; }
">"                 { return GT; }
"<"                 { return LT; }
"|"                 { return PIPE; }
"&"                 { return AMP; }
"="                 { return EQ; }

\n                  { return EOL; }

{WORD_CHAR}+        {
                        yylval.str = strdup(yytext);
                        if (!yylval.str) {
                            perror("strdup");
                            exit(EXIT_FAILURE);
                        }
                        return WORD;
                    }

.                   {
                        fprintf(stderr, "Lex error: unexpected character '%c' on line %d\n",
                                yytext[0], yylineno);
                    }

%%