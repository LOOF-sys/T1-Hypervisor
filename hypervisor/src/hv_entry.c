#include <hv.h>

typedef void (*printptrs_t)(uint16_t count, ...);
typedef uint64_t (*EFI_TEXT_STRING)(void* this, wchar_t* String);

// set it up so that the hypervisor gets the physical address after the hypervisor image aligned to 4KB boundary, sets it here then
// saves IDT idx 0xEF, writes an IDT descriptor that points to the new interrupt handler to virt the system
// issues IPI through APIC then the handler uses the "Hypervisor Operations Physical Address" base to allocate vmxon regions & vmcs regions, then
// once the interrupt is complete it will return to its original exec & the efi core will restore the IDT 0xEF and pass control to next available
// efi application
uint8_t* HvOpPhysAddr;

// this will virtualize the current core
void VirtCore()
{
	void* vmcs = HvOpPhysAddr + (get_apic_id() * 0x1000);
	__vmptrld(&vmcs);
}

// physical memory identity mapped for now
HYPERVISOR_STATUS HvEntry(uint8_t* ImagePhysicalAddress, uint64_t ImageSize, void* this, EFI_TEXT_STRING dbgprint, printptrs_t printptrs)
{
	dbgprint(this, L"HvEntry(): Entered routine\r\n");
	HvOpPhysAddr = ImagePhysicalAddress + ImageSize;

	

	return HYPERVISOR_STATUS_OK;
}