	.file	"lexer.c"
	.text
	.globl	line
	.data
	.align 4
	.type	line, @object
	.size	line, 4
line:
	.long	1
	.globl	lexeme
	.bss
	.align 32
	.type	lexeme, @object
	.size	lexeme, 257
lexeme:
	.zero	257
	.text
	.globl	skipspaces
	.type	skipspaces, @function
skipspaces:
.LFB0:
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	pushq	%rbx
	subq	$40, %rsp
	.cfi_offset 3, -24
	movq	%rdi, -40(%rbp)
	jmp	.L2
.L3:
	cmpl	$10, -20(%rbp)
	jne	.L2
	movl	line(%rip), %eax
	addl	$1, %eax
	movl	%eax, line(%rip)
.L2:
	call	__ctype_b_loc
	movq	(%rax), %rbx
	movq	-40(%rbp), %rax
	movq	%rax, %rdi
	call	getc
	movl	%eax, -20(%rbp)
	movl	-20(%rbp), %eax
	cltq
	addq	%rax, %rax
	addq	%rbx, %rax
	movzwl	(%rax), %eax
	movzwl	%ax, %eax
	andl	$8192, %eax
	testl	%eax, %eax
	jne	.L3
	movq	-40(%rbp), %rdx
	movl	-20(%rbp), %eax
	movq	%rdx, %rsi
	movl	%eax, %edi
	call	ungetc
	nop
	movq	-8(%rbp), %rbx
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE0:
	.size	skipspaces, .-skipspaces
	.globl	isASGN
	.type	isASGN, @function
isASGN:
.LFB1:
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	getc
	movb	%al, lexeme(%rip)
	movzbl	lexeme(%rip), %eax
	cmpb	$58, %al
	jne	.L5
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	getc
	movb	%al, lexeme+1(%rip)
	movzbl	lexeme+1(%rip), %eax
	cmpb	$61, %al
	jne	.L6
	movb	$0, lexeme+2(%rip)
	movl	$1030, %eax
	jmp	.L7
.L6:
	movzbl	lexeme+1(%rip), %eax
	movsbl	%al, %eax
	movq	-8(%rbp), %rdx
	movq	%rdx, %rsi
	movl	%eax, %edi
	call	ungetc
.L5:
	movzbl	lexeme(%rip), %eax
	movsbl	%al, %eax
	movq	-8(%rbp), %rdx
	movq	%rdx, %rsi
	movl	%eax, %edi
	call	ungetc
	movl	$0, %eax
.L7:
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE1:
	.size	isASGN, .-isASGN
	.globl	isRELOP
	.type	isRELOP, @function
isRELOP:
.LFB2:
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	getc
	movb	%al, lexeme(%rip)
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	getc
	movb	%al, lexeme+1(%rip)
	movb	$0, lexeme+2(%rip)
	movzbl	lexeme(%rip), %eax
	movsbl	%al, %eax
	cmpl	$62, %eax
	je	.L9
	cmpl	$62, %eax
	jg	.L10
	cmpl	$60, %eax
	je	.L11
	cmpl	$61, %eax
	je	.L12
	jmp	.L10
.L11:
	movzbl	lexeme+1(%rip), %eax
	movsbl	%al, %eax
	cmpl	$61, %eax
	je	.L13
	cmpl	$62, %eax
	je	.L14
	jmp	.L18
.L13:
	movl	$1027, %eax
	jmp	.L16
.L14:
	movl	$1028, %eax
	jmp	.L16
.L18:
	movzbl	lexeme+1(%rip), %eax
	movsbl	%al, %eax
	movq	-8(%rbp), %rdx
	movq	%rdx, %rsi
	movl	%eax, %edi
	call	ungetc
	movb	$0, lexeme+1(%rip)
	movl	$60, %eax
	jmp	.L16
.L9:
	movzbl	lexeme+1(%rip), %eax
	movsbl	%al, %eax
	cmpl	$61, %eax
	jne	.L17
	movl	$1029, %eax
	jmp	.L16
.L17:
	movzbl	lexeme+1(%rip), %eax
	movsbl	%al, %eax
	movq	-8(%rbp), %rdx
	movq	%rdx, %rsi
	movl	%eax, %edi
	call	ungetc
	movb	$0, lexeme+1(%rip)
	movl	$62, %eax
	jmp	.L16
.L12:
	movzbl	lexeme+1(%rip), %eax
	movsbl	%al, %eax
	movq	-8(%rbp), %rdx
	movq	%rdx, %rsi
	movl	%eax, %edi
	call	ungetc
	movb	$0, lexeme+1(%rip)
	movl	$61, %eax
	jmp	.L16
.L10:
	movzbl	lexeme+1(%rip), %eax
	movsbl	%al, %eax
	movq	-8(%rbp), %rdx
	movq	%rdx, %rsi
	movl	%eax, %edi
	call	ungetc
	movzbl	lexeme(%rip), %eax
	movsbl	%al, %eax
	movq	-8(%rbp), %rdx
	movq	%rdx, %rsi
	movl	%eax, %edi
	call	ungetc
	movb	$0, lexeme(%rip)
	movl	$0, %eax
