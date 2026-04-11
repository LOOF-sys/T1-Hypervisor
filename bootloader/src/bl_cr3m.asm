; CR3 MAPPER
.code

; rcx: target virtual address
; rdx: return virtual address
; r8: code base virtual address
; r9: physical address of need mapped mem
; [rsp+32]: physical address of code base
; [rsp+40] physical address of rsp
; [rsp+48] physical pages to map to virtual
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
map_phys_mem_2cr3 endp

; rework everythingh

; maps a specified physical address with no virtual address to cr3 by specifying a specific virtual address to map to
; this operates in a "dangerous" unstable physical address mode due to the crash risk involved with nmi or smi delivery
phys_addr_mode_cr3mapper_shellcode proc ; rax, rcx, rdx, r8, r9, r10
	lea rsp, [r9+0x500] ; center of rsp page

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
	mov rbx, 39
	mov rcx, 2
	mov rbp, 0FFFFFFFFF000h ; 2^48 - 1
	mov rsi, 0FFFFFFFFFFFFFFFFh
	shl rsi, 21

	find_pd_pml4:
		shr rdx, rbx
		and rdx, 01FFh
		lea rdx, [rax+rdx*8]
		mov rdx, [rdx]
		shr rdx, 12
		and rdx, rbp ; physical address
		mov rax, rdx
		sub rbx, 9
		dec rcx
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

		shr rbx, 12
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
	mov rsp, r9
	mov rax, cr0
	or rax, 080000000h
	mov cr0, rax
	jmp r8 ; return va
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