
;--- (dis)assembler: ret/ret n, retf/retf n, iret
;--- create: jwasm -mz ret.asm
;--- v2.52: the disassembler should now handle operand size prefixes for ret/ret n

	.286
	.MODEL small
	.stack 1024
	.dosseg
	.386

	.code

start:
	int 3
	mov ax,4c00h
	int 21h

	ret      ;1

	db 66h   ;2
	ret

	ret 2    ;3

	db 66h   ;4
	ret 2

	retf     ;5

	db 66h   ;6
	retf

	retf 4   ;7

	db 66h   ;8
	retf 4

	db 0cfh  ;9 (=IRET)

	db 66h   ;10
	db 0cfh

	END start

