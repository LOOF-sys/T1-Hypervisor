#include <hv.h>
#include <math.h>

typedef void (*printptrs_t)(uint16_t count, ...);
typedef uint64_t (*EFI_TEXT_STRING)(void* this, wchar_t* String);

// set it up so that the hypervisor gets the physical address after the hypervisor image aligned to 4KB boundary, sets it here then
// saves IDT idx 0xEF, writes an IDT descriptor that points to the new interrupt handler to virt the system
// issues IPI through APIC then the handler uses the "Hypervisor Operations Physical Address" base to allocate vmxon regions & vmcs regions, then
// once the interrupt is complete it will return to its original exec & the efi core will restore the IDT 0xEF and pass control to next available
// efi application
uint8_t* HvOpPhysAddr;
printptrs_t printptrs;
EFI_TEXT_STRING output_string;
void* efi_output;
#define dbgprint(i, c, ...) output_string(efi_output, i); printptrs(c, __VA_ARGS__); output_string(efi_output, L"\r\n")
#define dbgprint_split(s1, s2) output_string(efi_output, s1); output_string(efi_output, s2); output_string(efi_output, L"\r\n")
#define sldbgprint(i, c, ...) output_string(efi_output, i); printptrs(c, __VA_ARGS__);
#define sldbgprint_split(s1, s2) output_string(efi_output, s1); output_string(efi_output, s2);

// this will virtualize the current core
void VirtCore()
{
	uint64_t vmcs = (uint64_t)HvOpPhysAddr + HYPERVISOR_PHYSICAL_OFFSET_VMCS_REGIONS + (get_apic_id() * 0x1000);
	__vmptrld(&vmcs);
	dbgprint(L"VirtCore(): Entered routine\r\n", 0, 0);
}

// physical memory identity mapped for now
void idt_entry_0xef();
HYPERVISOR_STATUS HvEntry(uint8_t* ImagePhysicalAddress, uint64_t ImageSize, void* this, EFI_TEXT_STRING _output_string, printptrs_t _printptrs)
{
	HvOpPhysAddr = ImagePhysicalAddress + ImageSize;
	output_string = _output_string;
	printptrs = _printptrs;
	efi_output = this;
	dbgprint(L"HvEntry(): Entered routine", 0, 0);

	INTERRUPT_DESCRIPTOR_TABLE idt;
	__sidt(&idt);
	dbgprint(L"HvEntry(): IDT: ", 1, idt);

	IDT_INTERRUPT_ENTRY128 entry_0xef;
	memcpy(&entry_0xef, (void*)(idt.BaseAddress + 16 * 0xEF), 16);

	uint64_t original_0xef_routine = ((uint64_t)entry_0xef.Offset1 | (((uint64_t)entry_0xef.Offset2) << 16)) | (((uint64_t)entry_0xef.Offset3) << 32);
	uint64_t target_0xef_routine = (uint64_t)idt_entry_0xef;
	entry_0xef.Offset1 = (target_0xef_routine & 0xffffull);
	entry_0xef.Offset2 = (target_0xef_routine >> 16) & 0xffffull;
	entry_0xef.Offset3 = (target_0xef_routine >> 32) & 0xffffffffull;
	memcpy((void*)(idt.BaseAddress + 16 * 0xEF), &entry_0xef, 16);

	uint64_t apic_value = __readmsr(MSR_IA32_APIC_BASE);
	if ((apic_value >> 10) & 1)
	{
		dbgprint(L"HvEntry(): X2 APIC", 0, 0);
		INTERRUPT_COMMAND_REGISTER ICR;
		memset(&ICR, 0, sizeof(ICR));
		ICR.Vector = 0xEF;
		ICR.DeliveryMode = 0;
		ICR.DestinationMode = 0; // physical
		ICR.Level = 1;
		ICR.TriggerMode = 0;
		ICR.DestinationShorthand = 3;
		__writemsr(MSR_IA32_X2APIC_ICR, *(uint64_t*)&ICR);
	}
	else
	{
		CPUID_REGISTERS cpuid_regs;
		_cpuid(0x80000008, 0, &cpuid_regs);
		uint64_t apic_phys_addr = apic_value & ((pow_u64(2, cpuid_regs.rax & 0xff) - 1) & ~0xFFFull); // hopefully identity mapped

		dbgprint(L"HvEntry(): Standard APIC, base: ", 1, apic_phys_addr);

		INTERRUPT_COMMAND_REGISTER_LOWER ICR;
		memset(&ICR, 0, sizeof(ICR));
		ICR.Vector = 0xEF;
		ICR.DeliveryMode = 0;
		ICR.DestinationMode = 0; // physical
		ICR.Level = 1;
		ICR.TriggerMode = 0;
		ICR.DestinationShorthand = 3;

		*(uint32_t*)(apic_phys_addr + APIC_OFFSET2_ICR_LOWER_32) = *(uint32_t*)&ICR;
		*(uint32_t*)(apic_phys_addr + APIC_OFFSET2_ICR_UPPER_32) = 0;
	}

	entry_0xef.Offset1 = (original_0xef_routine & 0xffffull);
	entry_0xef.Offset2 = (original_0xef_routine >> 16) & 0xffffull;
	entry_0xef.Offset3 = (original_0xef_routine >> 32) & 0xffffffffull;
	memcpy((void*)(idt.BaseAddress + 16 * 0xEF), &entry_0xef, 16);

	dbgprint(L"HvEntry(): completed virtualization", 0, 0);

	return HYPERVISOR_STATUS_OK;
}