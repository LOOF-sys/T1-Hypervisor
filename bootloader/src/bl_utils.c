#include <efi.h>

#include <efi/protocol/efi-lip.h>
#include <efi/protocol/efi-dbp.h>
#include <efi/protocol/efi-sfsp.h>
#include <efi/protocol/efi-bio.h>
#include <efi/protocol/efi-dp2tp.h>

#define END_DEVICE_PATH_TYPE 0x7F
#define END_ENTIRE_DEVICE_PATH_SUBTYPE 0xFF

#define MEDIA_DEVICE_PATH 0x04
#define MEDIA_FILEPATH_DP 0x04

extern EFI_SYSTEM_TABLE* EfiSystemTable = 0;
extern EFI_HANDLE* BootloaderImageHandle = 0;
extern EFI_GUID gEfiLoadedImageProtocolGuid = EFI_LOADED_IMAGE_PROTOCOL_GUID;
extern EFI_GUID gEfiDriverBindingProtocolGuid = EFI_DRIVER_BINDING_PROTOCOL_GUID;
extern EFI_GUID gEfiSimpleFileSystemProtocolGuid = EFI_SIMPLE_FILE_SYSTEM_PROTOCOL_GUID;
extern EFI_GUID gEfiDevicePathProtocolGuid = EFI_DEVICE_PATH_PROTOCOL_GUID;
extern EFI_GUID gEfiSimpleTextOutputProtocolGuid = EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL_GUID;
extern EFI_GUID gEfiFileInfoGuid = EFI_FILE_INFO_ID;
extern EFI_GUID gEfiFileSystemInfoGuid = EFI_FILE_SYSTEM_INFO_ID;
extern EFI_GUID gEfiBlockIoProtocolGuid = EFI_BLOCK_IO_PROTOCOL_GUID;
extern EFI_GUID gEfiDevicePathToTextProtocolGuid = EFI_DEVICE_PATH_TO_TEXT_PROTOCOL_GUID;

void InitBootloader(EFI_SYSTEM_TABLE* SystemTable, EFI_HANDLE* ImageHandle)
{
    if (EfiSystemTable || BootloaderImageHandle) return;
    EfiSystemTable = SystemTable;
    BootloaderImageHandle = ImageHandle;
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
    EfiSystemTable->BootServices->Stall(0xffffffff);
}

void printptrs(uint16_t count, ...)
{
    if (!count) return;
    wchar_t* pointer_list = 0;
    EfiSystemTable->BootServices->AllocatePool(AllocateAnyPages, ((count * 18)*2) + 2, &pointer_list);
    pointer_list[(count * 18) - 2] = 0;
    va_list varadic_args;
    __va_start(&varadic_args, count);
    for (uint32_t i = 0; i < count; i++)
    {
        Pointer2String(__crt_va_arg(varadic_args, uint64_t), pointer_list + (i*18));
        if (i + 1 != count)
        {
            pointer_list[((i+1) * 18) - 1] = ' ';
            pointer_list[((i+1) * 18) - 2] = ',';
        }
    }
    EfiSystemTable->ConOut->OutputString(EfiSystemTable->ConOut, pointer_list);
    EfiSystemTable->BootServices->FreePool(pointer_list);
}

#define dbgprint(i, c, ...) EfiSystemTable->ConOut->OutputString(EfiSystemTable->ConOut, i); printptrs(c, __VA_ARGS__); EfiSystemTable->ConOut->OutputString(EfiSystemTable->ConOut, L"\r\n")
#define dbgprint_split(s1, s2) EfiSystemTable->ConOut->OutputString(EfiSystemTable->ConOut, s1); EfiSystemTable->ConOut->OutputString(EfiSystemTable->ConOut, s2); EfiSystemTable->ConOut->OutputString(EfiSystemTable->ConOut, L"\r\n")
#define sldbgprint(i, c, ...) EfiSystemTable->ConOut->OutputString(EfiSystemTable->ConOut, i); printptrs(c, __VA_ARGS__);
#define sldbgprint_split(s1, s2) EfiSystemTable->ConOut->OutputString(EfiSystemTable->ConOut, s1); EfiSystemTable->ConOut->OutputString(EfiSystemTable->ConOut, s2);

#pragma optimize("", off)
void memset(void* address, uint8_t value, uint64_t length)
{
    for (uint64_t i = 0; i < length; i++)
    {
        *((uint8_t*)address + i) = value;
    }
}

