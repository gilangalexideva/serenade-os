.text

.globl switch_to
switch_to:
	pushq %rbp
	pushq %rbx
	pushq %r12
	pushq %r13
	pushq %r14
	pushq %r15
	movq %rsp, (%rdi)
	movq %rsi, %rsp
	popq %r15
	popq %r14
	popq %r13
	popq %r12
	popq %rbx
	popq %rbp
	ret

.globl thread_trampoline
thread_trampoline:
	sti
	movq %r12, %rdi
	callq *%r13
	callq thread_exit
1:	hlt
	jmp 1b

.section .note.GNU-stack,"",@progbits
