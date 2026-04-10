; CR3 MAPPER
.code

; rcx: target virtual address
; rdx: return virtual address
; r8: code base virtual address
; r9: physical address of need mapped mem
; [rsp+32]: physical address of code base
; [rsp+40]: physical address of idt
; [rsp+48] physical address of rsp
map_phys_mem_2cr3 proc
	; store for memcpy
	push rcx
	push rdx
	push r8

	; set code base to phys_addr_mode_cr3mapper_shellcode contents & other routines it uses past it
	mov rcx, r8
	lea rdx, [phys_addr_mode_cr3mapper_shellcode]
	mov r8, 01000h
	call memcpy_cr3m

	; finish coding lol
map_phys_mem_2cr3 endp

; maps a specified physical address with no virtual address to cr3 by specifying a specific virtual address to map to
phys_addr_mode_cr3mapper_shellcode proc ; rax, rcx, rdx, r8, r9, r10
	
phys_addr_mode_cr3mapper_shellcode endp

; memcpy(dst, src, len)
memcpy_cr3m proc
	cld
	mov rdi, rcx
	mov rsi, rdx
	mov rcx, r8
	rep movsb
	ret
memcpy_cr3m endp

idt_handler proc ; interrupts will be ignored, exceptions will crash so no errors in this
	iret
idt_handler endp