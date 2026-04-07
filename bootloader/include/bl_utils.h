#include <efi.h>

#include <efi/protocol/efi-lip.h>
#include <efi/protocol/efi-dbp.h>
#include <efi/protocol/efi-sfsp.h>
#include <efi/protocol/efi-bio.h>
#include <efi/protocol/efi-dp2tp.h>

extern EFI_SYSTEM_TABLE* EfiSystemTable;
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
#define alloc(size, pointer) EfiSystemTable->BootServices->AllocatePool(AllocateAnyPages, size, pointer)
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