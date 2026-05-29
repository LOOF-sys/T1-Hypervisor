#include <efi.h>

#include <efi/protocol/efi-lip.h>
#include <efi/protocol/efi-dbp.h>
#include <efi/protocol/efi-sfsp.h>
#include <efi/protocol/efi-bio.h>
#include <efi/protocol/efi-dp2tp.h>

extern EFI_SYSTEM_TABLE* EfiSystemTable;
extern EFI_HANDLE* BootloaderImageHandle;
extern EFI_GUID gEfiLoadedImageProtocolGuid;
extern EFI_GUID gEfiDriverBindingProtocolGuid;
extern EFI_GUID gEfiSimpleFileSystemProtocolGuid;
extern EFI_GUID gEfiDevicePathProtocolGuid;
extern EFI_GUID gEfiSimpleTextOutputProtocolGuid;
extern EFI_GUID gEfiFileInfoGuid;
extern EFI_GUID gEfiFileSystemInfoGuid;
extern EFI_GUID gEfiBlockIoProtocolGuid;
extern EFI_GUID gEfiDevicePathToTextProtocolGuid;

// bl_exit routines
EFI_STATUS ExitBootServices(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE* SystemTable);

void memset(void* address, uint8_t value, uint64_t length);
void memcpy(void* dst, void* src, uint64_t length);
int strlen(const char* string);
int wstrlen(const wchar_t* string);
void printptrs(uint16_t count, ...);
void StallSystem();
#define dbgprint(i, c, ...) EfiSystemTable->ConOut->OutputString(EfiSystemTable->ConOut, i); printptrs(c, __VA_ARGS__); EfiSystemTable->ConOut->OutputString(EfiSystemTable->ConOut, L"\r\n")
#define dbgprint_split(s1, s2) EfiSystemTable->ConOut->OutputString(EfiSystemTable->ConOut, s1); EfiSystemTable->ConOut->OutputString(EfiSystemTable->ConOut, s2); EfiSystemTable->ConOut->OutputString(EfiSystemTable->ConOut, L"\r\n")
#define sldbgprint(i, c, ...) EfiSystemTable->ConOut->OutputString(EfiSystemTable->ConOut, i); printptrs(c, __VA_ARGS__);
#define sldbgprint_split(s1, s2) EfiSystemTable->ConOut->OutputString(EfiSystemTable->ConOut, s1); EfiSystemTable->ConOut->OutputString(EfiSystemTable->ConOut, s2);
#define hypervisor_error() StallSystem()
#define index_into(base, index, idx_size) (void*)((uint64_t)base + i * idx_size)
#define alloc(size, pointer) EfiSystemTable->BootServices->AllocatePool(EfiBootServicesData, size, pointer)
#define free(ptr) EfiSystemTable->BootServices->FreePool(ptr)

// sets up global ref to system table and image handle
void InitBootloader(EFI_SYSTEM_TABLE* SystemTable, EFI_HANDLE* ImageHandle);

// ─── Helper: return total byte length of a device path including END node ─────
UINTN GetDevicePathSize(EFI_DEVICE_PATH_PROTOCOL* DevPath);

// ─── Helper: write a 2-byte length field into a node header ──────────────────
VOID SetDevicePathNodeLength(EFI_DEVICE_PATH_PROTOCOL* Node, UINTN Length);

// ─── Main function ────────────────────────────────────────────────────────────
//
// Builds a device path of the form:
//   [DeviceHandle's existing path] + [FILEPATH node: FileName] + [END]
//
// Caller is responsible for freeing the returned buffer with gBS->FreePool()
//
EFI_DEVICE_PATH_PROTOCOL* FileDevicePath(EFI_HANDLE DeviceHandle, CHAR16* FileName);

/*
* maps hypervisor to uefi physical memory & virtualizes system
*/
EFI_STATUS LaunchHypervisor();

#pragma pack(push, 1)

typedef struct _CPUID_REGISTERS
{
	uint64_t rax;
	uint64_t rbx;
	uint64_t rcx;
	uint64_t rdx;
} CPUID_REGISTERS;

