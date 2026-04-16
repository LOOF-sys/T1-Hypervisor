; CR3 MAPPER
.data
asm_notify proto C

import MACRO
	
ENDM
.code

; rcx: target virtual address
; rdx: return virtual address
; r8: code base virtual address
; r9: physical address of need mapped mem
; [rsp+32]: physical address of code base
; [rsp+40] physical address of rsp
; [rsp+48] physical pages to map to virtual
manual_map_phys_mem_2cr3 proc
	; store for memcpy
	push rcx
	push rdx
	push r8

	; set code base to phys_addr_mode_cr3mapper_shellcode contents & other routines it uses past it
	mov rcx, r8
	lea rdx, [hybrid_mode_cr3mapper_shellcode]
	mov r8, 01000h
	call memcpy_cr3m

	; enters physical address mode and jumps to code base
	pop rcx
	pop rdx
	pop r8
	cli
	mov rax, [rsp+32]
	mov r8, rdx
	mov rdx, r9
	mov r9, [rsp+40]
	mov r10, [rsp+48]
	mov r11, cr0
	mov r12, 080000000h
	not r12
	and r11, r12
	mov cr0, r11
	jmp rax ; physical address mode
manual_map_phys_mem_2cr3 endp

; rcx: target virtual address
; rdx: physical address of need mapped mem
; r8: physical pages to map to virtual
map_phys_mem_2cr3 proc
	xor rax, rax
	mov r10, r8
	xor r8, r8
	xor r9, r9
	jmp hybrid_mode_cr3mapper_shellcode
map_phys_mem_2cr3 endp

; maps a specified physical address with no virtual address to cr3 by specifying a specific virtual address to map to
; this operates in either physical addr mode or protected mode & works only if cr3 is identity mapped to virtual
hybrid_mode_cr3mapper_shellcode proc ; rax, rcx, rdx, r8, r9, r10
	mov r15, cr0
	mov r14, 080000000h
	and r15, r14
	shr r15, 31

	; check for protected mode
	test r15, r15
	jnz pm_set_stack_skip

	lea rsp, [r9+0500h] ; center of rsp page

	pm_set_stack_skip:

	; store for ref
	push rax
	push rcx
	push rdx
	push r8
	push r10

	; iterate cr3 and map
pml4:
	mov rax, cr3
	mov r8, rdx ; load hypervisor base address
	mov rdx, rcx ; load target va
	mov rdi, rdx
	mov rcx, 39
	mov rbx, 2
	mov rbp, 0FFFFFFFFF000h ; 2^48 - 1
	mov rsi, 0FFFFFFFFFFFFFFFFh
	shl rsi, 21

	find_pd_pml4:
		shr rdx, cl
		and rdx, 01FFh
		lea rdx, [rax+rdx*8]
		mov rdx, [rdx]
		and rdx, rbp ; physical address
		mov rax, rdx
		sub rcx, 9
		dec rbx
		mov rdx, rdi
		jnz find_pd_pml4

	mov rdx, rdi
	shr rdx, 21
	and rdx, 01FFh ; PD->PT idx

	mov rcx, rdi
	shr rcx, 12
	and rcx, 01FFh

	inc r10
	fill_pts_pml4:
		lea rbx, [rax+rdx*8]
		mov rbx, [rbx]
		mov r11, rbx
		and r11, 080h
		jnz pt_large_page

		and rbx, rbp
		mov r12, rbx
		fill_current_pt:
			mov rdi, 0Bh
			mov r11, r8
			and r11, rbp
			or rdi, r11
			lea rbx, [rbx+rcx*8]
			mov [rbx], rdi ; load PT->entry
			dec r10
			jnz fcpt_sc
			jmp exit
			fcpt_sc:
				;_OUTPUT_DEBUG_
				add r8, 01000h
				mov rbx, r12
				inc rcx
				cmp rcx, 512
				jnz fill_current_pt
		inc rdx
		xor rcx, rcx
		jmp fill_pts_pml4

		pt_large_page: ; can repurpose rcx here because a 2MB page will not use a PT index
			mov rcx, 0FFE00000001FFFFFh
			and rbx, rcx
			mov rcx, r8
			and rcx, rsi
			or rbx, rcx ; set address to ours
			lea r11, [rax+rdx*8]
			mov [r11], rbx
			cmp r10, 512
			jbe exit ; 512 >= r10
			sub r10, 512
			add r8, 0200000h
			jmp fill_pts_pml4
	exit:
	pop rax
	pop rcx
	pop rdx
	pop r8
	pop r10

	; check for protected mode
	test r15, r15
	jnz protected_mode_call

	mov rsp, r9
	mov rax, cr0
	mov rbx, 080000000h
	or rax, rbx
	mov cr0, rax
	jmp r8 ; return va

	protected_mode_call:
	ret
hybrid_mode_cr3mapper_shellcode endp

send_info_2console proc
	
send_info_2console endp

send_rip_2console proc
	test r15, r15 ; should always indicate protected mode or real address mode
	jz _no_debug

	push rcx
	push rdx
	sub rsp, 32
	mov rcx, [rsp+48] ; ret address
	mov rdx, qword ptr [rcx]
	call asm_notify
	add rsp, 32
	pop rdx
	pop rcx

	_no_debug:
	ret
send_rip_2console endp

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

end