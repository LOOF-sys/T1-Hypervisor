#include <bl_utils.h>

#define HYPERVISOR_PHYSICAL_MEMORY_SIZE (0x1D1000ull)

int map_executable(void* BaseAddress, uint8_t* file_data)
{
    dbgprint(L"map_executable(): entered routine with hv base & image file: ", 2, BaseAddress, file_data);
    hypervisor_error();
}

void return_to_efi()
{

}

void map_phys_mem_2cr3(void* va_target, void* va_return, void* pmva_code_base, void* pmpa_need_mapped, void* pmpa_code_base, void* pmpa_idt, void* pmpa_rsp);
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
    alloc(HypervisorInfo->Size, &HypervisorImage);

    Status = Hypervisor->Read(
        Hypervisor,
        &HypervisorInfo->Size,
        HypervisorImage
    );
    if (EFI_ERROR(Status))
    {
        dbgprint(L"LaunchHypervisor(): Failed to read hypervisor file on disk: ", 1, Status);
        hypervisor_error();
        return Status;
    }

    DOS_HEADER* DosHeader = HypervisorImage;
    OPTIONAL_HEADER* OptionalHeader = (HypervisorImage + DosHeader->offset2pe);
    uint64_t size_of_hv_op = (((OptionalHeader->SizeOfCode + 0x1000) + HYPERVISOR_PHYSICAL_MEMORY_SIZE) & (~0xFFFull));
    EFI_PHYSICAL_ADDRESS hv_pa;
    Status = EfiSystemTable->BootServices->AllocatePages(AllocateAnyPages, EfiRuntimeServicesData, size_of_hv_op / 0x1000, &hv_pa);
    if (EFI_ERROR(Status))
    {
        dbgprint(L"LaunchHypervisor(): failed to allocate required physical pages for the hypervisor, pages & code: ", 3, size_of_hv_op, size_of_hv_op / 0x1000, Status);
        hypervisor_error();
        return Status;
    }

    /* VIRTUAL MEMORY "HIJACKING" THEORY
    * These allocation will provide 3 physical pages used for our physical address mode shellcode to use as 1. code, 2. IDT redirection to `iret` and 3. RSP, a crash risk is high during this phase
    * however this is required for efficient hypervisor operation, we will enter physical address mode with 6 parameters, rax:(Code physical address (current)), rcx:("target" current VA),
    * rdx:(Hypervisor Operations Physical Base Address), r8:(Virtual Address of our return routine), r9:(physical address of the temporary IDT), r10:(physical address of a page for RSP in phys addr mode)
    * & r11:(amount of pages hypervisor operations region composes)
    * The shellcode will setup operation in phys addr mode then will iterate through cr3 and override "target" VA PT entries to directly reference the physical allocation for our hypervisor
    * this will work because regardless if this virtual address points to the correct physical memory, the descriptors will tell uefi & the os that it uses the former pages it pointed to
    * therefore once boot services is exited this partition will be deleted using the descriptors, meaning the old phys addr's will be "freed", not the hypervisor allocation meaning not cr3 contents
    * the phys addr mode shellcode will then exit to real mode and jump to [r8] virtual addr to return to this efi application where the hypervisor will be loaded and control will resume
    */
    void* physical_memory_code_base;
    void* physical_memory_idt;
    void* physical_memory_rsp;
    void* target;
    alloc(size_of_hv_op, &target);
    alloc(0x1000, &physical_memory_code_base);
    alloc(0x1000, &physical_memory_rsp);
    alloc(0x1000, &physical_memory_idt);

    UINTN MemoryMapSize = 0;
    UINTN MapKey = 0;
    UINTN DescriptorSize = 0;
    UINTN DescriptorVersion = 0;
    EFI_MEMORY_DESCRIPTOR* MemoryDescriptors;
    // get the memory map size
    EfiSystemTable->BootServices->GetMemoryMap(
        &MemoryMapSize,
        MemoryDescriptors,
        &MapKey,
        &DescriptorSize,
        &DescriptorVersion
    );
    
    // create region for mem descriptors
    alloc(MemoryMapSize, &MemoryDescriptors);

    // get the memory map because the previous call we obtained the memory map size
    Status = EfiSystemTable->BootServices->GetMemoryMap(
        &MemoryMapSize,
        MemoryDescriptors,
        &MapKey,
        &DescriptorSize,
        &DescriptorVersion
    );
    if (EFI_ERROR(Status))
    {
        dbgprint(L"LaunchHypervisor(): failed to obtain mwm map with code: ", 1, Status);
        hypervisor_error();
        return Status;
    }

    void* pm_physical_address_code_base = 0;
    void* pm_physical_address_idt = 0;
    void* pm_physical_address_rsp = 0;

    for (uint32_t i = 0; i < (MemoryMapSize / DescriptorSize); i++)
    {
        if (MemoryDescriptors[i].VirtualStart == physical_memory_code_base) pm_physical_address_code_base = MemoryDescriptors[i].PhysicalStart;
        if (MemoryDescriptors[i].VirtualStart == physical_memory_idt) pm_physical_address_idt = MemoryDescriptors[i].PhysicalStart;
        if (MemoryDescriptors[i].VirtualStart == physical_memory_rsp) pm_physical_address_rsp = MemoryDescriptors[i].PhysicalStart;
        if (pm_physical_address_code_base && pm_physical_address_idt && pm_physical_address_rsp) break;
    }

    map_phys_mem_2cr3(target, return_to_efi, physical_memory_code_base, hv_pa, pm_physical_address_code_base, pm_physical_address_idt, pm_physical_address_rsp);
}