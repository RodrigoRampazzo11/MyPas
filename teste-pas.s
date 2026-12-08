	movl a, %eax
	movl b, %eax
	jz .L1
	movl a, %eax
	pushl %eax
	movl b, %eax
	pushl %eax
	movl $3, %eax
	movl a, %eax
	movl $0, %eax
	jz .L2
	movl b, %eax
	pushl %eax
	movl c, %eax
	pushl %eax
	movl a, %eax
	<stmt2.as>
	jmp .L3
.L2:
	movl a, %eax
	pushl %eax
	movl b, %eax
	pushl %eax
	movl c, %eax
	imull (%esp)
	<stmt2.as>
.L3:
	<stmt1.as>
	jmp .L4
.L1:
	movl b, %eax
	pushl %eax
	movl a, %eax
	<stmt1.as>
.L4:
.L5:
	movl a, %eax
	pushl %eax
	movl b, %eax
	movl $0, %eax
	jz .L6
	movl b, %eax
	jmp .L5
.L6:
