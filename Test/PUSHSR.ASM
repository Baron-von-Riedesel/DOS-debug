
;--- (dis)assembler: push/pop segment registers
;--- create: jwasm -mz pushsr.asm
;--- v2.52: the disassembler should now handle operand size prefixes for push/pop segreg

	.286
	.MODEL small
	.stack 1024
	.dosseg
	.386

@push macro sr
	db 66h
	push sr
endm
@pop macro sr
	db 66h
	pop sr
endm

	.code

main proc c

	int 3
	ret

	@push cs
;	@pop cs
	nop
	@push ss
	@pop  ss
	nop
	@push ds
	@pop ds
	nop
	@push es
	@pop es
	nop
	@push fs
	@pop fs
	nop
	@push gs
	@pop gs

main endp

start proc
	call main
	mov ax,4c00h
	int 21h
start endp

	END start

