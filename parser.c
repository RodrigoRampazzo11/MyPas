#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include <stdint.h>
#include <tokens.h>
#include <lexer.h>
#include <keywords.h>
#include <symtab.h>
#include <parser.h>

// Version 3

int lookahead; // anticipated read of a token to match the grammar token

int lexlvl = 0;// stands for Pascal's lexical level for nested subprograms (procedure and function)

int syn_errors = 0;// syntax errors (recovered from in match(), never fatal)
int sem_errors = 0;// semantic errors (undeclared/redeclared ids, type mismatches, arity, ...)

int nextlabel = 1;// running counter for control-flow labels (.L1, .L2, ...),
                   // used by both stmt()'s IF handling and block()'s
                   // per-subprogram "jump around the body" label

// subprogram descriptor currently enclosing the point of parsing (one slot
// per lexical level, same indexing rationale as symtab.c's scope arrays):
// lets stmt() recognize "funcname := expr" as that function's own return
// value only while inside that exact function's body, and -1 at any level
// that is not a function body (the top-level program, or a procedure body).
static int current_func[MAXLEXLVL];

// running counter for unique assembly labels of nested subprograms (proc_1,
// proc_2, ...); independent from nextlabel below, which is for IF/WHILE/etc
// control-flow labels (.L1, .L2, ...).
static int label_counter = 0;

static void resolve_operand(int descriptor, char *buf);
static int emit_call(int descriptor);
static int is_sync_token(int token);

void program(void)
{
	match(PROGRAM);
	match(ID);
	/*[[1]]*/
	lexlvl++;
	symtab_enter_scope();
	current_func[lexlvl] = -1;
	/*[[1]]*/
	match('(');
	idlist(); // ok
	match(')');
	match(';');

	// minimal assembly skeleton so the output assembles/links/runs standalone.
	// program() has no parameters/static link of its own: it is called by the
	// C runtime (not by Pascal code), so it keeps the plain SysV prologue.
	fprintf(objfile, "\t.text\n");
	fprintf(objfile, "\t.globl main\n");
	fprintf(objfile, "main:\n");
	fprintf(objfile, "\tpushq %%rbp\n");
	fprintf(objfile, "\tmovq %%rsp, %%rbp\n");

	block();

	fprintf(objfile, "\tmovq %%rbp, %%rsp\n");
	fprintf(objfile, "\tpopq %%rbp\n");
	fprintf(objfile, "\tmovl $0, %%eax\n");
	fprintf(objfile, "\tret\n");

	match('.');
	/*[[1]]*/
	symtab_exit_scope();
	lexlvl--;
	/*[[1]]*/
}

// idlist -> ID {',' ID}
int idlist(void)
{
	int 	first = symtab_nextentry;

_ID_header:

	/*[[1]]*/
	symtab_declare(lexeme);// save ID real name (lexeme) before match(ID); diagnoses redeclaration in the current scope
	/*[[1]]*/
	match(ID);
	if (lookahead == ',') {
		match(',');
		goto _ID_header;
	}

	/*[[2]]*/
	return first;
	/*[[2]]*/
}

