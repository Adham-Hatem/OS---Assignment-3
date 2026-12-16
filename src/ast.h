#ifndef AST_H
#define AST_H

typedef struct
{
    char **argv;
    int argc;
    char *input_file;
    char *output_file;
    int append_out;
    char *assign_name;
    char *assign_val;
    int background;
} Command;

typedef struct
{
    Command *left;
    Command *right;
} Pipeline;

Command *cmd_create(void);
void cmd_add_arg(Command *cmd, char *arg);
void cmd_free(Command *cmd);

Pipeline *pipeline_create(Command *left, Command *right);
void pipeline_free(Pipeline *pl);

#endif