
;--- debugger entries for PL0 protected-mode
;--- a) exceptions ( 0, 1, 2, 3, 6, 7, C, D, E )
;--- b) sysreq pressed

;--- v2.0: code changed so [run_int] is set only if entry is from
;--- debuggee. If debugger is reentered because of an exception inside
;--- the debugger, this var must not be modified anymore.

SKIPINTGPF equ 1	; ignore GPFs caused by INT xx

;--- stack size problem: if "SAFESS equ 0" it's assumed that ring0 stack
;--- is 32-bit - which may not be true. if ring0 ss is 16-bit, but
;--- ring3 ss is 32-bit, hiword esp may be != 0 and the debugger will crash.

SAFESS equ 1

;--- low-level SYSREQ: 1=don't rely on BIOS data, access port 60h

ifndef LLSYSREQ
LLSYSREQ equ 0
endif

	.386

;--- it's firmly assumed that the IDT GATES we modified are 32-bit.

IRET32 struct
_eip	dd ?
_cs		dd ?
_efl	dd ?
IRET32 ends

FAULT32 struct
_errc   dd ?
	IRET32 <>
FAULT32 ends

EXCFR struct
_ret dw ?
wMsg dw ?
	FAULT32 <>
EXCFR ends

if CHKIOPL

CIIFR struct
dwESI	dd ?
wAX		dw ?
wDS		dw ?
wRet	dw ?
		EXCFR <>
CIIFR ends        

;--- check if at cs:(e)ip is an IOPL-sensitive instruction that
;--- caused a GPF; called only if PL > 0 and IOPL==0.
;--- in: ESP = CIIFR
;--- out: C if yes

checkioplinstr proc
	push ds
	push ax
	push esi
	lds esi, fword ptr [esp].CIIFR._eip
	cld
	lodsb ds:[esi]
	cmp al, 0FAh	;CLI?
	jz isiopl
	cmp al, 0FBh	;STI?
	jz isiopl
