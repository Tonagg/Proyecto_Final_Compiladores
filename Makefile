# Parte 1 de calc8: analisis lexico (Flex), sintactico (Bison) y arbol de sintaxis abstracta
CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11 -g -DSOLO_PARTE1 -D_POSIX_C_SOURCE=200809L
OBJS    = parser.tab.o lex.yy.o ast.o main.o

calc8: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

parser.tab.c parser.tab.h: parser.y
	bison -d -Wall parser.y

lex.yy.c: lexer.l parser.tab.h
	flex lexer.l

lex.yy.o: lex.yy.c
	$(CC) -std=c11 -g -D_POSIX_C_SOURCE=200809L -c lex.yy.c

%.o: %.c parser.tab.h ast.h
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f calc8 *.o parser.tab.c parser.tab.h lex.yy.c

.PHONY: clean
