#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"

Command *cmd_create(void)
{
    Command *cmd = calloc(1, sizeof(Command));
    if (!cmd)
    {
        perror("calloc");
        exit(EXIT_FAILURE);
    }
    cmd->argv = calloc(1, sizeof(char *));
    if (!cmd->argv)
    {
        perror("calloc");
        exit(EXIT_FAILURE);
    }
    cmd->argv[0] = NULL;
    return cmd;
}

void cmd_add_arg(Command *cmd, char *arg)
{
    if (!cmd || !arg)
        return;
    char **new_argv = realloc(cmd->argv, sizeof(char *) * (size_t)(cmd->argc + 2));
    if (!new_argv)
    {
        perror("realloc");
        exit(EXIT_FAILURE);
    }
    cmd->argv = new_argv;
    cmd->argv[cmd->argc] = arg;
    cmd->argc++;
    cmd->argv[cmd->argc] = NULL;
}

void cmd_free(Command *cmd)
{
    if (!cmd)
        return;
    if (cmd->argv)
    {
        for (int i = 0; i < cmd->argc; i++)
        {
            free(cmd->argv[i]);
        }
        free(cmd->argv);
    }
    free(cmd->input_file);
    free(cmd->output_file);
    free(cmd->assign_name);
    free(cmd->assign_val);
    free(cmd);
}

Pipeline *pipeline_create(Command *left, Command *right)
{
    Pipeline *pl = malloc(sizeof(Pipeline));
    if (!pl)
    {
        perror("malloc");
        exit(EXIT_FAILURE);
    }
    pl->left = left;
    pl->right = right;
    return pl;
}

void pipeline_free(Pipeline *pl)
{
    if (!pl)
        return;
    cmd_free(pl->left);
    cmd_free(pl->right);
    free(pl);
}