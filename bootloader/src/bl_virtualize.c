#include <bl_utils.h>
#define HYPERVISOR_PHYSICAL_MEMORY_SIZE (0x4C9000ull)

typedef (*HvEntry_t)(void* ImagePhysicalAddress, uint64_t ImageSize, void* this, EFI_TEXT_STRING dbgprint, void* printptrs);

int map_executable_and_enter(uint8_t* BaseAddress, uint8_t* file_data)
{
    dbgprint(L"map_executable(): entered routine with hv base & image file: ", 2, BaseAddress, (void*)file_data);

    OPTIONAL_HEADER* OptionalHeader = file_data + ((DOS_HEADER*)file_data)->e_lfanew;
    memcpy(BaseAddress, file_data, 0x400);
    PE_SECTION* Section = ((uint64_t)&OptionalHeader->Magic + OptionalHeader->OffsetFromMagic2EOOptHeader);
    for (uint8_t i = 0; i < OptionalHeader->NumberOfSections; i++, Section++) memcpy(BaseAddress + Section->VirtualAddress, file_data + Section->PointerToRawData, Section->SizeOfRawData);
    HvEntry_t HvEntry = (HvEntry_t)(BaseAddress + OptionalHeader->AddressOfEntryPoint);
    HvEntry(BaseAddress, OptionalHeader->SizeOfImage, EfiSystemTable->ConOut, EfiSystemTable->ConOut->OutputString, printptrs);
    dbgprint(L"map_executable(): finished hypervisor code", 0, 0);
    StallSystem();
    // done, returns to main
}

