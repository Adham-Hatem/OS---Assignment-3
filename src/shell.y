%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"

extern int yylex(void);
extern int yylineno;
void yyerror(const char *s);

Pipeline *current_pipeline = NULL;
int parse_syntax_error = 0;

static void attach_redirection(Command *cmd, int tok, char *filename) {
    if (!cmd || !filename) return;
    if (tok == '<') {
        free(cmd->input_file);
        cmd->input_file = filename;
    } else if (tok == '>') {
        free(cmd->output_file);
        cmd->output_file = filename;
        cmd->append_out = 0;
    } else if (tok == 1) { /* APPEND flag */
        free(cmd->output_file);
        cmd->output_file = filename;
        cmd->append_out = 1;
    }
}
%}

%union {
    char *str;
    Command *cmd;
    Pipeline *pipe;
}

%token <str> WORD
%token APPEND GT LT PIPE AMP EQ EOL

%type <cmd> simple_cmd word_list redir_item
%type <pipe> line cmd_line

%%

input:
      /* empty */
    | input line
;

line:
      EOL
        {
            current_pipeline = NULL;
            YYACCEPT;
        }
    | cmd_line EOL
        {
            current_pipeline = $1;
            YYACCEPT;
        }
    | error EOL
        {
            parse_syntax_error = 1;
            current_pipeline = NULL;
            yyerrok;
            YYACCEPT;
        }
;

cmd_line:
      simple_cmd
        {
            $$ = pipeline_create($1, NULL);
        }
    | simple_cmd PIPE simple_cmd
        {
            $$ = pipeline_create($1, $3);
        }
    | simple_cmd AMP
        {
            if ($1) $1->background = 1;
            $$ = pipeline_create($1, NULL);
        }
;

simple_cmd:
      WORD EQ WORD
        {
            Command *c = cmd_create();
            c->assign_name = $1;
            c->assign_val = $3;
            $$ = c;
        }
    | word_list
        {
            $$ = $1;
        }
;

word_list:
      WORD
        {
            Command *c = cmd_create();
            cmd_add_arg(c, $1);
            $$ = c;
        }
    | redir_item
        {
            $$ = $1;
        }
    | word_list WORD
        {
            cmd_add_arg($1, $2);
            $$ = $1;
        }
    | word_list redir_item
        {
            if ($2) {
                if ($2->input_file) {
                    attach_redirection($1, '<', $2->input_file);
                    $2->input_file = NULL;
                }
                if ($2->output_file) {
                    attach_redirection($1, $2->append_out ? 1 : '>', $2->output_file);
                    $2->output_file = NULL;
                }
                cmd_free($2);
            }
            $$ = $1;
        }
;

redir_item:
      LT WORD
        {
            Command *c = cmd_create();
            attach_redirection(c, '<', $2);
            $$ = c;
        }
    | GT WORD
        {
            Command *c = cmd_create();
            attach_redirection(c, '>', $2);
            $$ = c;
        }
    | APPEND WORD
        {
            Command *c = cmd_create();
            attach_redirection(c, 1, $2);
            $$ = c;
        }
;

%%

void yyerror(const char *s) {
    parse_syntax_error = 1;
    fprintf(stderr, "Syntax error (line %d): %s\n", yylineno, s);
}