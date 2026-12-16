CC      := gcc
CFLAGS  := -Wall -Wextra -g -Isrc
FLEX    := flex
BISON   := bison -d

TARGET  := minishell

LEX_SRC := src/shell.l
YAC_SRC := src/shell.y

LEX_OUT := src/lex.yy.c
YAC_C   := src/shell.tab.c
YAC_H   := src/shell.tab.h

C_SRCS  := src/main.c \
           src/ast.c \
           src/builtins.c \
           src/executor.c

SRCS    := $(YAC_C) $(LEX_OUT) $(C_SRCS)
OBJS    := $(SRCS:.c=.o)

.PHONY: all clean

all: $(TARGET)

$(YAC_C) $(YAC_H): $(YAC_SRC)
	$(BISON) -o $(YAC_C) $(YAC_SRC)

$(LEX_OUT): $(LEX_SRC) $(YAC_H)
	$(FLEX) -o $(LEX_OUT) $(LEX_SRC)

src/lex.yy.o: $(LEX_OUT) $(YAC_H)
	$(CC) $(CFLAGS) -c $< -o $@

src/shell.tab.o: $(YAC_C) $(YAC_H)
	$(CC) $(CFLAGS) -c $< -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

clean:
	rm -f $(OBJS) $(LEX_OUT) $(YAC_C) $(YAC_H) $(TARGET)