.L16:
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE2:
	.size	isRELOP, .-isRELOP
	.section	.rodata
.LC0:
	.string	"%lg"
	.text
	.globl	isNUM
	.type	isNUM, @function
isNUM:
.LFB3:
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	pushq	%rbx
	subq	$40, %rsp
	.cfi_offset 3, -24
	movq	%rdi, -40(%rbp)
	call	__ctype_b_loc
	movq	(%rax), %rbx
	movq	-40(%rbp), %rax
	movq	%rax, %rdi
	call	getc
	movb	%al, lexeme(%rip)
	movzbl	lexeme(%rip), %eax
	movsbq	%al, %rax
	addq	%rax, %rax
	addq	%rbx, %rax
	movzwl	(%rax), %eax
	movzwl	%ax, %eax
	andl	$2048, %eax
	testl	%eax, %eax
	je	.L20
	movzbl	lexeme(%rip), %eax
	movsbl	%al, %eax
	movq	-40(%rbp), %rdx
	movq	%rdx, %rsi
	movl	%eax, %edi
	call	ungetc
	leaq	-32(%rbp), %rdx
	movq	-40(%rbp), %rax
	movl	$.LC0, %esi
	movq	%rax, %rdi
	movl	$0, %eax
	call	__isoc23_fscanf
	movq	-32(%rbp), %rax
	movq	%rax, %xmm0
	movl	$.LC0, %esi
	movl	$lexeme, %edi
	movl	$1, %eax
	call	sprintf
	movl	$lexeme, %edi
	call	strlen
	movl	%eax, -24(%rbp)
	movl	$0, -20(%rbp)
	jmp	.L21
.L25:
	movl	-20(%rbp), %eax
	cltq
	movzbl	lexeme(%rax), %eax
	cmpb	$46, %al
	jne	.L22
	movl	$1026, %eax
	jmp	.L26
.L22:
	movl	-20(%rbp), %eax
	cltq
	movzbl	lexeme(%rax), %eax
	movsbl	%al, %eax
	movl	%eax, %edi
	call	toupper
	cmpl	$69, %eax
	jne	.L24
	movl	$1026, %eax
	jmp	.L26
.L24:
	addl	$1, -20(%rbp)
.L21:
	movl	-20(%rbp), %eax
	cmpl	-24(%rbp), %eax
	jl	.L25
	movl	$1025, %eax
	jmp	.L26
.L20:
	movzbl	lexeme(%rip), %eax
	movsbl	%al, %eax
	movq	-40(%rbp), %rdx
	movq	%rdx, %rsi
	movl	%eax, %edi
	call	ungetc
	movb	$0, lexeme(%rip)
	movl	$0, %eax
.L26:
	movq	-8(%rbp), %rbx
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE3:
	.size	isNUM, .-isNUM
	.globl	isID
	.type	isID, @function
isID:
.LFB4:
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	pushq	%rbx
	subq	$40, %rsp
	.cfi_offset 3, -24
	movq	%rdi, -40(%rbp)
	call	__ctype_b_loc
	movq	(%rax), %rbx
	movq	-40(%rbp), %rax
	movq	%rax, %rdi
	call	getc
	movb	%al, lexeme(%rip)
	movzbl	lexeme(%rip), %eax
	movsbq	%al, %rax
	addq	%rax, %rax
	addq	%rbx, %rax
	movzwl	(%rax), %eax
	movzwl	%ax, %eax
	andl	$1024, %eax
	testl	%eax, %eax
	je	.L28
	movl	$1, -20(%rbp)
	jmp	.L29
.L30:
	cmpl	$255, -20(%rbp)
	jg	.L29
	addl	$1, -20(%rbp)
.L29:
	call	__ctype_b_loc
	movq	(%rax), %rbx
	movq	-40(%rbp), %rax
	movq	%rax, %rdi
	call	getc
	movl	%eax, %edx
	movl	-20(%rbp), %eax
	cltq
	movb	%dl, lexeme(%rax)
	movl	-20(%rbp), %eax
	cltq
	movzbl	lexeme(%rax), %eax
	movsbq	%al, %rax
	addq	%rax, %rax
	addq	%rbx, %rax
	movzwl	(%rax), %eax
	movzwl	%ax, %eax
	andl	$8, %eax
	testl	%eax, %eax
	jne	.L30
	movl	-20(%rbp), %eax
	cltq
	movzbl	lexeme(%rax), %eax
	movsbl	%al, %eax
	movq	-40(%rbp), %rdx
	movq	%rdx, %rsi
	movl	%eax, %edi
	call	ungetc
	movl	-20(%rbp), %eax
	cltq
	movb	$0, lexeme(%rax)
	movl	$lexeme, %edi
	call	iskeyword
	movl	%eax, -24(%rbp)
	cmpl	$0, -24(%rbp)
	je	.L31
	movl	-24(%rbp), %eax
	jmp	.L32