if SKIPINTGPF
	cmp al, 0CDh	;INT XX? ( causes GPF if gate's DPL=0 )
	jz isiopl
endif
	jmp ci1
@@:
	lodsb ds:[esi]
ci1:
	cmp al, 0F3h	;REP?
	jz @B
	cmp al, 066h	;size prefix?
	jz @B

;--- E4/E5/E6/E7? IN AL/AX,XX - OUT XX,AL/AX
;--- EC/ED/EE/EF? IN AL/AX,DX - OUT DX,AL/AX
;--- 6C/6D/6E/6F? INSB/INSW   - OUTSB/OUTSW

	and al, 0FCh
	cmp al, 0E4h
	jz isiopl
	cmp al, 0ECh
	jz isiopl
	cmp al, 6Ch
	jz isiopl
	pop esi
	pop ax
	pop ds
	clc
	ret
isiopl:
	pop esi
	pop ax
	pop ds
	stc
	ret
checkioplinstr endp

endif

if SAFESS
checkss:
	push eax
	mov ax, ss
	lar eax, eax
	bt eax, 22
	jc @F
	movzx esp, sp
@@:
	pop eax
	ret
endif

@checkss macro
if SAFESS
	call checkss
endif
endm

;--- store value of cr2/cr3 in exc msg
rendercr2:
	cld
	push es
	push di
	push eax
	mov es, cs:[wDgroup]
	mov di, offset exc0Ecr2
	mov eax, cr2
	call hexdword
	pop eax
	pop di
	pop es
	ret

;--- entries vectors 0,1,2,3,6,7,c,d,e

intr00:				; divide error
	push EXC00MSG or (0 shl 8)
	call intrtnp1
	jmp cs:[oldi00]

intr01:				; single-step interrupt/debug exception
	push EXC01MSG or (1 shl 8)
	call intrtnp1
	jmp cs:[oldi01]

if CATCHINT02
intr02:
	push EXC02MSG or (2 shl 8)
	call intrtnp1
	jmp cs:[oldi02]
endif

intr03:				; breakpoint interrupt
	push EXC03MSG or (3 shl 8)
	call intrtnp1
	jmp cs:[oldi03]

if CATCHINT06
intr06:
	push EXC06MSG or (6 shl 8)
	call intrtnp1
	jmp cs:[oldi06]
endif

if CATCHINT07
intr07:
	push EXC07MSG or (7 shl 8)
	call intrtnp1
	jmp cs:[oldi07]
endif

if CATCHINT0C
intr0C:
	push EXC0CMSG or (12 shl 8) or 8000h
	call intrtnp2
	jmp cs:[oldi0C]
endif

if CATCHINT0D
intr0D:
	push EXC0DMSG or (13 shl 8) or 8000h
	call intrtnp2
	jmp cs:[oldi0D]
endif

intr0E:
	push EXC0EMSG or (14 shl 8) or 8000h
	call intrtnp2
	jmp cs:[oldi0E]


if CATCHSYSREQ

 if SYSRQINT eq 15h
	.err <'SYSRQINT equ 15h' not implemented for RING0>
 endif

exitwithpopds:
	pop ds
@@:
	jmp cs:[oldisrq]
intrsrq:
	cmp cs:[bInDbg],0
	jnz @B
;--- no way to call the real-mode IRQ handler from here. we check the sysreq
;--- bit and, if set, set TF=1 - will trigger a single-step fault once the
;--- interrupt routine is done.
	push ds
	mov ds, cs:[wFlat]
;--- if the client handles IRQ1 completely itself, the BIOS flag isn't reliable!
 ife LLSYSREQ
	test byte ptr ds:[418h], 4	; sysreq pressed?
	jz exitwithpopds
 else
;--- low-level, makes no assumptions about BIOS data
	push ax
	in al,60h
	cmp al,54h or 80h	;SYSREQ released?
	pop ax
	jnz exitwithpopds
 endif
	or byte ptr [esp+2].IRET32._efl+1, 1	; set TF=1
	mov ds, cs:[wDgroup]
	or [bFlagsPM], 2	; tell debugger that single-step is caused by SysReq
	jmp exitwithpopds
endif


;--- exceptions with error code (0Ch,0Dh,0Eh)

intrtnp2:
	@checkss
if 0
	test byte ptr [esp].EXCFR.wMsg+1, 08	; int 08-0F?
	jz intrtnp
endif
if MCLOPT
	cmp cs:[bMPicB], 20h   ;/m cmdline: IRQ check disabled?
	jae intrtnp
endif

;--- distinction EXC 12/13/14 vs IRQ 4/5/6;
;--- this isn't trivial.

	push ax
	push cx

;--- check 1: frame flags for IRQs must have bits 1 (& 9?) set (0002h/0202?)
;---          might be a programmed int 0Ch/0Dh/0Eh, so don't rely on IF=1!
;--- check 2: EXCFR._cs valid selector? if no, must be an IRQ
;--- check 3: EXCFR._cs code selector? if no, must be an IRQ
;--- check 4: EXCFR._eip valid selector? if no, must be an EXC
;--- check 5: EXCFR._eip code selector? if no, must be an EXC
;--- check 6: read PIC ISR to see if IRQ in service; if no, must be an EXC

;--- member EXCFR._cs is Flags for IRQs!

	mov cx, word ptr [esp+2*2].EXCFR._cs
if 0
	mov ax, cx
	and ax, 202h
	cmp ax, 202h;check 1: bits 1 & 9 == 1? if no, can't be an IRQ, so it's an exc
	jnz is_exc
else
	test cl,2   ;bit 1 set?
	jz  is_exc  ;if no, it's an exception
endif
	lar ax, cx	;check 2: valid selector?
	jnz is_irq	;no, so can't be an exc
	test ah, 8	;check 3: code selector?
	jz is_irq	;no, so can't be an exc
	mov cx, word ptr [esp+2*2].EXCFR._eip ;EXCFR._eip is CS if it's an IRQ
	lar ax, cx  ;check 4: valid selector?
	jnz is_exc	;no, so can't be an IRQ
	test ah, 8	;check 5: code selector?
	jz is_exc	;no, so can't be an IRQ
;--- check 6
	mov al, 0Bh		; get ISR mask from PIC
	mov cl, byte ptr [esp+2*2].EXCFR.wMsg+1  ;get hibyte(msg) ( is 12/13/14 )
	out 20h, al
	and cx, 7   ;12/13/14 -> 4/5/6
	in al, 20h
	bt ax, cx
	jnc is_exc
;--- assume it's an IRQ (not 100% safe, may still be an exception inside IRQ handler)
is_irq:
	pop cx
	pop ax
	ret 2    ;return, skip msg and route IRQ to previous handler
is_exc:
	pop cx
	pop ax
	jmp intrtnp

;--- exceptions without error code
intrtnp1:
	@checkss
	push dword ptr [esp]	; add a fake "error code" to the stack frame

;--- Common interrupt routine.

intrtnp proc

	test byte ptr [esp].EXCFR._efl+2, 2	; VM set?
	jz novm86
nostop:
	test byte ptr [esp].EXCFR.wMsg+1, 80h	; error code real or faked?
	jnz @F
	ret 2+4				; skip msg + faked error code
@@:
	ret 2
novm86:
	cmp cs:[bInDbg],0
	jz int_dbgee
	pop ax		; skip _ret
	pop ax		; get msg
	pop ecx		; skip error code
  if EXCCSIP
	pop ecx		; eip
	pop edx		; cs
  endif
	mov ss, cs:[wDgroup]
	mov sp, cs:[top_sp]
  if EXCCSIP
   if EXCCSEIP
	push ecx	; eip
   else
	push cx		; ip
   endif
	push dx		; cs
  endif
	mov ah, 0
	push ax		; msg
	cmp al, EXC0EMSG
	jnz ue_intx
	call rendercr2
	jmp ue_intx

int_dbgee:

;--- check vector traps (set/reset by VT/VC)
	push ax
	lar ax, word ptr [esp+2].EXCFR._cs
	test ah, 60h	; ring 0?
	mov al, byte ptr [esp+2].EXCFR.wMsg+1
	jz @F
	add al, 16
@@:
	and ax, 1Fh
	bt cs:[wTrappedExc], ax	; exception trapped?
	pop ax
	jnc nostop

if CHKIOPL
;--- check if GPF caused by running CLI/STI/IN/OUT in IOPL=0
	cmp byte ptr [esp].EXCFR.wMsg, EXC0DMSG
	jnz @F
	test byte ptr [esp].EXCFR._efl+1, 30h	;IOPL==0?
	jnz @F
	push ax
	lar ax, word ptr [esp+2].EXCFR._cs
	test ah, 60h	; ring 0?
	pop ax
	jz @F
	call checkioplinstr
	jc nostop	; if yes, don't stop in debugger
@@:
endif

	push ds
	mov ds, cs:[wDgroup]
	pop [regs.rDS]
	add esp, 2		; skip return addr
	pop [run_intw]

;--- the rest of the stack contents should be preserved ( for skip cmd )

	pop [regs.dwErrCode]
	pop dword ptr [regs.rIP]
	pop [regs.rCS]
	add esp, 2
	pop dword ptr [regs.rFL]
	mov word ptr [regs.dwErrCode+2],ax	; used to store AX temporarily
	lar ax, [regs.rCS]
	test ah, 60h						; ring 0 exception?
	mov ax,word ptr [regs.dwErrCode+2]
	jz @F
	pop dword ptr [regs.rSP]			; pop ring3 ss:esp
	pop [regs.rSS]
	add esp, 2
	mov [regs.r0Esp], esp
	mov [regs.r0SS], ss
	jmp intrtn_r0
@@:
	mov dword ptr [regs.rSP], esp		; save ring0 stack in regs
	mov [regs.r0Esp], esp				; also store here ( for getr0stk() ) 
	mov [regs.rSS], ss
	mov [regs.r0SS], ss
intrtn_r0:
	mov ss, [wDgroup]
	mov esp, offset regs.rSS
	.8086
	mov ds, [regs.rDS]

;--- fall thru to intrtn

intrtnp endp

