
;--- (dis)assembler: push n 
;--- create: jwasm -mz ret.asm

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

	push  1
	push -1
	pushd  1
	pushd -1

	push  100h
	push -100h
	pushd  10000h
	pushd -10000h

	END start

