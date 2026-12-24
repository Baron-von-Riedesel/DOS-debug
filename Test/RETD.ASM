
;--- 32-bit variant of RET.ASM

	.386
	.model small
	.dosseg
	.stack 1024

	.code

start32:
	int 3
	mov ax, 4C00h
	int 21h

	ret      ;1

	db 66h   ;2
	ret

	ret 4    ;3

	db 66h   ;4
	ret 4

	retf     ;5

	db 66h   ;6
	retf

	retf 4   ;7

	db 66h   ;8
	retf 4

	db 0cfh  ;9 (=IRET)

	db 66h   ;10
	db 0cfh

	include initpm.inc

	end start
