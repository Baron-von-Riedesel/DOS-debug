
;--- 32-bit variant of PUSHSR.ASM

	.386
	.model small
	.dosseg
	.stack 1024

@pushw macro sr
	db 66h
	push sr
endm
@popw macro sr
	db 66h
	pop sr
endm

	.code

start32:
	int 3
	mov ax, 4C00h
	int 21h

;--- PUSH/POP WORD PTR <segreg> or PUSHW <segreg> won't add a size prefix!
;--- that's compatible with Masm.

	@pushw cs
	@pushw ss
	@pushw ds
	@pushw es
	@pushw fs
	@pushw gs
	@popw ss
	@popw ds
	@popw es
	@popw fs
	@popw gs
	nop
	nop

	include initpm.inc

	end start