void block(void)
{
	int i1, i2, t, objtype;

	// Variable definition context
	if (lookahead == VAR) {
		match(VAR);
		objtype = VARIABLE;
_idlist_header:
		/*[[1a]]*/i1 = /*[[1a]]*/idlist();
		match(':');
		/*[[1]]*/
		i2 = symtab_nextentry; // [i1,i2] binds the variables batch for the same type
		/*[[1]]*/
		t = type();
		/**/
		symtab_update_symbols_type_batch(i1, i2, t, objtype);
		symtab_assign_local_batch(i1, i2);
		/**/
		match(';');
		if (lookahead == ID) {
			goto _idlist_header;
		}
	}
	int frame_size = symtab_local_frame_size();
	if (frame_size > 0) {
		fprintf(objfile, "\tsubq $%d, %%rsp\n", frame_size);
	}

	// check the header of subprograms
	while (lookahead == PROCEDURE || lookahead == FUNCTION) {
		char sbpname[MAXIDLEN+1];
		int func_flag = lookahead == FUNCTION? lookahead: 0;
		int objtype = PROCTYPE;
		int ty = 0;
		int paramfirst, paramlast;
		match(lookahead);
		strcpy(sbpname, lexeme);
		match(ID);
		/*[[2]]*/
		// declared in the ENCLOSING scope, before opening the subprogram's
		// own scope below, so siblings and recursive self-calls can see it
		int descriptor = symtab_declare(sbpname);
		/*[[2]]*/
		/*[[1]]*/lexlvl++/*[[1]]*/;
		symtab_enter_scope();
		current_func[lexlvl] = func_flag ? descriptor : -1;
		int symfirst = symtab_nextentry;
		parmlist();
		int symlast = symtab_nextentry;
		symtab_assign_param_offsets(symfirst, symlast);
		if (func_flag) {
			objtype = FUNCTYPE;
			match(':');
			ty = type();
		}
		match(';');
		/*[[2]]*/
		// the [symfirst,symlast) range lives in the main symbol table, which
		// gets truncated the moment this subprogram's own scope closes
		// (symtab_exit_scope below) and its slots get reused by whatever is
		// declared next -- so the parameter list a CALLER needs (type,
		// byref) is copied out into a permanent, never-truncated table
		// first, and paramfirst/paramlast are stored as indices into THAT
		// table instead.
		paramfirst = symtab_commit_params(symfirst, symlast);
		paramlast = paramfirst + (symlast - symfirst);
		symtab[descriptor].type = ty;
		symtab[descriptor].objtype = objtype;
		symtab[descriptor].paramfirst = paramfirst;
		symtab[descriptor].paramlast = paramlast;
		sprintf(symtab[descriptor].offset, "proc_%d", ++label_counter);
		/*[[2]]*/

		// falling into this subprogram's own label sequentially (as opposed
		// to reaching it through an actual "call") would run its body
		// unconditionally as part of whatever lexically encloses it (the
		// top-level program, or an outer subprogram) -- so a jump around it
		// is needed; the label only has a caller through emit_call()'s own
		// explicit "call".
		int skiplabel = nextlabel++;
		fprintf(objfile, "\tjmp .L%d\n", skiplabel);

		// block() reserves this subprogram's local slots after parsing its
		// declarations, before emitting any nested subprograms or body code.
		fprintf(objfile, "%s:\n", symtab[descriptor].offset);
		fprintf(objfile, "\tpushq %%rbp\n");
		fprintf(objfile, "\tmovq %%rsp, %%rbp\n");

		block();

		fprintf(objfile, "\tmovq %%rbp, %%rsp\n");
		fprintf(objfile, "\tpopq %%rbp\n");
		fprintf(objfile, "\tret\n");
		fprintf(objfile, ".L%d:\n", skiplabel);

		match(';');
		/*[[3]]*/symtab_exit_scope(); lexlvl--/*[[3]]*/;
	}

	// imperative part
	match(BEGIN);
	stmtlist();
	match(END);
}

void parmlist(void)
{
	/*[[0]]*/int vartype, i1, i2, objtype, byref/*[[0]]*/;
	if (lookahead == '(') {
		match('(');
		/*[[1]]*/ objtype = VARIABLE;
_parmlist_header:
		byref = 0;
		if (lookahead == VAR) {
			match(VAR);
			byref = 1;
		}
		i1 = idlist();
		i2 = symtab_nextentry;
		match(':');
		vartype = type();
		symtab_update_symbols_type_batch(i1, i2, vartype, objtype);
		symtab_mark_byref_batch(i1, i2, byref);
		if (lookahead == ';') {
			match(';'); goto _parmlist_header;
		}
		match(')');
	}
}

