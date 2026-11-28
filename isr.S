.altmacro
.text

.macro STUB n
isr_stub_\n:
.if ((0x60227D00 >> \n) & 1) == 0
	pushq $0
.endif
	pushq $\n
	jmp isr_common
.endm

.set i, 0
.rept 48
	STUB %i
	.set i, i+1
.endr

isr_common:
	pushq %rax
	pushq %rbx
	pushq %rcx
	pushq %rdx
	pushq %rsi
	pushq %rdi
	pushq %rbp
	pushq %r8
	pushq %r9
	pushq %r10
	pushq %r11
	pushq %r12
	pushq %r13
	pushq %r14
	pushq %r15
	movq %rsp, %rdi
	movq %rsp, %rbp
	andq $-16, %rsp
	cld
	call exception_handler
	movq %rbp, %rsp
	popq %r15
	popq %r14
	popq %r13
	popq %r12
	popq %r11
	popq %r10
	popq %r9
	popq %r8
	popq %rbp
	popq %rdi
	popq %rsi
	popq %rdx
	popq %rcx
	popq %rbx
	popq %rax
	addq $16, %rsp
	iretq

.macro ENTRY n
	.quad isr_stub_\n
.endm

.section .data
.globl isr_table
isr_table:
.set i, 0
.rept 48
	ENTRY %i
	.set i, i+1
.endr

.section .note.GNU-stack,"",@progbits
