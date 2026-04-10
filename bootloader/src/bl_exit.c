#include "bl_utils.h"

EFI_STATUS ChainLoadBootloader(EFI_HANDLE ImageHandle, EFI_HANDLE DeviceHandle)
{
    EFI_STATUS   Status;
    EFI_HANDLE   NewImageHandle;

    dbgprint(L"ChainLoadBootloader(): Entered routine", 0, 0);
    // Build a file device path: DeviceHandle + \EFI\BOOT\bootx64.efi
    EFI_DEVICE_PATH_PROTOCOL* FilePath = FileDevicePath(
        DeviceHandle,
        L"\\EFI\\BOOT\\bootx64.efi"
    );

    EFI_DEVICE_PATH_TO_TEXT_PROTOCOL* Path2Text;
    EfiSystemTable->BootServices->LocateProtocol(
        &gEfiDevicePathToTextProtocolGuid,
        NULL,
        &Path2Text
    );

    dbgprint_split(L"ChainLoadBootloader(): Path: ", Path2Text->ConvertDevicePathToText(FilePath, EFI_FALSE, EFI_FALSE));

    if (!FilePath)
    {
        dbgprint(L"ChainLoadBootloader(): Device path could not be created", 0, 0);
        return EFI_ABORTED;
    }

    dbgprint(L"ChainLoadBootloader(): Device path created", 0, 0);

    // Load the image into memory
    Status = EfiSystemTable->BootServices->LoadImage(
        EFI_FALSE,          // BootPolicy = FALSE for apps, TRUE for OS loaders
        ImageHandle,    // Parent image
        FilePath,       // Device path to the .efi file
        NULL,           // Load from device path, not a buffer
        0,
        &NewImageHandle
    );
    if (EFI_ERROR(Status))
    {
        dbgprint(L"ChainLoadBootloader(): LoadImage failed with code: ", 1, Status);
        return Status;
    }

    // Hand off execution — this typically does not return
    dbgprint(L"ChainLoadBootloader(): Starting bootx64.efi", 0, 0);
    dbgprint((wchar_t*)(FilePath + 1), 0, 0);
    free(FilePath);
    Status = EfiSystemTable->BootServices->StartImage(NewImageHandle, NULL, NULL);
    if (EFI_ERROR(Status)) dbgprint(L"ChainLoadBootloader(): Failed to start bootx64.efi: ", 1, Status);

    return Status; // Only reached if StartImage fails
}



EFI_STATUS ExitBootServices(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE* SystemTable)
{
    EFI_STATUS Status;
    UINTN HandleCount;
    EFI_HANDLE* Handles;
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL* FileSystem;
    EFI_FILE_PROTOCOL* Root, * BootFile;

    dbgprint(L"ExitBootServices(): Entered routine",0,0);

    Status = SystemTable->BootServices->LocateHandleBuffer(
        ByProtocol,
        &gEfiBlockIoProtocolGuid,
        NULL,
        &HandleCount,
        &Handles
    );
    if (EFI_ERROR(Status))
    {
        dbgprint(L"ExitBootServices(): Failed to get a list of I/O Block devices: ", 1, Status);
        return Status;
    }
    dbgprint(L"ExitBootServices(): Drives: ", 1, HandleCount);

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
        dbgprint(L"ExitBootServices(): Failed to get SFS Handles list: ", 1, Status);
        return Status;
    }
    dbgprint(L"ExitBootServices(): Handle Count: ", 1, HandleCount);

    // iterate all efi handles that support the sfs protocol
    for (uint64_t i = 0; i < HandleCount; i++)
    {
        Status = SystemTable->BootServices->OpenProtocol(
            Handles[i],
            &gEfiSimpleFileSystemProtocolGuid,
            (void**)&FileSystem,
            ImageHandle, NULL,
            EFI_OPEN_PROTOCOL_GET_PROTOCOL
        );
        if (EFI_ERROR(Status))
        {
            dbgprint(L"ExitBootServices(): Failed to obtain SFS for object, ", 1, Status);
            continue;
        }

        Status = FileSystem->OpenVolume(FileSystem, &Root);
        if (EFI_ERROR(Status))
        {
            dbgprint(L"ExitBootServices(): Failed to open volume", 1, Status);
            continue;
        }

        EFI_FILE_SYSTEM_INFO* VolumeInfo;
        INTN VolumeInfoSize = sizeof(EFI_FILE_SYSTEM_INFO) + 0x100;
        alloc(VolumeInfoSize, &VolumeInfo);
        Status = Root->GetInfo(Root, &gEfiFileSystemInfoGuid, &VolumeInfoSize, VolumeInfo);
        if (EFI_ERROR(Status))
        {
            dbgprint(L"ExitBootServices(): Failed to obtain volume information with code & new size: ", 2, Status, (uint64_t)VolumeInfoSize);
        }
        else
        {
            dbgprint_split(L"ExitBootServices(): Volume Name: ", (wchar_t*)(&VolumeInfo->VolumeLabel));
        }
        free(VolumeInfo);

        dbgprint(L"ExitBootServices(): Entering bootx64.efi check", 0, 0);

        // check if this is the usb were booting from by seeing hypervisor file
        Status = Root->Open(Root, &BootFile, L"\\EFI\\BOOT\\hypervisor", EFI_FILE_MODE_READ, 0);
        if (!EFI_ERROR(Status))
        {
            dbgprint(L"ExitBootServices(): Skipping USB (current drive)", 0, 0);
            Root->Close(Root);
            continue;
        }

        // check for boot file
        Status = Root->Open(Root, &BootFile, L"\\EFI\\BOOT\\bootx64.efi", EFI_FILE_MODE_READ, 0);
        if (!EFI_ERROR(Status))
        {
            // allocate file info
            EFI_FILE_INFO* BootFileInfo;
            alloc(sizeof(EFI_FILE_INFO) + 0x200, &BootFileInfo);

            // size
            INTN BootFileInfoSize = sizeof(EFI_FILE_INFO) + 0x200;
            memset(BootFileInfo, 0, BootFileInfoSize);

            // get info
            Status = BootFile->GetInfo(BootFile, &gEfiFileInfoGuid, &BootFileInfoSize, BootFileInfo);
            BootFile->Close(BootFile);
            Root->Close(Root);

            // dbg info & transfer
            dbgprint(L"ExitBootServices(): Located a bootx64.efi: ", 5, BootFileInfoSize, BootFileInfo->FileSize, ImageHandle, Handles[i], Status);
            free(BootFileInfo);
            ChainLoadBootloader(ImageHandle, Handles[i]);
            dbgprint(L"ExitBootServices(): This file cannot be booted", 0, 0);
            break;
        }
        Root->Close(Root);
        dbgprint(L"ExitBootServices(): This device does not contain a bootx64.efi file", 0, 0);
    }

    dbgprint(L"ExitBootServices(): failed to find a bootx64.efi to launch from", 0, 0);
    return EFI_ABORTED;
}