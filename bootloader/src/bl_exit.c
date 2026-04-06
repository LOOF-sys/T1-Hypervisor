#include "bl_utils.h"

EFI_STATUS ChainLoadBootloader(EFI_HANDLE ImageHandle, EFI_HANDLE DeviceHandle)
{
    EFI_STATUS   Status;
    EFI_HANDLE   NewImageHandle;

    // Build a file device path: DeviceHandle + \EFI\BOOT\bootx64.efi
    EFI_DEVICE_PATH_PROTOCOL* FilePath = FileDevicePath(
        DeviceHandle,
        L"\\EFI\\BOOT\\bootx64.efi"
    );

    // Load the image into memory
    Status = EfiSystemTable->BootServices->LoadImage(
        EFI_FALSE,          // BootPolicy = FALSE for apps, TRUE for OS loaders
        NULL,    // Parent image
        FilePath,       // Device path to the .efi file
        NULL,           // Load from device path, not a buffer
        0,
        &NewImageHandle
    );
    if (EFI_ERROR(Status)) return Status;

    // Hand off execution — this typically does not return
    dbgprint("Starting bootx64.efi", 0, 0);
    dbgprint((wchar_t*)(FilePath + 1), 0, 0);
    Status = EfiSystemTable->BootServices->StartImage(NewImageHandle, NULL, NULL);

    return Status; // Only reached if StartImage fails
}

EFI_STATUS ExitBootServices(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE* SystemTable)
{
    EFI_STATUS Status;
    UINTN HandleCount;
    EFI_HANDLE* Handles;
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL* FileSystem;
    EFI_FILE_PROTOCOL* Root, * BootFile;

    // Get all handles that support SimpleFileSystem
    Status = SystemTable->BootServices->LocateHandleBuffer(
        ByProtocol,
        &gEfiSimpleFileSystemProtocolGuid,
        NULL,
        &HandleCount,
        &Handles
    );

    if (EFI_ERROR(Status))
    {
        dbgprint(L"failed to get sfs handle list, ", 1, Status);
        return Status;
    }

    // iterate all efi handles that support the sfs protocol
    for (uint64_t i = 0; i < HandleCount; i++)
    {
        if (Handles[i] == ImageHandle) continue;

        Status = SystemTable->BootServices->OpenProtocol(
            Handles[i],
            &gEfiSimpleFileSystemProtocolGuid,
            (void**)&FileSystem,
            ImageHandle, NULL,
            EFI_OPEN_PROTOCOL_GET_PROTOCOL
        );
        if (EFI_ERROR(Status))
        {
            dbgprint(L"Failed to obtain SFS for object, ", 1, Status);
            continue;
        }

        Status = FileSystem->OpenVolume(FileSystem, &Root);
        if (EFI_ERROR(Status)) continue;

        // Try to open the target file
        Status = Root->Open(Root, &BootFile, L"\\EFI\\BOOT\\bootx64.efi", EFI_FILE_MODE_READ, 0);
        if (!EFI_ERROR(Status))
        {
            // conmvert this to an allocation and add +0x400 bytes to accoubnt for file name
            EFI_FILE_INFO BootFileInfo;
            INTN BootFileInfoSize = sizeof(BootFileInfo);
            memset(&BootFileInfo, 0, BootFileInfoSize);
            Status = BootFile->GetInfo(BootFile, &gEfiFileInfoGuid, &BootFileInfoSize, &BootFileInfo);
            BootFile->Close(BootFile);
            Root->Close(Root);
            dbgprint(L"located a bootx64.efi:", 5, BootFileInfoSize, BootFileInfo.FileSize, ImageHandle, Handles[i], Status);
            ChainLoadBootloader(ImageHandle, Handles[i]);
            break;
        }
        Root->Close(Root);
    }

    dbgprint(L"failed to find a bootx64.efi to launch from", 0, 0);
    return EFI_ABORTED;
}