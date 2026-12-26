
;--- test handling of exc 00 (divide error)
;--- v2.52: test sk cmd

    .model small
    .dosseg
    .stack 1024

    .code

start:
	mov ax,1
	cwd
	mov bx,0
	div bx

	mov ax, 4C00h
	int 21h

    end start
