// <symtab.h>::

#pragma once

#include <lexer.h>

#define SYMTABSIZE 1024
#define MAXLEXLVL 32

typedef struct _symtab_ {
    char name[MAXSTRLEN+1];
    int type;// vide internal type convention elsewhere
    int objtype;/*
                    variable    -> 0
                    function    -> 1
                    procedure   -> 2
                */
    char offset[MAXSTRLEN+1];// for VARIABLE: bare numeric frame offset, e.g.
                             // "-8" or "24" (register is chosen at use site);
                             // for PROCTYPE/FUNCTYPE: the subprogram's own
                             // assembly label, e.g. "proc_3"
    int declvl;  // lexical level this symbol was declared in: for a
                 // variable/parameter, the level its own storage lives at;
                 // for a subprogram name, the level that ENCLOSES its body
                 // (one less than the level its own body executes at) —
                 // both uses share the same static-link hop formula:
                 // hops = (current lexlvl) - declvl
    int byref;   // 1 for a VAR (by-reference) parameter, 0 otherwise
    int paramfirst, paramlast;// for PROCTYPE/FUNCTYPE only: symtab index
                              // range [paramfirst,paramlast) of its parameters
} SYMTAB;

enum _objtype_ {
    VARIABLE = 0,
    FUNCTYPE,
    PROCTYPE,
};

extern SYMTAB symtab[];
extern int symtab_nextentry;
extern int symtab_lookup(const char *varname);
extern int symtab_declare(const char *varname);
extern void symtab_update_symbols_type_batch(int first, int last, int type, int objtype);
extern void symtab_assign_local_batch(int first, int last);
extern void symtab_mark_byref_batch(int first, int last, int byref);
extern void symtab_assign_param_offsets(int first, int last);

// enter/exit a lexical scope (subprogram body): truncates the symbol table
// back to its pre-entry size on exit (so a closed scope's declarations stop
// being visible — this is what lets two sibling subprograms at the same
// lexical level have distinct declarations without clashing), and resets the
// per-level local/parameter offset counters used by the storage-assignment
// functions above. Must be called exactly once per lexlvl++ / lexlvl--.
extern void symtab_enter_scope(void);
extern void symtab_exit_scope(void);

extern int lexlvl;
extern int sem_errors;// defined in parser.c; symtab_declare reports redeclarations through it
