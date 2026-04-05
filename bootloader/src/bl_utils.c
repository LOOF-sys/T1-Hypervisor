#include <efi.h>

#include <efi/protocol/efi-lip.h>
#include <efi/protocol/efi-dbp.h>
#include <efi/protocol/efi-sfsp.h>

#define END_DEVICE_PATH_TYPE 0x7F
#define END_ENTIRE_DEVICE_PATH_SUBTYPE 0xFF

#define MEDIA_DEVICE_PATH 0x04
#define MEDIA_FILEPATH_DP 0x04

extern EFI_SYSTEM_TABLE* EfiSystemTable = 0;
extern EFI_GUID gEfiLoadedImageProtocolGuid = EFI_LOADED_IMAGE_PROTOCOL_GUID;
extern EFI_GUID gEfiDriverBindingProtocolGuid = EFI_DRIVER_BINDING_PROTOCOL_GUID;
extern EFI_GUID gEfiSimpleFileSystemProtocolGuid = EFI_SIMPLE_FILE_SYSTEM_PROTOCOL_GUID;
extern EFI_GUID gEfiDevicePathProtocolGuid = EFI_DEVICE_PATH_PROTOCOL_GUID;
extern EFI_GUID gEfiSimpleTextOutputProtocolGuid = EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL_GUID;

void InitEfiSystemTable(EFI_SYSTEM_TABLE* SystemTable)
{
    if (EfiSystemTable) return;
    EfiSystemTable = SystemTable;
}

void Pointer2String(uint64_t value, wchar_t* output)
{
    uint8_t current_shift = 0;
    uint8_t current_value = (value >> current_shift) & 0xf;
    for (uint8_t i = 15; current_shift < 64; i--, current_shift = current_shift + 4)
    {
        current_value = (value >> current_shift) & 0xf;
        switch (current_value)
        {
        case 0:
            output[i] = '0';
            break;
        case 1:
            output[i] = '1';
            break;
        case 2:
            output[i] = '2';
            break;
        case 3:
            output[i] = '3';
            break;
        case 4:
            output[i] = '4';
            break;
        case 5:
            output[i] = '5';
            break;
        case 6:
            output[i] = '6';
            break;
        case 7:
            output[i] = '7';
            break;
        case 8:
            output[i] = '8';
            break;
        case 9:
            output[i] = '9';
            break;
        case 10:
            output[i] = 'A';
            break;
        case 11:
            output[i] = 'B';
            break;
        case 12:
            output[i] = 'C';
            break;
        case 13:
            output[i] = 'D';
            break;
        case 14:
            output[i] = 'E';
            break;
        case 15:
            output[i] = 'F';
            break;
        }
    }
}

void StallSystem()
{
    for (uint64_t i = 1; i != 0; i++);
}

void printptrs(uint16_t count, ...)
{
    if (!count) return;
    wchar_t* pointer_list = 0;
    EfiSystemTable->BootServices->AllocatePool(AllocateAnyPages, ((count * 18)*2) + 1, &pointer_list);
    va_list varadic_args;
    __va_start(&varadic_args, count);
    for (uint32_t i = 0; i < count; i++)
    {
        Pointer2String(__crt_va_arg(varadic_args, uint64_t), pointer_list + (i*18));
        if (i + 1 != count)
        {
            pointer_list[(i * 18) - 1] = ' ';
            pointer_list[(i * 18) - 2] = ',';
        }
    }
    EfiSystemTable->ConOut->OutputString(EfiSystemTable->ConOut, pointer_list);
    EfiSystemTable->BootServices->FreePool(pointer_list);
}

#define dbgprint(i, c, ...) EfiSystemTable->ConOut->OutputString(EfiSystemTable->ConOut, i); printptrs(c, __VA_ARGS__); EfiSystemTable->ConOut->OutputString(EfiSystemTable->ConOut, L"\r\n")

void memset(void* address, uint8_t value, uint64_t length)
{
    for (uint64_t i = 0; i < length; i++)
    {
        *((uint8_t*)address + i) = value;
    }
}

void memcpy(void* dst, void* src, uint64_t length)
{
    for (uint64_t i = 0; i < length; i++)
    {
        *((uint8_t*)dst + i) = *((uint8_t*)src + i);
    }
}

int strlen(const char* string)
{
    for (uint32_t i = 0; i < 0x200000; i++) if (!string[i]) return i - 1;
    return 0x200000;
}

int wstrlen(const wchar_t* string)
{
    for (uint32_t i = 0; i < 0x200000; i++) if (!string[i]) return i - 1;
    return 0x200000;
}

#define ZeroMem(dst, len) memset(dst, 0, len)
#define CopyMem(dst, src, len) memcpy(dst, src, len)
#define StrLen(str) wstrlen(str)

