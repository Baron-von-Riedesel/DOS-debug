
;--- debugger entries for real-mode
;--- a) program termination
;--- b) exceptions ( 0, 1, 2, 3, 6, 7, C, D, E )
;--- c) sysreq pressed

;--- v2.0: code changed so [run_int] is set only if entry is from
;--- debuggee. If debugger is reentered because of an exception inside
;--- the debugger, this must not be modified anymore.

if INT22
;--- debugger's int 22h (program termination) handler.
;--- there's no need to preserve registers.

intr22:
	cli
	mov cs:[run_int], INT22MSG	;remember interrupt type
	mov cs:[lastcmd], offset dmycmd
	jmp intrtn_progtrm

endif

@SetRunInt macro intno, msg, nojmp
if SKCMD
	push ax
	mov ax, msg or (intno shl 8)
else
	mov cs:[run_int], msg
endif
ifb <nojmp>
	jmp intrtnr		;jump to register saving routine
endif
endm

;--- Interrupt 0 (divide error) handler.

intr00:
	@SetRunInt 0, EXC00MSG


if CATCHINT01

 if BOOTDBG         ;v2.51: MS-DOS 7.1 won't init int 01/03 if sign "JP" is found
	db "JP"
 endif
;--- Interrupt 1 (single-step interrupt) handler.

intr01:
 if NOEXC01INDBG
	cmp cs:[bInDbg],0
	jnz @F
 endif
	@SetRunInt 1, EXC01MSG
 if NOEXC01INDBG
@@:
	iret			; just ignore the exception if in debug
 endif
 
endif

if CATCHINT02
intr02:
	@SetRunInt 2, EXC02MSG
endif

if CATCHINT06

intr06:
	@SetRunInt 6, EXC06MSG

endif

if CATCHINT07

intr07:
	cmp cs:[bInDbg],0
	jz @F
	mov ax, EXC07MSG
	jmp ue_intxx
@@:
	@SetRunInt 7, EXC07MSG

endif

if CATCHINT0C

NotOurInt0C:
	jmp cs:[oldi0C]

intr0C:
 if MCLOPT
	cmp cs:[bMPicB], 20h
	jae @F
 endif
	push ax
	mov al, 0Bh		; get ISR mask from PIC
	out 20h, al
	in al, 20h
	test al, 10h	; IRQ4 (int 0Ch) occured?
	pop ax
	jnz NotOurInt0C
@@:
	cmp cs:[bInDbg],0
	jz @F
	mov ax, EXC0CMSG
	jmp ue_intxx
@@:
	@SetRunInt 12, EXC0CMSG

endif

if CATCHINT0D

NotOurInt0D:
	jmp cs:[oldi0D]

intr0D:
 if MCLOPT
	cmp cs:[bMPicB], 20h
	jae @F
 endif
	push ax
	mov al, 0Bh		; get ISR mask from PIC
	out 20h, al
	in al, 20h
	test al, 20h	; IRQ5 (int 0Dh) occured?
	pop ax
	jnz NotOurInt0D
@@:
	cmp cs:[bInDbg],0
	jz @F
	mov ax, EXC0DMSG
	jmp ue_intxx
@@:
	@SetRunInt 13, EXC0DMSG

endif

if CATCHSYSREQ

@@:
	jmp cs:[oldisrq]
intrsrq:
	cmp cs:[bInDbg],0
	jnz @B
 if SYSRQINT eq 15h
	cmp ax, 8501h	;sysreq released?
	jnz @B
 else
	pushf
	push cs
	call @B
	push ds
	push ax
	xor ax, ax
	mov ds, ax
	pop ax
	test byte ptr ds:[418h], 4	;bit should be set while sysreq is pressed
	pop ds
	jnz @F
	iret
@@:
 endif
 if ?DPMI
	inc cs:[bNoHook2F]	; disable hooking
 endif
	@SetRunInt -1,SYSRQMSG

endif

;--- Interrupt 3 (breakpoint interrupt) handler.

intr03:
if SKIPBPINDBG
	cmp cs:[bInDbg],0
	jz @F
	mov ax, EXC03MSG
	jmp ue_intxx
@@:
endif
	@SetRunInt 3, EXC03MSG, 0

intrtnr proc

	cli					;just in case
if SKCMD
	mov cs:[run_intw],ax
	pop ax
endif
	pop cs:[regs.rIP]	;recover things from stack
if ?PM
	mov word ptr cs:[regs.rIP+2],0
endif
	pop cs:[regs.rCS]
	pop cs:[regs.rFL]
intrtn_progtrm::		;<--- int 22h
	mov cs:[regs.rSS],ss;save stack position
	sizeprf
	mov cs:[regs.rSP],sp
	mov sp,cs			; "push cs", "pop ss" without modifying [SP-2]
	mov ss,sp
	mov sp,offset regs.rSS

;--- fall thru to intrtn

intrtnr endp
