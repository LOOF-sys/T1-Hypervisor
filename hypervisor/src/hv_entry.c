#include <hv.h>

/*
* This routine will handle virtualizing the whole system
*/

typedef void (*printptrs_t)(uint16_t count, ...);
typedef uint64_t (*EFI_TEXT_STRING)(void* this, wchar_t* String);

// this will virtualize the current core
void VirtCore()
{

}

HYPERVISOR_STATUS HvEntry(uint64_t ImageSizeAligned4Kb, void* this, EFI_TEXT_STRING dbgprint, printptrs_t printptrs)
{
	dbgprint(this, L"HvEntry(): Entered routine");

	return HYPERVISOR_STATUS_OK;
}