// maps the reserved-word type token just matched to its internal type code
// (INTEGER/REAL/DOUBLE/BOOLEAN are keyword tokens; INT32/FLT32/FLT64/BOOL are
// the internal codes used for type-checking and are not the same values)
int type(void)
{
	int typetoken;
	switch(lookahead) {
		case INTEGER:
			typetoken = INT32;
			match(INTEGER); break;
		case REAL:
			typetoken = FLT32;
			match(REAL); break;
		case DOUBLE:
			typetoken = FLT64;
			match(DOUBLE); break;
		default:
			typetoken = BOOL;
			match(BOOLEAN);
	}
	return typetoken;
}

void stmtlist()
{
_stmt_header:
	stmt();
	if (lookahead == ';') {
		match(';');
		goto _stmt_header;
	}
}

void stmt(void)
{
	char name[MAXIDLEN+1];
	int descriptor = -1;
	int synthesized_type, acctype = VOID;
	int lbl1/*else*/, lbl2/*endif*/;
	switch(lookahead) {
		case ID:
			/**/
			// it must include object type, if procedure, function, etc.
			strcpy(name, lexeme); // save ID real name before match(ID) consumes it
			if ( (descriptor = symtab_lookup(name)) > -1 ) {
				acctype = symtab[descriptor].type;
			} else {
				fprintf(stderr, "%s not defined at line %d.\n", name, line);
				sem_errors++;
			}
			/**/

			match(ID); // coming alone it means non-argument procedure call
			if (lookahead == ASGN) {
				match(ASGN);
				/**/
				int exprtype = expr(VOID);// RHS's own type, not yet merged with acctype

				if (descriptor > -1) {
					if (symtab[descriptor].objtype == PROCTYPE) {
						fprintf(stderr, "cannot assign to procedure '%s' at line %d.\n", name, line);
						sem_errors++;
					} else if (symtab[descriptor].objtype == FUNCTYPE && descriptor != current_func[lexlvl]) {
						fprintf(stderr, "cannot assign to function '%s' from outside its own body at line %d.\n", name, line);
						sem_errors++;
					} else if (exprtype == FLT32 && (acctype == INT32 || acctype == INT64)) {
						// real -> integer assignment is diagnosed, never truncated implicitly
						fprintf(stderr, "assigning a real value to an integer variable is not allowed (line %d).\n", line);
						sem_errors++;
					} else if (!iscompat(acctype, exprtype)) {
						fprintf(stderr, "incompatible types in assignment at line %d.\n", line);
						sem_errors++;
					} else if (symtab[descriptor].objtype == VARIABLE) {
						char operand[MAXSTRLEN+16];
						resolve_operand(descriptor, operand);
						switch(acctype) {
							case INT32:
							case BOOL: // represented the same way as INT32: 0/1 in %eax
								fprintf(objfile, "\tmovl %%eax, %s\n", operand);
								break;
							case INT64:
								fprintf(objfile, "\tmovq %%rax, %s\n", operand);
								break;
							case FLT32:
								fprintf(objfile, "\tmovss %%xmm0, %s\n", operand);
								break;
							case FLT64: break;
							default: ;
						}
					}
					// FUNCTYPE self-assignment (the function's own return
					// value): the computed value is already in %eax/%xmm0,
					// exactly where the epilogue expects it -- nothing to emit.
				}
				/**/
			} else if (descriptor > -1 && symtab[descriptor].objtype == VARIABLE) {
				fprintf(stderr, "variable '%s' cannot be used as a statement at line %d.\n", name, line);
				sem_errors++;
			} else if (descriptor > -1) {
				emit_call(descriptor); // procedure (or function used as a statement) call
			}
			break;
		case BEGIN:
			match(BEGIN);
			stmtlist();
			match(END);
			break;
		case IF:
			match(IF);
			/**/synthesized_type = /**/ expr(BOOL);
			/**/
			if(synthesized_type != BOOL) {
				fprintf(stderr, "invalid expression type at line %d, whereas expected boolean.\n", line);
				sem_errors++;
			}
			/**/
			/* convention:
			 * 1: jz .LBL1        -- false condition: skip THEN, land on
			 *                       .LBL1 (start of ELSE, or straight to
			 *                       "end if" when there is no ELSE)
			 *    <then-stmt>
			 * 2: jmp .LBL2       -- (only when there IS an else) true
			 *                       condition finished THEN: skip over ELSE
			 *    .LBL1:          -- else branch starts here
			 *    <else-stmt>
			 * 3: .LBL2:          -- end if
			 */
			lbl1 = nextlabel++;
			/*1*/fprintf(objfile, "\tjz .L%d\n", lbl1)/*1*/;
			match(THEN);
			stmt();
			if (lookahead == ELSE) {
				lbl2 = nextlabel++;
				/*2*/fprintf(objfile, "\tjmp .L%d\n", lbl2)/*2*/;
				fprintf(objfile, ".L%d:\n", lbl1);
				match(ELSE);
				stmt();
				/*3*/fprintf(objfile, ".L%d:\n", lbl2)/*3*/;
			} else {
				fprintf(objfile, ".L%d:\n", lbl1);
			}
			break;
		case REPEAT:
			match(REPEAT);
			stmtlist();
			match(UNTIL);
			/**/acctype = /**/ expr(BOOL);
			/**/
			if(acctype != BOOL) {
				fprintf(stderr, "invalid expression type at line %d, whereas expected boolean.\n", line);
				sem_errors++;
			}
			/**/
			break;
		case WHILE:
			match(WHILE);
			/**/acctype = /**/ expr(BOOL);
			/**/
			if(acctype != BOOL) {
				fprintf(stderr, "invalid expression type at line %d, whereas expected boolean.\n", line);
				sem_errors++;
			}
			/**/
			match(DO);
			stmt();
		default:
			; // empty statement
	}
}

