/**
 * @file efi-pbcp.h
 * @author jdp_
 * @brief EFI Driver Binding Protocol
 * @version 1.0.0
 * @date 2026-02-12
 * @copyright Copyright (c) 2026
 */

#ifndef _EFI_DBP_H
#define _EFI_DBP_H

#include <efi.h>

#define EFI_DRIVER_BINDING_PROTOCOL_GUID {0x18A031AB,0xB443,0x4D1A,{0xA5,0xC0,0x0C,0x09,0x26,0x1E,0x9F,0x71}}

typedef struct _EFI_DRIVER_BINDING_PROTOCOL   EFI_DRIVER_BINDING_PROTOCOL;

typedef
EFI_STATUS
(EFIAPI* EFI_DRIVER_BINDING_PROTOCOL_SUPPORTED)(
    IN EFI_DRIVER_BINDING_PROTOCOL* This,
    IN EFI_HANDLE                   ControllerHandle,
    IN EFI_DEVICE_PATH_PROTOCOL* RemainingDevicePath OPTIONAL
    );

typedef
EFI_STATUS
(EFIAPI* EFI_DRIVER_BINDING_PROTOCOL_START)(
    IN EFI_DRIVER_BINDING_PROTOCOL* This,
    IN EFI_HANDLE                   ControllerHandle,
    IN EFI_DEVICE_PATH_PROTOCOL* RemainingDevicePath OPTIONAL
    );

typedef
EFI_STATUS
(EFIAPI* EFI_DRIVER_BINDING_PROTOCOL_STOP)(
    IN EFI_DRIVER_BINDING_PROTOCOL* This,
    IN EFI_HANDLE                   ControllerHandle,
    IN UINTN                        NumberOfChildren,
    IN EFI_HANDLE* ChildHandleBuffer OPTIONAL
    );

struct _EFI_DRIVER_BINDING_PROTOCOL
{
    EFI_DRIVER_BINDING_PROTOCOL_SUPPORTED Supported;
    EFI_DRIVER_BINDING_PROTOCOL_START     Start;
    EFI_DRIVER_BINDING_PROTOCOL_STOP      Stop;
    UINT32                                Version;
    EFI_HANDLE                            ImageHandle;
    EFI_HANDLE                            DriverBindingHandle;
};

#endif