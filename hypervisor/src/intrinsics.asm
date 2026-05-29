.code

get_apic_id proc
	mov rax, 1
	cpuid
	and rbx, 0FF000000h ; zero out all bits except for the APIC ID
	shr rbx, 24
	mov rax, rbx
	ret
get_apic_id endp

__writemsr proc
	mov rax, rdx
	shr rdx, 32
	wrmsr
	ret
__writemsr endp

__readmsr proc
	rdmsr
	shl rdx, 32
	or rax, rdx
	ret
__readmsr endp

__vmwrite proc
	vmwrite rcx, rdx
	ret
__vmwrite endp

__vmread proc
	vmread rax, rcx
	ret
__vmread endp

__vmclear proc
	vmclear qword ptr [rcx]
	ret
__vmclear endp

__vmptrld proc
	vmptrld qword ptr [rcx]
	ret
__vmptrld endp

__vmptrst proc
	vmptrst qword ptr [rcx]
	ret
__vmptrst endp

__lidt proc
	lidt fword ptr [rcx]
	ret
__lidt endp

__sidt proc
	sidt fword ptr [rcx]
	ret
__sidt endp

_cpuid proc
	mov rax, rcx
	mov rcx, rdx
	cpuid
	mov [r8], rax
	mov [r8+8], rbx
	mov [r8+16], rcx
	mov [r8+24], rdx
	ret
_cpuid endp


__readrsp proc
	mov rax, rsp
	ret
__readrsp endp

__readcs proc
	mov rax, cs
	ret
__readcs endp

__readds proc
	mov rax, ds
	ret
__readds endp

__reades proc
	mov rax, es
	ret
__reades endp

__readfs proc
	mov rax, fs
	ret
__readfs endp

__readgs proc
	mov rax, gs
	ret
__readgs endp

__readss proc
	mov rax, ss
	ret
__readss endp

__readtr proc
	str rax
	ret
__readtr endp

end