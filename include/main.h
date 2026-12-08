#pragma once

extern int gettoken(FILE *);
extern void program(void);
extern int lookahead;
extern int syn_errors, sem_errors;// defined in parser.c
