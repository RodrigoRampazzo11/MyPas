// <symtab.c>::
#include <stdio.h>
#include <string.h>
#include <lexer.h>
#include <symtab.h>

SYMTAB symtab[SYMTABSIZE];
int symtab_nextentry = 0;

// per-lexical-level bookkeeping, indexed by lexlvl; correct even for sibling
// subprograms at the same level because siblings are always fully entered
// and exited (scope truncated back) before the next one starts, so each
// slot's value from a closed sibling is irrelevant by the time it's reused.
static int scope_mark[MAXLEXLVL];   // symtab_nextentry snapshot on scope entry
static int local_offset[MAXLEXLVL]; // next local variable offset (grows negative from 0)
static int param_offset[MAXLEXLVL]; // next parameter offset (grows positive from 24)

int symtab_lookup(const char *varname)
{
    int i;
    for (i = symtab_nextentry - 1; i > -1; i--) {
        if (strcmp(symtab[i].name, varname) == 0) {
            return i;
        }
    }
    return -1; // varname not found
}

int symtab_declare(const char *varname)
{
    int i;
    for (i = symtab_nextentry - 1; i >= scope_mark[lexlvl]; i--) {
        if (strcmp(symtab[i].name, varname) == 0) {
            fprintf(stderr, "%s redeclared in the same scope.\n", varname);
            sem_errors++;
            break; // still declare it below: callers always get a usable descriptor
        }
    }

    if (symtab_nextentry >= SYMTABSIZE) {
        fprintf(stderr, "symbol table overflow (too many declarations).\n");
        sem_errors++;
        return symtab_nextentry - 1; // best effort: reuse the last slot rather than return -1
    }

    int found = symtab_nextentry++;
    strcpy(symtab[found].name, varname);
    symtab[found].declvl = lexlvl;
    symtab[found].byref = 0;
    symtab[found].paramfirst = symtab[found].paramlast = 0;
    return found;
}

void symtab_update_symbols_type_batch(int first, int last, int type, int objtype)
{
    for (int i = first; i < last; i++) {
        symtab[i].type = type;
        symtab[i].objtype = objtype;
    }
}

void symtab_assign_local_batch(int first, int last)
{
    for (int i = first; i < last; i++) {
        local_offset[lexlvl] -= 8;
        sprintf(symtab[i].offset, "%d", local_offset[lexlvl]);
        symtab[i].declvl = lexlvl;
        symtab[i].byref = 0;
    }
}

void symtab_mark_byref_batch(int first, int last, int byref)
{
    for (int i = first; i < last; i++) {
        symtab[i].byref = byref;
        symtab[i].declvl = lexlvl;
    }
}

// assigns parameter offsets in one pass, once the whole parameter list of a
// subprogram is known (paramlast is only known after parmlist() returns).
// Offsets grow from the FIRST declared parameter (24, closest to the static
// link) to the LAST (largest) -- this is only safe because the call site
// pushes arguments in the matching order (see emit_call() in parser.c).
void symtab_assign_param_offsets(int first, int last)
{
    param_offset[lexlvl] = 24;
    for (int i = first; i < last; i++) {
        sprintf(symtab[i].offset, "%d", param_offset[lexlvl]);
        param_offset[lexlvl] += 8;
    }
}

void symtab_enter_scope(void)
{
    scope_mark[lexlvl] = symtab_nextentry;
    local_offset[lexlvl] = 0;
    param_offset[lexlvl] = 24;
}

void symtab_exit_scope(void)
{
    symtab_nextentry = scope_mark[lexlvl];
}