// expr -> smpexpr [ RELOP smpexpr]
int expr(int priortype) // it might be a logical type
{
	int lefttype = smpexpr(priortype);// t1 stores the first member type

	if (isrelop()) {

		match(lookahead);

		int righttype = smpexpr(VOID);// t2 stores the second member type, on its own

		/**/
		int combined = iscompat(lefttype, righttype);
		if (combined == 0 || combined == BOOL) {
			fprintf(stderr, "comparison between incompatible types at line %d.\n", line);
			sem_errors++;
		}
		/**/

		return BOOL;// a comparison always synthesizes a boolean result
	}

	return iscompat(priortype,lefttype);
}

// note: "acctype" is the type expected by the caller's context (e.g. BOOL for
// an IF/WHILE condition), kept for interface compatibility; it is NOT used to
// seed the type accumulation below, since this function always synthesizes
// its own numeric type bottom-up from its factors, independent of what the
// caller eventually expects (that comparison is done by the caller, in expr()).
int smpexpr(int acctype)
{
	/**/char name[MAXIDLEN+1]/**/;
	/**/int newtype = VOID;/**/
	/**/int var_descriptor;/**/
	if (lookahead == '+' || lookahead == '-') {
		match(lookahead);
	}

	_T: // term begin

	_F: // factor begin

	switch(lookahead) {
		case UINT:// int32 => movl $<n>, %eax
			/**/fprintf(objfile, "\tmovl $%s, %%eax\n", lexeme);/**/
			match(UINT);
			newtype = iscompat(newtype, INT32);
			break;
		case FLT:// flt32 -> REAL
			/**/
			{
				float value = (float)atof(lexeme);
				int32_t bits;
				memcpy(&bits, &value, sizeof bits);
				fprintf(objfile, "\tmovl $%d, %%eax\n", bits);
				fprintf(objfile, "\tmovd %%eax, %%xmm0\n");
			}
			/**/
			match(FLT);
			newtype = iscompat(newtype, FLT32);
			break;
		case TRUE:
			fprintf(objfile, "\tmovl $1, %%eax\n");
			match(TRUE);
			newtype = iscompat(newtype, BOOL);
			break;
		case FALSE:
			fprintf(objfile, "\tmovl $0, %%eax\n");
			match(FALSE);
			newtype = iscompat(newtype, BOOL);
			break;
		case ID:
			/**/
			strcpy(name, lexeme);
			var_descriptor = symtab_lookup(name);
			// match(ID) must happen BEFORE dispatching on objtype: a
			// function call needs to see whatever comes right after its
			// own name (an optional "(" for the argument list), not the
			// name token itself.
			match(ID);
			if (var_descriptor < 0) {
				fprintf(stderr, "%s undefined at line %d.\n",
						name, line);
				sem_errors++;
			} else {
				switch(symtab[var_descriptor].objtype) {
					case VARIABLE:
						{
							char operand[MAXSTRLEN+16];
							resolve_operand(var_descriptor, operand);
							switch(symtab[var_descriptor].type) {
								case INT32:
								case BOOL: // represented the same way as INT32: 0/1 in %eax
									fprintf(objfile, "\tmovl %s, %%eax\n", operand);
									break;
								case FLT32:
									fprintf(objfile, "\tmovss %s, %%xmm0\n", operand);
									break;
							}
						}
						newtype = iscompat(newtype, symtab[var_descriptor].type);
						break;
					case FUNCTYPE:
						newtype = iscompat(newtype, emit_call(var_descriptor));
						break;
					default:// procedure
						fprintf(stderr, "procedure '%s' cannot be used in an expression at line %d.\n", name, line);
						sem_errors++;
				}
			}
			/**/
			break;
		case '(':
			match('('); newtype = iscompat(newtype, expr(VOID)); match(')');
			break;
		default:
			// no valid factor at all under the current token: report and
			// return without recursing into expr()/smpexpr() -- unlike the
			// '(' case above, there is nothing to parse here, so calling
			// expr() anyway would re-enter this same default case with the
			// very same (unconsumed) lookahead whenever it is also a panic-
			// mode synchronization token, recursing without end instead of
			// unwinding so the enclosing match() calls can resynchronize.
			fprintf(stderr, "expected an expression at line %d.\n", line);
			syn_errors++;
	}
	// is there a pending * or / (or integer div/mod) operations:

	// if (lookahead == otimes)
	if (lookahead == '*' || lookahead == '/' || lookahead == DIV || lookahead == MOD) {
		/**/
		int oper = lookahead;
		match(oper);
		if (!is_op_compat(newtype, oper)) {
			if (oper == DIV || oper == MOD) {
				fprintf(stderr, "'%s' requires integer operands at line %d.\n",
						oper == DIV ? "div" : "mod", line);
			} else {
				fprintf(stderr, "operator '%c' not compatible with the accumulated type at line %d.\n", oper, line);
			}
			sem_errors++;
		} else if (oper == '/') {
			newtype = FLT32;// division is always real, even between integers
		}
		// DIV/MOD keep the accumulated type as-is (already checked integer above)
		/**/
		goto _F;
	}

	// product end: term ready


	// if (lookahead == oplus)
	if (lookahead == '+' || lookahead == '-') {
		/**/
		int oper = lookahead;
		match(oper);
		if (!is_op_compat(newtype, oper)) {
			fprintf(stderr, "operator '%c' not compatible with the accumulated type at line %d.\n", oper, line);
			sem_errors++;
		}
		/**/
		goto _T;
	}

	// summation end

	return newtype;
}