.L31:
	movl	$1024, %eax
	jmp	.L32
.L28:
	movzbl	lexeme(%rip), %eax
	movsbl	%al, %eax
	movq	-40(%rbp), %rdx
	movq	%rdx, %rsi
	movl	%eax, %edi
	call	ungetc
	movb	$0, lexeme(%rip)
	movl	$0, %eax
.L32:
	movq	-8(%rbp), %rbx
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE4:
	.size	isID, .-isID
	.globl	isUINT
	.type	isUINT, @function
isUINT:
.LFB5:
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	pushq	%rbx
	subq	$40, %rsp
	.cfi_offset 3, -24
	movq	%rdi, -40(%rbp)
	movq	-40(%rbp), %rax
	movq	%rax, %rdi
	call	getc
	movb	%al, lexeme(%rip)
	call	__ctype_b_loc
	movq	(%rax), %rax
	movzbl	lexeme(%rip), %edx
	movsbq	%dl, %rdx
	addq	%rdx, %rdx
	addq	%rdx, %rax
	movzwl	(%rax), %eax
	movzwl	%ax, %eax
	andl	$2048, %eax
	testl	%eax, %eax
	je	.L34
	movzbl	lexeme(%rip), %eax
	cmpb	$48, %al
	jne	.L35
	movb	$0, lexeme+1(%rip)
	movl	$1025, %eax
	jmp	.L36
.L35:
	movl	$1, -20(%rbp)
	jmp	.L37
.L38:
	addl	$1, -20(%rbp)
.L37:
	call	__ctype_b_loc
	movq	(%rax), %rbx
	movq	-40(%rbp), %rax
	movq	%rax, %rdi
	call	getc
	movl	%eax, %edx
	movl	-20(%rbp), %eax
	cltq
	movb	%dl, lexeme(%rax)
	movl	-20(%rbp), %eax
	cltq
	movzbl	lexeme(%rax), %eax
	movsbq	%al, %rax
	addq	%rax, %rax
	addq	%rbx, %rax
	movzwl	(%rax), %eax
	movzwl	%ax, %eax
	andl	$2048, %eax
	testl	%eax, %eax
	jne	.L38
	movl	-20(%rbp), %eax
	cltq
	movzbl	lexeme(%rax), %eax
	movsbl	%al, %eax
	movq	-40(%rbp), %rdx
	movq	%rdx, %rsi
	movl	%eax, %edi
	call	ungetc
	movl	-20(%rbp), %eax
	cltq
	movb	$0, lexeme(%rax)
	movl	$1025, %eax
	jmp	.L36
.L34:
	movzbl	lexeme(%rip), %eax
	movsbl	%al, %eax
	movq	-40(%rbp), %rdx
	movq	%rdx, %rsi
	movl	%eax, %edi
	call	ungetc
	movl	$0, %eax
.L36:
	movq	-8(%rbp), %rbx
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE5:
	.size	isUINT, .-isUINT
	.globl	gettoken
	.type	gettoken, @function
gettoken:
.LFB6:
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$32, %rsp
	movq	%rdi, -24(%rbp)
	movq	-24(%rbp), %rax
	movq	%rax, %rdi
	call	skipspaces
	movq	-24(%rbp), %rax
	movq	%rax, %rdi
	call	isID
	movl	%eax, -4(%rbp)
	cmpl	$0, -4(%rbp)
	je	.L40
	movl	-4(%rbp), %eax
	jmp	.L41
.L40:
	movq	-24(%rbp), %rax
	movq	%rax, %rdi
	call	isNUM
	movl	%eax, -4(%rbp)
	cmpl	$0, -4(%rbp)
	je	.L42
	movl	-4(%rbp), %eax
	jmp	.L41
.L42:
	movq	-24(%rbp), %rax
	movq	%rax, %rdi
	call	isASGN
	movl	%eax, -4(%rbp)
	cmpl	$0, -4(%rbp)
	je	.L43
	movl	-4(%rbp), %eax
	jmp	.L41
.L43:
	movq	-24(%rbp), %rax
	movq	%rax, %rdi
	call	isRELOP
	movl	%eax, -4(%rbp)
	cmpl	$0, -4(%rbp)
	je	.L44
	movl	-4(%rbp), %eax
	jmp	.L41
.L44:
	movq	-24(%rbp), %rax
	movq	%rax, %rdi
	call	getc
	movl	%eax, -4(%rbp)
	movl	-4(%rbp), %eax
.L41:
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6:
	.size	gettoken, .-gettoken
	.ident	"GCC: (GNU) 15.2.1 20250808 (Red Hat 15.2.1-1)"
	.section	.note.GNU-stack,"",@progbits
