#include "bl_utils.h"

/* UEFI APPLICATION 2 HYPERVISOR 2 OS
* uefi application will allocate uefi memory of type "EfiRuntimeServicesCode" forr the hypervisor to load, after the hypervisor is mapped according to the PE format & its primary export
* is called, the system will be virtualized by the hypervisor overriding one of the vectors 0xE0-0xEF and initiating an IPI to this vector, after this is done, the uefi application
* will modify the allocation type & attributes so it is now a "EfiRuntimeServicesData", obviously some testing regarding the "Attribute value" will need to be done to change the value
* to match a "EfiRuntimeServicesData" allocation
*/ 
/* HYPERVISOR TRANSFER INFO FROM UEFI TO HYPERVISOR
* the uefi application will need to allocate the following
* - CR3 allocation (1 page per hierarchy, 512 entries per hierarchy)
* -
* - 
*/
EFI_STATUS EfiEntry(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE* SystemTable)
{
    EFI_STATUS Status;

    InitBootloader(SystemTable, ImageHandle);

    EFI_LOADED_IMAGE_PROTOCOL* LoadedImage = NULL;
    Status = SystemTable->BootServices->HandleProtocol(
        ImageHandle,
        &gEfiLoadedImageProtocolGuid,
        (VOID**)&LoadedImage
    );

    EFI_DRIVER_BINDING_PROTOCOL* DriverBinding = NULL;
    Status = SystemTable->BootServices->LocateProtocol(
        &gEfiDriverBindingProtocolGuid,
        NULL,
        (VOID**)&DriverBinding
    );

    dbgprint(L"EfiEntry(): EFI Handle: ", 1, ImageHandle);

    LaunchHypervisor();
    ExitBootServices(ImageHandle, SystemTable);

    dbgprint(L"EfiEntry(): Failed to exit boot services, system stalled", 0, 0);
    StallSystem();
    return EFI_SUCCESS;
}