void allocate_continguous_memory(void* virtual_address, uint64_t physical_address, uint64_t page_count, uint64_t* cr3_structures);
void change_page_protection(void* virtual_addr, uint64_t page_count, uint64_t protection, uint8_t execute_disable_bit);
void manual_map_phys_mem_2cr3(void* va_target, void* va_return, void* pmva_code_base, void* pmpa_need_mapped, void* pmpa_code_base, void* pmpa_rsp, uint64_t pmpc_need_mapped);
void map_phys_mem_2cr3(void* va_target, void* pmpa_need_mapped, uint64_t pmpc_need_mapped);
EFI_STATUS LaunchHypervisor()
{
    EFI_STATUS Status;
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL* FileSystem;
    EFI_FILE_INFO* HypervisorInfo;
    EFI_FILE_PROTOCOL* Root;
    EFI_FILE_PROTOCOL* Hypervisor;
	EFI_LOADED_IMAGE_PROTOCOL* LoadedImgPtcl;

	Status = EfiSystemTable->BootServices->OpenProtocol(
		BootloaderImageHandle,
		&gEfiLoadedImageProtocolGuid,
		&LoadedImgPtcl,
		BootloaderImageHandle,
		NULL,
		EFI_OPEN_PROTOCOL_GET_PROTOCOL
	);
    if (EFI_ERROR(Status))
    {
        dbgprint(L"LaunchHypervisor(): Failed to open Loaded Image Protocol: ", 1, Status);
        hypervisor_error();
        return Status;
    }

    Status = EfiSystemTable->BootServices->OpenProtocol(
        LoadedImgPtcl->DeviceHandle,        // <-- the drive you came from
        &gEfiSimpleFileSystemProtocolGuid,
        (VOID**)&FileSystem,
        BootloaderImageHandle,
        NULL,
        EFI_OPEN_PROTOCOL_GET_PROTOCOL
    );
    if (EFI_ERROR(Status))
    {
        dbgprint(L"LaunchHypervisor(): Failed to open SFS Protocol: ", 1, Status);
        hypervisor_error();
        return Status;
    }

    // 3. Open the root volume
    Status = FileSystem->OpenVolume(FileSystem, &Root);
    if (EFI_ERROR(Status))
    {
        dbgprint(L"LaunchHypervisor(): Failed to open Loaded Image Protocol: ", 1, Status);
        hypervisor_error();
        return Status;
    }

    Status = Root->Open(
        Root,
        &Hypervisor,
        L"\\EFI\\BOOT\\hypervisor",
        EFI_FILE_MODE_READ,
        0
    );

    if (EFI_ERROR(Status))
    {
        dbgprint(L"LaunchHypervisor(): Failed to open hypervisor image: ", 1, Status);
        hypervisor_error();
        return Status;
    }

    UINTN HypervisorInfoSize = sizeof(EFI_FILE_INFO) + 0x100;
    alloc(HypervisorInfoSize, &HypervisorInfo);
    Status = Hypervisor->GetInfo(
        Hypervisor,
        &gEfiFileInfoGuid,
        &HypervisorInfoSize,
        HypervisorInfo
    );
    if (EFI_ERROR(Status))
    {
        dbgprint(L"LaunchHypervisor(): Failed to get hypervisor image file info: ", 1, Status);
        hypervisor_error();
        return Status;
    }

    uint8_t* HypervisorImage;
    alloc(HypervisorInfo->FileSize, &HypervisorImage);
    memset(HypervisorImage, 0x33, HypervisorInfo->FileSize); // error check

    Status = Hypervisor->Read(
        Hypervisor,
        &HypervisorInfo->FileSize,
        HypervisorImage
    );
    if (EFI_ERROR(Status))
    {
        dbgprint(L"LaunchHypervisor(): Failed to read hypervisor file on disk: ", 1, Status);
        hypervisor_error();
        return Status;
    }

    dbgprint(L"LaunchHypervisor(): hypervisor file size: ", 1, HypervisorInfo->FileSize);

    DOS_HEADER* DosHeader = HypervisorImage;
    OPTIONAL_HEADER* OptionalHeader = (HypervisorImage + DosHeader->e_lfanew);
    uint64_t size_of_hv_op = (((OptionalHeader->SizeOfImage + 0x1000) + HYPERVISOR_PHYSICAL_MEMORY_SIZE) & (~0xFFFull));
    EFI_PHYSICAL_ADDRESS hv_physical_base;
    Status = EfiSystemTable->BootServices->AllocatePages(AllocateAnyPages, EfiRuntimeServicesData, size_of_hv_op / 0x1000, &hv_physical_base);
    if (EFI_ERROR(Status))
    {
        dbgprint(L"LaunchHypervisor(): failed to allocate required physical pages for the hypervisor, pages & code: ", 3, size_of_hv_op, size_of_hv_op / 0x1000, Status);
        hypervisor_error();
        return Status;
    }
    dbgprint(L"LaunchHypervisor(): Allocated physical memory: ", 2, hv_physical_base, size_of_hv_op);

    uint64_t cr3_structs[4];
    cr3_structs[0] = hv_physical_base;
    cr3_structs[1] = hv_physical_base + 0x1000;
    cr3_structs[2] = hv_physical_base + 0x2000;
    cr3_structs[3] = hv_physical_base + 0x3000;

    allocate_continguous_memory((void*)0x123DEADBEEF, hv_physical_base, 1, cr3_structs);
    dbgprint(L"LaunchHypervisor(): trying call", 0, 0);
    *(uint64_t*)0x123DEADBEEF = 0x5555;
    if (*(uint64_t*)hv_physical_base == 0x5555) dbgprint(L"LaunchHypervisor(): allocate continguous mem works", 0, 0);

    *(uint64_t*)hv_physical_base = 0x1234;
    if (*(uint64_t*)hv_physical_base == 0x1234) dbgprint(L"LaunchHypervisor(): Hypervisor is identity mapped", 0, 0);
    memset(hv_physical_base, 0, size_of_hv_op);
    change_page_protection(hv_physical_base, size_of_hv_op / 0x1000, 3, 0);
    map_executable_and_enter(hv_physical_base, HypervisorImage);
}