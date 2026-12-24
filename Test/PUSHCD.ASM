
;--- 32-bit variant of PUSHC.ASM

	.386
	.model small
	.dosseg
	.stack 1024

	.code

start32:
	int 3
	mov ax, 4C00h
	int 21h

	push  1
	push -1
	pushw  1
	pushw -1
	push  100h
	push -100h
	pushw  100h
	pushw -100h

	include initpm.inc

	end start
