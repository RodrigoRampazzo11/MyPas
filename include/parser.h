#pragma once

extern void program(void);
int expr(int inherited);
extern int smpexpr(int);
extern int idlist(void);
extern void block(void);
extern int type(void);
extern void parmlist(void);
extern void stmtlist(void);
extern void stmt(void);
// note: arguments()/exprlist() were folded into a single internal
// (static) helper in parser.c, emit_call(), since both only ever existed
// to parse a call's argument list, and that now needs the callee's
// descriptor to validate arity/types/passing-mode -- see the changelog.

extern int is_op_compat(int, int);
extern int iscompat(int, int);
extern int isrelop(void);

extern FILE *targetfile; // to be defined at main.c
extern FILE *objfile; // object code
extern int lookahead;
extern char lexeme[];// stores the token string content
// extern void expr(void);
extern void match(int required);
extern int line;
extern int gettoken(FILE *); // defined at lexer.c