/*
* claude coded all of this lol
*/

// ─── Helper: return total byte length of a device path including END node ─────
UINTN GetDevicePathSize(EFI_DEVICE_PATH_PROTOCOL* DevPath)
{
    EFI_DEVICE_PATH_PROTOCOL* Node = DevPath;

    if (Node == NULL) {
        // Just an END node
        return sizeof(EFI_DEVICE_PATH_PROTOCOL);
    }

    while (!(Node->Type == END_DEVICE_PATH_TYPE && Node->SubType == END_ENTIRE_DEVICE_PATH_SUBTYPE))
    {
        Node = (EFI_DEVICE_PATH_PROTOCOL*)((UINT8*)Node + Node->Length);
    }

    // Include the END node itself
    return (UINTN)((UINT8*)Node - (UINT8*)DevPath) + sizeof(EFI_DEVICE_PATH_PROTOCOL);
}

// ─── Main function ────────────────────────────────────────────────────────────
//
// Builds a device path of the form:
//   [DeviceHandle's existing path] + [FILEPATH node: FileName] + [END]
//
// Caller is responsible for freeing the returned buffer with gBS->FreePool()
//
EFI_DEVICE_PATH_PROTOCOL* FileDevicePath(EFI_HANDLE DeviceHandle, CHAR16* FileName)
{
    EFI_STATUS                Status;
    EFI_DEVICE_PATH_PROTOCOL* DevicePath;
    EFI_DEVICE_PATH_PROTOCOL* FullPath;
    EFI_DEVICE_PATH_PROTOCOL* FileNode;
    EFI_DEVICE_PATH_PROTOCOL* EndNode;

    UINTN  DevicePathSize;
    UINTN  FileNameSize;     // byte length of FileName including null terminator
    UINTN  FileNodeSize;     // FILEPATH node header + string
    UINTN  TotalSize;

    // ── 1. Get the base device path from the handle ──────────────────────────
    Status = EfiSystemTable->BootServices->OpenProtocol(
        DeviceHandle,
        &gEfiDevicePathProtocolGuid,
        (VOID**)&DevicePath,
        NULL, NULL,
        EFI_OPEN_PROTOCOL_GET_PROTOCOL
    );

    if (EFI_ERROR(Status)) {
        DevicePath = NULL;
    }

    // ── 2. Calculate sizes ───────────────────────────────────────────────────

    // Size of the base path, NOT including its END node
    // (we'll replace it with our file node + new END)
    DevicePathSize = (DevicePath != NULL)
        ? GetDevicePathSize(DevicePath) - sizeof(EFI_DEVICE_PATH_PROTOCOL)
        : 0;

    // CHAR16 string size in bytes, including null terminator
    FileNameSize = (StrLen(FileName) + 1) * sizeof(CHAR16);

    // FILEPATH_DEVICE_PATH node = generic header (4 bytes) + CHAR16 string
    FileNodeSize = sizeof(EFI_DEVICE_PATH_PROTOCOL) + FileNameSize;

    // Total = base path + file node + END node
    TotalSize = DevicePathSize + FileNodeSize + sizeof(EFI_DEVICE_PATH_PROTOCOL);

    // ── 3. Allocate output buffer ────────────────────────────────────────────
    Status = EfiSystemTable->BootServices->AllocatePool(EfiBootServicesData, TotalSize, (VOID**)&FullPath);
    if (EFI_ERROR(Status)) {
        return NULL;
    }

    ZeroMem(FullPath, TotalSize);

    // ── 4. Copy base device path (without its END node) ─────────────────────
    if (DevicePathSize > 0) {
        CopyMem(FullPath, DevicePath, DevicePathSize);
    }

    // ── 5. Build and write the FILEPATH node ─────────────────────────────────
    FileNode = (EFI_DEVICE_PATH_PROTOCOL*)((UINT8*)FullPath + DevicePathSize);

    FileNode->Type = MEDIA_DEVICE_PATH;       // 0x04
    FileNode->SubType = MEDIA_FILEPATH_DP;        // 0x04
    FileNode->Length = FileNodeSize;

    // Copy the filename string immediately after the node header
    CopyMem(
        (UINT8*)FileNode + sizeof(EFI_DEVICE_PATH_PROTOCOL),
        FileName,
        FileNameSize
    );

    // ── 6. Write the END node ────────────────────────────────────────────────
    EndNode = (EFI_DEVICE_PATH_PROTOCOL*)((UINT8*)FileNode + FileNodeSize);

    EndNode->Type = END_DEVICE_PATH_TYPE;          // 0x7F
    EndNode->SubType = END_ENTIRE_DEVICE_PATH_SUBTYPE; // 0xFF
    EndNode->Length = sizeof(EFI_DEVICE_PATH_PROTOCOL);

    return FullPath;
}