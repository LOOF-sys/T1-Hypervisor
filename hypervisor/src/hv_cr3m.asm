.data


.code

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

; rcx: virtual address
; rdx: physical address with entry bits (rwx, us, pwt/pcd)
; r8: pages
; r9: phys addr struct mapping
allocate_continguous_memory proc
	pushaq
	cli
	mov rax, cr0
	push rax
	and rax, 0FFFEFFFFh
	mov cr0, rax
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

	xor r10, r10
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
		and r11, 80h
		cmp r11, 80h
		je large_page

		mov rbx, r8
		mov r11, [r12]
		and r11, 1 ; present
		jz create_new
		mov rax, [r12]
		and rax, r15
		jmp cm_continue
		large_page:
			cmp rdi, 1
			je pt_page
			jmp pd_page
			pt_page:
				mov r11, 0FFFFFFFFFFE01FFFh
				and rdx, r11
				mov [r12], rdx
                mov r11, 0FFFFFFFFFFE00000h
                and r14, r11
                invlpg [r14]
				xor r8, r8 ; risk if this is mapped say on the border of a large page, it will only map to the border, not the full 512, compensate by checking mapping
				jmp done
			pd_page:
				mov r11, 0FFFFFFFFC0000FFFh
				and rdx, r11
				mov [r12], rdx
                mov r11, 0FFFFFFFFC0000000h
                and r14, r11
                invlpg [r14]
				xor r8, r8
				jmp done
		create_new:
			lea rsi, [rdi-1]
			mov r11, [r9+8*rsi]
			or r11, 11
			mov [r12], r11
			mov rax, r11
			and rax, r15
			jmp cm_continue
		map_512_max:
			inc r10
			dec r8
			dec rbx
			mov rsi, r14
			mov r13, 01FF000h
			and rsi, r13
			shr rsi, 12
			add rsi, r8
			cmp rsi, 511
			jbe bypass_limit_check
				sub rsi, r8
				mov r13, 511
				sub r13, rsi
				mov r8, r13
				add rsi, r8
			bypass_limit_check:
			lea r13, [rax+8*rsi]
			mov rcx, rdx
			mov r11, rax
			mov r12, 01000h
			xor rdx, rdx
			mov rax, r8
			mul r12
			mov rdx, rcx
			mov r12, rax
			mov rax, r11
			mov r11, rdx
			add r11, r12 ; computed phys addr with bits already (args)
			or r11, 11
			mov [r13], r11
            mov r11, r14
            add r11, r12
            invlpg [r11]
			and r8, r8
			jz cm_end

			cmp r10, 512
			je cm_end

			jmp map_512_max
		cm_continue:
		dec rdi
		jmp create_mapping
	cm_end:

	and rbx, rbx
	jz done
	mov r8, rbx
	add r9, 24 ; more structs needed
	mov rcx, r14
	mov r15, 01000h
	mov r14, rdx
	xor rdx, rdx
	mov rax, r10
	mul r15
	mov rdx, r14
	add rcx, rax
	add rdx, rax
	jmp recursive

	done:
	pop rax
	mov cr0, rax
	sti
	popaq
	ret
allocate_continguous_memory endp


; rcx: virtual address
; rdx: page count
; r8: protection
; r9: execute disable
change_page_protection proc
	pushaq
	recursive_call:
	mov rax, cr0
	push rax
	and rax, 0FFFEFFFFh
	mov cr0, rax
	mov r15, 0FFFFFFFFFFF000h
	mov r14, 48 ; pml4
	mov rbx, 4
	mov rdi, r9
	shl rdi, 63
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
		lea r12, [rax+r13*8]
		mov r13, [r12]
		shr r13, 7
		and r13, 1
		jnz large_page
		mov rax, [r12]
		and rax, r15
		jmp get_hiearchy_owner
		large_page:
			mov rax, rdx
			xor rdx, rdx
			mov r10, 512
			cmp rbx, 1
			je one_mb
			mov r10, 262144
			one_mb:
			div r10
			mov rdx, rax
			write_pages:
				lea r9, [r12+8*rdx]
				mov r13, [r9]
				mov r11, 08000000000000003h
				not r11
				and r13, r11
				or r13, r8
				or r13, rdi
				mov [r9], r13
				push rdx
				mov r15, 0FFFFFFFFFFE00000h
				mov rax, 0200000h
				cmp r10, 512
				je one_mb_mask
				mov r15, 0FFFFFFFFC0000000h
				mov rax, 040000000h
				one_mb_mask:
				mov rsi, rcx
				and rsi, r15
				mov r14, rdx
				xor rdx, rdx
				mul r14
				add rsi, rax
				invlpg [rsi]
				pop rdx
				dec rdx
				js end_bl
				jmp write_pages
	get_finished:
	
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
		mov r12, 08000000000000003h
		not r12
		and r13, r12
		or r13, r8
		or r13, rdi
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
	pop rax
	mov cr0, rax
	popaq
	ret
change_page_protection endp


end