typedef struct _DOS_HEADER {
	uint16_t e_magic; // Magic number
	uint16_t e_cblp; // Bytes on last page of file
	uint16_t e_cp; // Pages in file
	uint16_t e_crlc; // Relocations
	uint16_t e_cparhdr; // Size of header in paragraphs
	uint16_t e_minalloc; // Minimum extra paragraphs needed
	uint16_t e_maxalloc; // Maximum extra paragraphs needed
	uint16_t e_ss; // Initial (relative) SS value
	uint16_t e_sp; // Initial SP value
	uint16_t e_csum; // Checksum
	uint16_t e_ip; // Initial IP value
	uint16_t e_cs; // Initial (relative) CS value
	uint16_t e_lfarlc; // File address of relocation table
	uint16_t e_ovno; // Overlay number
	uint16_t e_res[4]; // Reserved words
	uint16_t e_oemid; // OEM identifier (for e_oeminfo)
	uint16_t e_oeminfo; // OEM information; e_oemid specific
	uint16_t e_res2[10]; // Reserved words
	uint32_t e_lfanew; // File address of new exe header
} DOS_HEADER;

typedef struct _OPTIONAL_HEADER
{
	uint32_t Signature;
	uint16_t Machine;
	uint16_t NumberOfSections;
	uint32_t TimeDateStamp;
	uint32_t PointerToSymbolTable;
	uint32_t NumberOfSymbolTable;
	uint16_t OffsetFromMagic2EOOptHeader;
	uint16_t Characteristics;
	uint16_t Magic;
	uint8_t MajorLinkerVersion;
	uint8_t MinorLinkerVersion;
	uint32_t SizeOfCode;
	uint32_t SizeOfInitializedData;
	uint32_t SizeOfUninitializedData;
	uint32_t AddressOfEntryPoint; // RVA
	uint32_t BaseOfCode;
	uint32_t BaseOfData;
	uint32_t ImageBase;
	uint32_t SectionAlignment;
	uint32_t FileAlignment;
	uint16_t MajorOpSysVersion;
	uint16_t MinorOpSysVersion;
	uint16_t MajorImageVersion;
	uint16_t MinorImageVersion;
	uint16_t MajorSubsystemVersion;
	uint16_t MinorSubsystemVersion;
	uint32_t Windows32VersionValue; // filled with zeros
	uint32_t SizeOfImage;
	uint32_t SizeOfHeaders;
	uint32_t CheckSum; // images not checked
	uint16_t Subsystem;
	uint16_t DllCharacteristics;
	uint32_t SizeOfStackReserve;
	uint32_t SizeOfStackCommit;
	uint32_t SizeOfHeapReserve;
	uint32_t SizeOfHeapCommit;
	uint32_t LoaderFlags; // filled with zeros
	uint32_t NumberOfRvaAndSizes;
	uint32_t ExportTable; // RVA
	uint32_t SizeOfExportTable;
	uint32_t ImportTable; // RVA
	uint32_t SizeOfImportTable;
	uint32_t ResourceTable;  // RVA
	uint32_t SizeOfResourceTable;
	uint32_t ExceptionTable; // RVA
	uint32_t SizeOfExceptionTable;
	uint32_t CertificateTable; // RVA
	uint32_t SizeOfCertificateTable;
	uint32_t BaseRelocationTable; // RVA
	uint32_t SizeOfBaseRelocationTable;
	uint32_t Debug; // RVA
	uint32_t SizeOfDebug;
	uint32_t ArchitectureData; // RVA
	uint32_t SizeOfArchitectureData;
	uint32_t GlobalPtr; // RVA
	uint32_t Reserved1; // zeros
	uint32_t TLSTable; // RVA
	uint32_t SizeOfTLSTable;
	uint32_t LoadConfigTable; // RVA
	uint32_t SizeOfLoadConfigTable;
	uint32_t BoundImport; // RVA
	uint32_t SizeOfBoundImport;
	uint32_t ImportAddressTable; // RVA
	uint32_t SizeOfImportAddressTable;
	uint32_t DelayImportDescriptor; // RVA
	uint32_t SizeOfDelayImportDescriptor;
	uint32_t CLRRuntimeHeader; // RVA
	uint32_t SizeOfCLRRuntimeHeader;
	uint64_t Reserved2;
} OPTIONAL_HEADER;

typedef struct _PE_SECTION
{
	uint64_t Name;
	uint32_t VirtualSize;
	uint32_t VirtualAddress; // RVA
	uint32_t SizeOfRawData;
	uint32_t PointerToRawData;
	uint32_t PointerToRelocations;
	uint32_t PointerToLinenumbers;
	uint16_t NumberOfRelocations;
	uint16_t NumberOfLinenumbers;
	uint32_t Characteristics;
} PE_SECTION;

#pragma pack(pop, 1)