#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include "ast.h"
#include "builtins.h"
#include "executor.h"

static char *expand_token(const char *tok)
{
    if (!tok)
    {
        return NULL;
    }
    if (tok[0] == '$' && tok[1] != '\0')
    {
        const char *val = getenv(tok + 1);
        const char *resolved = val ? val : "";
        char *copy = strdup(resolved);
        if (!copy)
        {
            perror("strdup");
            exit(EXIT_FAILURE);
        }
        return copy;
    }
    char *copy = strdup(tok);
    if (!copy)
    {
        perror("strdup");
        exit(EXIT_FAILURE);
    }
    return copy;
}

static void expand_command(Command *cmd)
{
    if (!cmd)
        return;

    for (int i = 0; i < cmd->argc; i++)
    {
        char *expanded = expand_token(cmd->argv[i]);
        free(cmd->argv[i]);
        cmd->argv[i] = expanded;
    }

    if (cmd->input_file)
    {
        char *exp_in = expand_token(cmd->input_file);
        free(cmd->input_file);
        cmd->input_file = exp_in;
    }

    if (cmd->output_file)
    {
        char *exp_out = expand_token(cmd->output_file);
        free(cmd->output_file);
        cmd->output_file = exp_out;
    }

    if (cmd->assign_val)
    {
        char *exp_val = expand_token(cmd->assign_val);
        free(cmd->assign_val);
        cmd->assign_val = exp_val;
    }
}

static int apply_redirections(const Command *cmd)
{
    if (!cmd)
        return 0;

    if (cmd->input_file)
    {
        int fd_in = open(cmd->input_file, O_RDONLY);
        if (fd_in < 0)
        {
            fprintf(stderr, "%s: %s\n", cmd->input_file, strerror(errno));
            return -1;
        }
        if (dup2(fd_in, STDIN_FILENO) < 0)
        {
            perror("dup2");
            close(fd_in);
            return -1;
        }
        close(fd_in);
    }

    if (cmd->output_file)
    {
        int flags = O_WRONLY | O_CREAT | (cmd->append_out ? O_APPEND : O_TRUNC);
        int fd_out = open(cmd->output_file, flags, 0644);
        if (fd_out < 0)
        {
            fprintf(stderr, "%s: %s\n", cmd->output_file, strerror(errno));
            return -1;
        }
        if (dup2(fd_out, STDOUT_FILENO) < 0)
        {
            perror("dup2");
            close(fd_out);
            return -1;
        }
        close(fd_out);
    }

    return 0;
}

static void run_external_single(Command *cmd)
{
    pid_t pid = fork();
    if (pid < 0)
    {
        perror("fork");
        return;
    }

    if (pid == 0)
    {
        if (apply_redirections(cmd) < 0)
        {
            _exit(EXIT_FAILURE);
        }
        execvp(cmd->argv[0], cmd->argv);
        fprintf(stderr, "%s: %s\n", cmd->argv[0], strerror(errno));
        _exit(errno == ENOENT ? 127 : 126);
    }

    int status = 0;
    if (!cmd->background)
    {
        while (waitpid(pid, &status, 0) < 0)
        {
            if (errno != EINTR)
            {
                perror("waitpid");
                break;
            }
        }
    }
    else
    {
        printf("[bg] pid %d\n", (int)pid);
    }
}

static void run_two_stage_pipeline(Command *left, Command *right)
{
    int pipefd[2];
    if (pipe(pipefd) < 0)
    {
        perror("pipe");
        return;
    }

    pid_t pid1 = fork();
    if (pid1 < 0)
    {
        perror("fork");
        close(pipefd[0]);
        close(pipefd[1]);
        return;
    }

    if (pid1 == 0)
    {
        close(pipefd[0]);
        if (dup2(pipefd[1], STDOUT_FILENO) < 0)
        {
            perror("dup2");
            close(pipefd[1]);
            _exit(EXIT_FAILURE);
        }
        close(pipefd[1]);

        if (apply_redirections(left) < 0)
        {
            _exit(EXIT_FAILURE);
        }
        execvp(left->argv[0], left->argv);
        fprintf(stderr, "%s: %s\n", left->argv[0], strerror(errno));
        _exit(errno == ENOENT ? 127 : 126);
    }

    pid_t pid2 = fork();
    if (pid2 < 0)
    {
        perror("fork");
        close(pipefd[0]);
        close(pipefd[1]);
        waitpid(pid1, NULL, 0);
        return;
    }

    if (pid2 == 0)
    {
        close(pipefd[1]);
        if (dup2(pipefd[0], STDIN_FILENO) < 0)
        {
            perror("dup2");
            close(pipefd[0]);
            _exit(EXIT_FAILURE);
        }
        close(pipefd[0]);

        if (apply_redirections(right) < 0)
        {
            _exit(EXIT_FAILURE);
        }
        execvp(right->argv[0], right->argv);
        fprintf(stderr, "%s: %s\n", right->argv[0], strerror(errno));
        _exit(errno == ENOENT ? 127 : 126);
    }

    close(pipefd[0]);
    close(pipefd[1]);

    int status = 0;
    while (waitpid(pid1, &status, 0) < 0 && errno == EINTR)
    {
    }
    while (waitpid(pid2, &status, 0) < 0 && errno == EINTR)
    {
    }
}

void execute_pipeline(Pipeline *pl, int *should_exit)
{
    if (!pl || !pl->left)
    {
        return;
    }

    expand_command(pl->left);
    if (pl->right)
    {
        expand_command(pl->right);
    }

    if (pl->left->argc == 0 && pl->left->assign_name && !pl->right)
    {
        const char *val = pl->left->assign_val ? pl->left->assign_val : "";
        if (setenv(pl->left->assign_name, val, 1) != 0)
        {
            perror("setenv");
        }
        return;
    }

    if (pl->left->argc == 0)
    {
        return;
    }

    if (!pl->right)
    {
        if (is_builtin(pl->left))
        {
            execute_builtin(pl->left, should_exit);
            return;
        }
        run_external_single(pl->left);
        return;
    }

    if (pl->right->argc > 0)
    {
        run_two_stage_pipeline(pl->left, pl->right);
    }
}