void memcpy(void* dst, void* src, uint64_t length)
{
    //dbgprint(L"memcpy(): LOG STARTED: ", 0, 0);
    for (uint64_t i = 0; i < length; i++)
    {
        //dbgprint(L"memcpy(): write log: ", 2, ((uint8_t*)dst + i), ((uint8_t*)src + i));
        *((uint8_t*)dst + i) = *((uint8_t*)src + i);
    }
}
#pragma optimize("", on)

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
#define alloc(size, pointer) EfiSystemTable->BootServices->AllocatePool(AllocateAnyPages, size, pointer)
#define free(ptr) EfiSystemTable->BootServices->FreePool(ptr)

UINTN GetDevicePathSize(EFI_DEVICE_PATH_PROTOCOL* DevPath)
{
    EFI_DEVICE_PATH_PROTOCOL* Node = DevPath;
    while (!(Node->Type == END_DEVICE_PATH_TYPE && Node->SubType == END_ENTIRE_DEVICE_PATH_SUBTYPE))
    {
        /*
        sldbgprint(L"GetDevicePathSize(): Length: ", 1, Node->Length)
        sldbgprint_split(L", Path: [", (wchar_t*)(Node + 1));
        sldbgprint_split(L"], [", (wchar_t*)(Node + 1) + 1);
        sldbgprint_split(L"], [", (wchar_t*)(Node + 1) + 2);
        sldbgprint_split(L"], [", (wchar_t*)(Node + 1) + 3);
        sldbgprint_split(L"], [", (wchar_t*)(Node + 1) + 4);
        sldbgprint_split(L"], [", (wchar_t*)(Node + 1) + 5, 0, 0);
        dbgprint(L"]", 0, 0);*/
        Node = (EFI_DEVICE_PATH_PROTOCOL*)((UINT8*)Node + Node->Length);
    }
    // return total path nodes region for full path length of this device
    return (UINTN)((UINT8*)Node - (UINT8*)DevPath);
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

    dbgprint(L"FileDevicePath(): Entered routine", 0, 0);

    // ── 1. Get the base device path from the handle ──────────────────────────
    Status = EfiSystemTable->BootServices->OpenProtocol(
        DeviceHandle,
        &gEfiDevicePathProtocolGuid,
        (VOID**)&DevicePath,
        BootloaderImageHandle,
        NULL,
        EFI_OPEN_PROTOCOL_GET_PROTOCOL
    );

    if (EFI_ERROR(Status))
    {
        dbgprint(L"FileDevicePath(): failed to obtain a path protocol for specified device, code: ", 1, Status);
        DevicePath = NULL;
        return NULL;
    }

    // get length of all path nodes forming path to device, then get file path length with node header length, then allocate combine path
    DevicePathSize = GetDevicePathSize(DevicePath);
    FileNameSize = (StrLen(FileName) + 1) * sizeof(CHAR16);
    FileNodeSize = sizeof(EFI_DEVICE_PATH_PROTOCOL) + FileNameSize;
    TotalSize = DevicePathSize + FileNodeSize + sizeof(EFI_DEVICE_PATH_PROTOCOL);
    alloc(TotalSize, &FullPath);
    dbgprint(L"FileDevicePath(): DEBUG 1: ", 5, DevicePathSize, FileNameSize, FileNodeSize, TotalSize, Status);

    // clear region for write & write device path first to be appended to by the file path nodes
    ZeroMem(FullPath, TotalSize);
    CopyMem(FullPath, DevicePath, DevicePathSize);

    dbgprint(L"FileDevicePath(): DEBUG 2: ", 1, FullPath);

    FileNode = (EFI_DEVICE_PATH_PROTOCOL*)((UINT8*)FullPath + DevicePathSize);
    FileNode->Type = MEDIA_DEVICE_PATH;       // 0x04
    FileNode->SubType = MEDIA_FILEPATH_DP;        // 0x04
    FileNode->Length = (uint16_t)FileNodeSize;

    dbgprint(L"FileDevicePath(): DEBUG 3: ", 1, FileNode);

    // Copy the filename string immediately after the node header
    CopyMem(
        (UINT8*)FileNode + sizeof(EFI_DEVICE_PATH_PROTOCOL),
        FileName,
        FileNameSize
    );

    dbgprint(L"FileDevicePath(): DEBUG 4", 0, 0);

    // append end node to the file path
    EndNode = (EFI_DEVICE_PATH_PROTOCOL*)((UINT8*)FileNode + FileNodeSize);
    EndNode->Type = END_DEVICE_PATH_TYPE;          // 0x7F
    EndNode->SubType = END_ENTIRE_DEVICE_PATH_SUBTYPE; // 0xFF
    EndNode->Length = sizeof(EFI_DEVICE_PATH_PROTOCOL);

    dbgprint(L"FileDevicePath(): Exiting routine", 0, 0);

    return FullPath;
}