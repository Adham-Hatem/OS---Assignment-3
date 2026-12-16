#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "builtins.h"

int is_builtin(const Command *cmd)
{
    if (!cmd || cmd->argc == 0 || !cmd->argv[0])
    {
        return 0;
    }
    const char *name = cmd->argv[0];
    return (strcmp(name, "cd") == 0 ||
            strcmp(name, "pwd") == 0 ||
            strcmp(name, "exit") == 0);
}

static int builtin_cd(Command *cmd)
{
    const char *target = NULL;

    if (cmd->argc > 2)
    {
        fprintf(stderr, "cd: too many arguments\n");
        return 1;
    }

    if (cmd->argc == 1)
    {
        target = getenv("HOME");
        if (!target || target[0] == '\0')
        {
            fprintf(stderr, "cd: missing directory operand (HOME not set)\n");
            return 1;
        }
    }
    else
    {
        target = cmd->argv[1];
    }

    if (chdir(target) != 0)
    {
        fprintf(stderr, "cd: %s: %s\n", target, strerror(errno));
        return 1;
    }
    return 0;
}

static int builtin_pwd(void)
{
    char cwd[PATH_MAX];
    if (getcwd(cwd, sizeof(cwd)) == NULL)
    {
        perror("pwd");
        return 1;
    }
    printf("%s\n", cwd);
    return 0;
}

int execute_builtin(Command *cmd, int *should_exit)
{
    if (!is_builtin(cmd))
    {
        return 0;
    }

    const char *name = cmd->argv[0];
    if (strcmp(name, "cd") == 0)
    {
        (void)builtin_cd(cmd);
    }
    else if (strcmp(name, "pwd") == 0)
    {
        (void)builtin_pwd();
    }
    else if (strcmp(name, "exit") == 0)
    {
        if (should_exit)
        {
            *should_exit = 1;
        }
    }
    return 1;
}