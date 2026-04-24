.data
; Hypervisor Operations Physical Address
extern HvOpPhysAddr : QWORD
; extern VirtCore : QWORD
VirtCore proto C
get_apic_id proto C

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

enable_vmx proc
	; pasted from T2 Hypervisor, not entirely sure why we even check this
	; We will literally never be in phys addr mode
	mov r8, rcx ; store argument
	mov rax, cr0
	and rax, 1 ; PE bit (bit 0)
	cmp rax, 0
	mov rbx, 1
	jz error ; if physical address mode is enabled then vmx cant proceed

	mov rax, cr4
	or rax, 2000h ; enable VMX (bit 13)
	mov cr4, rax
	xor rax, rax
	mov rcx, 0C0000080h
	rdmsr

	; clear rcx & fill with msr contents
	xor rcx, rcx
	shl rdx, 32
	or rcx, rax
	or rcx, rdx
	mov rax, 400h
	not rax
	and rcx, rax ; disable IA32_EFER.LMA (32 bit mode) (once again idk why)
	mov rax, rcx
	mov rdx, rcx
	shr rdx, 32
	mov rcx, 0C0000080h
	wrmsr

	; try to turn vmx on
	vmxon qword ptr [r8] ; [] indicates that its a memory operand, it does not indicate we are indexing
	mov rbx, 2
	jb error ; CF flag set if vmxon fails
	xor rax, rax
	ret

	error:
	mov rax, rbx ; rbx is the error code register
	ret
enable_vmx endp

; virtualization interrupt entry
idt_entry_0xef proc
	pushaq
	cli
	call get_apic_id
	xor rdx, rdx
	mov rcx, 0x1000
	mul rcx
	mov rcx, rax
	mov rdx, [HvOpPhysAddr]
	add rcx, rdx
	call enable_vmx
	sub rsp, 32
	call VirtCore
	add rsp, 32
exit:
	sti
	popaq
	iret
idt_entry_0xef endp

end