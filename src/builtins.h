#ifndef BUILTINS_H
#define BUILTINS_H

#include "ast.h"

int is_builtin(const Command *cmd);
int execute_builtin(Command *cmd, int *should_exit);

#endif