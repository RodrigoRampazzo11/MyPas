// <symtab.c>::
#include <stdio.h>
#include <string.h>
#include <lexer.h>
#include <symtab.h>

SYMTAB symtab[SYMTABSIZE];
int symtab_nextentry = 0;

PARAMDESC paramdescs[MAXPARAMDESCS];
static int paramdescs_next = 0;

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
// Arguments are pushed in declaration order, so the last argument is closest
// to the static link at 24(%rbp); offsets must therefore be assigned backward.
void symtab_assign_param_offsets(int first, int last)
{
    param_offset[lexlvl] = 24 + 8 * (last - first - 1);
    for (int i = first; i < last; i++) {
        sprintf(symtab[i].offset, "%d", param_offset[lexlvl]);
        param_offset[lexlvl] -= 8;
    }
}

int symtab_local_frame_size(void)
{
    return -local_offset[lexlvl];
}

// copies [first,last)'s type/byref out of the (truncatable) symtab[] into
// the permanent paramdescs[] table, and returns the index where the copy
// starts (the new, permanent, [returned, returned+(last-first)) range).
int symtab_commit_params(int first, int last)
{
    int base = paramdescs_next;
    for (int i = first; i < last; i++) {
        if (paramdescs_next >= MAXPARAMDESCS) {
            fprintf(stderr, "too many parameters declared overall (internal limit reached).\n");
            sem_errors++;
            break;
        }
        paramdescs[paramdescs_next].type = symtab[i].type;
        paramdescs[paramdescs_next].byref = symtab[i].byref;
        paramdescs_next++;
    }
    return base;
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
