	.file	"test-as.c"
	.text
	.globl	main
	.type	main, @function
main:
.LFB0:
	.cfi_startproc
	# Prologue
	# save last base pointer
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	# copy current stack top to new base pointer
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movl	$1, -4(%rbp) # x = 1;
	movl	$2, -8(%rbp) # y = 2;
	movl	$3, -12(%rbp)# z = 3;
	movl	$0, %eax
	# Epilogue
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE0:
	.size	main, .-main
	.ident	"GCC: (GNU) 15.2.1 20250808 (Red Hat 15.2.1-1)"
	.section	.note.GNU-stack,"",@progbits
