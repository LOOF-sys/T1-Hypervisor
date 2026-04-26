; CR3 MAPPER
.data
asm_notify proto C

import MACRO
	call send_info_2console
ENDM

pushaq MACRO
    push rax
    push rcx
    push rdx
    push rbx
    push rbp
    push rsi
    push rdi
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15
ENDM

popaq MACRO
    pop r15
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop rdi
    pop rsi
    pop rbp
    pop rbx
    pop rdx
    pop rcx
    pop rax
ENDM

.code

; rcx: virtual address
; rdx: physical address with entry bits (rwx, us, pwt/pcd)
; r8: pages
; r9: phys addr struct mapping
allocate_continguous_memory proc
	push r15
	push r14
	push rdi
	push rsi
	recursive:
	mov r15, 0FFFFFFFFFFF000h
	mov r14, rcx
	mov rcx, 48
	mov rdi, 3
	mov rax, cr4
	shr rax, 12
	and rax, 1
	jz pml4
	add rcx, 9
	inc rdi
	pml4:

	mov rax, cr3
	create_mapping:
		and rdi, rdi
		jz map_512_max

		mov r13, r14
		sub rcx, 9
		shr r13, cl
		and r13, 01FFh
		lea r12, [rax+8*r13]
		mov r11, [r12]
		and r11, 80
		jnz large_page

		and r11, 1 ; present
		jz create_new
		large_page:
			
		create_new:
			mov r11, [rsp+8*rsi]
			or r11, 11
			mov [r12], r11
			mov rax, r11
			jmp cm_continue
		map_512_max:
			

		cm_continue:
		dec rdi
		jmp create_mapping
	cm_end:

	pop rsi
	pop rdi
	pop r14
	pop r15
	ret
allocate_continguous_memory endp

; rcx: virtual address
; rdx: page count
; r8: protection
change_page_protection proc
	pushaq
	recursive_call:
	mov r15, 0FFFFFFFFFFF000h
	mov r14, 48 ; pml4
	mov rbx, 4
	mov rax, cr4
	shr rax, 12
	and rax, 1
	jz pml4
	inc rbx
	add r14, 9
	pml4:

	; rax = entry
	mov rax, cr3
	get_hiearchy_owner:
		dec rbx
		sub r14, 9
		cmp r14, 12
		jb get_finished

		mov r13, rcx
		mov r9, rcx
		mov rcx, r14
		shr r13, cl
		mov rcx, r9
		and r13, 01FFh
		lea rax, [rax+r13*8]
		mov rax, [rax]
		mov r13, rax
		and rax, r15
		shr r13, 7
		and r13, 1
		jnz get_finished
		jmp get_hiearchy_owner
	get_finished:

	cmp rbx, 1
	je add_1
	push rax
	mov rax, rdx
	xor rdx, rdx
	mov r10, 512
	div r10
	mov rdx, rax
	pop rax
	and rdx, rdx
	jnz no_zero
	inc rdx
	no_zero:
	add_1:
	
	xor r11, r11
	mov r10, rdx
	cmp r10, 512
	jbe normal
	inc r11
	mov r10, 512
	sub rdx, 512
	normal:

	change_prot:
		dec r10
		lea r14, [rax+r10*8]
		mov r13, [r14]
		mov r12, 3
		not r12
		or r12, r8
		and r13, r12
		mov [r14], r13
		push rax
		push rdx
		mov rax, 01000h
		xor rdx, rdx
		mul r10
		mov r9, rcx
		add r9, rax
		invlpg [r9]
		pop rdx
		pop rax
		and r10, r10
		jz finished
		jmp change_prot
	finished:

	and r11, r11
	jz end_bl
	add rcx, 0200000h
	jmp recursive_call
	end_bl:
	popaq
	ret
change_page_protection endp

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
			mov rcx, r8
			mov r12, 01FFFFFh
			and rcx, r12
			jnz exit ; unsupported, this is not a 2MB aligned page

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
	pushaq
	sub rsp, 128
	mov [rsp+32], rax
	mov [rsp+40], rbx
	mov [rsp+48], rdi
	mov [rsp+56], rsi
	mov [rsp+64], r9
	mov [rsp+72], r10
	mov [rsp+80], r11
	mov [rsp+88], r12
	mov [rsp+96], r13
	mov [rsp+104], r14
	mov [rsp+112], r15
	call asm_notify
	add rsp, 128
	popaq
	ret
send_info_2console endp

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