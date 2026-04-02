# Makefile for Hospital Patient Triage Compiler

CC      = gcc
CFLAGS  = -Wall -w

all: triage

triage: lex.yy.c y.tab.c y.tab.h
	$(CC) $(CFLAGS) -o triage lex.yy.c y.tab.c -lfl

y.tab.c y.tab.h: triage.y
	yacc -d triage.y

lex.yy.c: triage.l y.tab.h
	lex triage.l

run: triage
	./triage < input.txt

clean:
	rm -f triage lex.yy.c y.tab.c y.tab.h
