#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "ast.h"
#include "executor.h"

typedef struct yy_buffer_state *YY_BUFFER_STATE;
extern YY_BUFFER_STATE yy_scan_string(const char *str);
extern void yy_delete_buffer(YY_BUFFER_STATE buf);
extern int yyparse(void);
extern int yylineno;

extern Pipeline *current_pipeline;
extern int parse_syntax_error;

static int is_ignorable_line(const char *line)
{
    if (!line)
        return 1;
    for (const char *p = line; *p != '\0'; p++)
    {
        if (*p == '#')
        {
            return 1;
        }
        if (*p != ' ' && *p != '\t' && *p != '\r' && *p != '\n')
        {
            return 0;
        }
    }
    return 1;
}

int main(void)
{
    char *line = NULL;
    size_t cap = 0;
    int should_exit = 0;

    while (!should_exit)
    {
        if (isatty(STDIN_FILENO))
        {
            printf("minishell> ");
            fflush(stdout);
        }

        ssize_t nread = getline(&line, &cap, stdin);
        if (nread < 0)
        {
            if (isatty(STDIN_FILENO))
            {
                printf("\n");
            }
            break;
        }

        if (is_ignorable_line(line))
        {
            continue;
        }

        size_t len = (size_t)nread;
        char *buf_str = malloc(len + 2);
        if (!buf_str)
        {
            perror("malloc");
            break;
        }
        memcpy(buf_str, line, len);
        if (len == 0 || buf_str[len - 1] != '\n')
        {
            buf_str[len++] = '\n';
        }
        buf_str[len] = '\0';

        current_pipeline = NULL;
        parse_syntax_error = 0;
        yylineno = 1;

        YY_BUFFER_STATE flex_buf = yy_scan_string(buf_str);
        int parse_rc = yyparse();
        yy_delete_buffer(flex_buf);
        free(buf_str);

        if (parse_rc == 0 && !parse_syntax_error && current_pipeline != NULL)
        {
            execute_pipeline(current_pipeline, &should_exit);
        }

        pipeline_free(current_pipeline);
        current_pipeline = NULL;
    }

    free(line);
    return 0;
}