int isFIRST(void)
{
	switch(lookahead) {
		case '+': case '-': case ID: case FLT: case '(': return lookahead;
	}
	return 0;
}

int isrelop(void)
{
	switch (lookahead) {
		case GEQ:
		case '>':
		case '<':
		case LEQ:
		case NEQ:
		case '=':
			return lookahead;
	}
	return 0;
}

// checks whether "oper" (+ - * / div mod) may be applied to a value already
// of type "acctype". '+ - * /' work over any numeric type (AND, OR, NOT are
// still out of scope here); DIV/MOD additionally require integer operands,
// since integer division/remainder isn't meaningful over a real.
int is_op_compat(int acctype, int oper)
{
	switch(oper) {
		case '+': case '-': case '*': case '/':
			switch(acctype) {
				case INT32: case INT64: case FLT32: case FLT64:
					return acctype;
			}
			break;
		case DIV: case MOD:
			switch(acctype) {
				case INT32: case INT64:
					return acctype;
			}
			break;
	}
	return 0;// operator not supported for this type in the required subset
}

// combines two internal type codes, applying numeric promotion: mixing an
// integer with a real promotes the result to real (never the other way
// around); a boolean is only compatible with another boolean. Returns 0 when
// the combination is not allowed.
int iscompat(int acctype, int newtype)
{
	// sanity check
	if (!(acctype >= VOID && acctype <= FLT64)) return 0;
	if (!(newtype >= VOID && newtype <= FLT64)) return 0;

	if (acctype == VOID) return newtype;// nothing accumulated yet
	if (newtype == VOID) return acctype;

	if (acctype == BOOL || newtype == BOOL) {
		return (acctype == BOOL && newtype == BOOL) ? BOOL : 0;
	}

	// numeric promotion: a real operand "contaminates" the result into real
	if (acctype == FLT64 || newtype == FLT64) return FLT64;
	if (acctype == FLT32 || newtype == FLT32) return FLT32;
	if (acctype == INT64 || newtype == INT64) return INT64;
	return INT32;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// static-link / activation-record helpers (see the README for the full
// calling-convention writeup: frame layout, argument push order, etc.)
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// emits code that chases "hops" (> 0) static links from the current frame
// into register "reg", leaving in "reg" a pointer to the activation record
// that is "hops" lexical levels above the current one.
static void emit_chase_static_link(int hops, const char *reg)
{
	fprintf(objfile, "\tmovq 16(%%rbp), %s\n", reg);
	for (int i = 1; i < hops; i++) {
		fprintf(objfile, "\tmovq 16(%s), %s\n", reg, reg);
	}
}

// builds (into buf, which must be at least MAXSTRLEN+16 bytes) the assembly
// operand text to access the storage of symtab entry "descriptor" from the
// current point (lexlvl), chasing the static-link chain first (emitted
// directly to objfile) when the symbol lives in an outer, enclosing
// activation record, and adding one extra dereference for a VAR parameter
// (whose slot holds a pointer, not the value itself).
static void resolve_operand(int descriptor, char *buf)
{
	int hops = lexlvl - symtab[descriptor].declvl;
	const char *reg = "%rbp";
	if (hops > 0) {
		emit_chase_static_link(hops, "%r11");
		reg = "%r11";
	}
	if (symtab[descriptor].byref) {
		fprintf(objfile, "\tmovq %s(%s), %%r11\n", symtab[descriptor].offset, reg);
		sprintf(buf, "(%%r11)");
	} else {
		sprintf(buf, "%s(%s)", symtab[descriptor].offset, reg);
	}
}

// parses an optional "(" exprlist ")" call-argument list against the
// parameter descriptors [paramfirst,paramlast) of "descriptor" (checking
// arity, per-argument type compatibility, and that a VAR argument is a
// variable), pushes the arguments (in source/declaration order -- see the
// README for why that, paired with symtab_assign_param_offsets()'s reversed
// offsets, needs no instruction-level reordering), pushes the computed
// static link, emits the call, and cleans up the stack. Returns the callee's
// type (meaningful when called from smpexpr() with a function).
static int emit_call(int descriptor)
{
	int first = symtab[descriptor].paramfirst;
	int last = symtab[descriptor].paramlast;
	int expected = last - first;
	int got = 0;

	if (lookahead == '(') {
		match('(');
		if (lookahead != ')') {
			for (;;) {
				int paramdesc = (got < expected) ? first + got : -1;

				if (paramdesc > -1 && paramdescs[paramdesc].byref) {
					if (lookahead != ID) {
						fprintf(stderr, "argument %d of '%s' requires a variable (VAR parameter) at line %d.\n",
								got + 1, symtab[descriptor].name, line);
						sem_errors++;
						expr(VOID); // parse and discard, to keep recovering
						fprintf(objfile, "\tsubq $8, %%rsp\n"); // keep the stack balanced
					} else {
						char argname[MAXIDLEN+1];
						strcpy(argname, lexeme);
						int argdesc = symtab_lookup(argname);
						match(ID);
						if (argdesc < 0) {
							fprintf(stderr, "%s undefined at line %d.\n", argname, line);
							sem_errors++;
							fprintf(objfile, "\tsubq $8, %%rsp\n");
						} else {
							char operand[MAXSTRLEN+16];
							resolve_operand(argdesc, operand);
							fprintf(objfile, "\tleaq %s, %%r10\n", operand);
							fprintf(objfile, "\tpushq %%r10\n");
							if (!iscompat(paramdescs[paramdesc].type, symtab[argdesc].type)) {
								fprintf(stderr, "incompatible argument %d type in call to '%s' at line %d.\n",
										got + 1, symtab[descriptor].name, line);
								sem_errors++;
							}
						}
					}
				} else {
					int argtype = expr(VOID);
					if (argtype == FLT32 || argtype == FLT64) {
						fprintf(objfile, "\tsubq $8, %%rsp\n");
						fprintf(objfile, "\tmovss %%xmm0, (%%rsp)\n");
					} else {
						fprintf(objfile, "\tpushq %%rax\n");
					}
					if (paramdesc > -1 && !iscompat(paramdescs[paramdesc].type, argtype)) {
						fprintf(stderr, "incompatible argument %d type in call to '%s' at line %d.\n",
								got + 1, symtab[descriptor].name, line);
						sem_errors++;
					}
				}

				got++;
				if (lookahead == ',') {
					match(',');
					continue;
				}
				break;
			}
		}
		match(')');
	}

	if (got != expected) {
		fprintf(stderr, "'%s' expects %d argument(s), got %d, at line %d.\n",
				symtab[descriptor].name, expected, got, line);
		sem_errors++;
	}

	// static link to pass: hops from here to the scope enclosing the callee
	int hops = lexlvl - symtab[descriptor].declvl;
	if (hops == 0) {
		fprintf(objfile, "\tpushq %%rbp\n");
	} else {
		emit_chase_static_link(hops, "%r10");
		fprintf(objfile, "\tpushq %%r10\n");
	}

	fprintf(objfile, "\tcall %s\n", symtab[descriptor].offset);
	fprintf(objfile, "\taddq $%d, %%rsp\n", 8 * (got + 1));

	return symtab[descriptor].type;
}

// synchronization set for panic-mode error recovery: statement/block
// boundary tokens for this specific grammar (no FOR/CASE to worry about)
static int is_sync_token(int token)
{
	switch (token) {
		case ';': case END: case UNTIL: case ELSE: case '.':
			return 1;
	}
	return 0;
}

// match is the first interface connecting lexer and parser
void match(int required)
{
	if (lookahead == required) {
		lookahead = gettoken(targetfile);
		return;
	}

	// syntax error: report it, then recover instead of exiting
	if (isprint(lookahead)) {
		fprintf(stderr, "%s mismatch at line %d\n", lexeme, line);
	} else {
		fprintf(stderr, "token %s mismatch at line %d\n", lexeme, line);
	}
	syn_errors++;

	// panic-mode recovery: skip tokens until the token that was actually
	// expected turns up (clean recovery) or a synchronization point for this
	// grammar is reached; EOF always bounds the skip, so this never loops
	// forever, and a single bad token does not cascade into a run of
	// unrelated diagnostics for everything that follows it.
	//
	// gettoken()'s final fallback is a bare getc(), which returns the
	// standard EOF sentinel (-1) at end of file -- NOT 0 (no token in this
	// lexer is ever 0). Checking from EOF here is what lets this loop
	// terminate on a source file where, e.g., an unclosed "{" comment
	// silently swallows everything up to the end of the file.
	while (lookahead != required && lookahead != EOF && !is_sync_token(lookahead)) {
		lookahead = gettoken(targetfile);
	}

	if (lookahead == required) {
		lookahead = gettoken(targetfile);
	}
	// else: left sitting on the sync token (or EOF) for the caller's own
	// structure (stmtlist/block/etc, which already check for these tokens)
	// to continue from -- no forward progress is forced here on purpose.
}
