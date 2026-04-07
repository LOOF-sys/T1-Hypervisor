cmake_minimum_required(VERSION 4.2)
add_library(cdboot MODULE
    bootloader/src/bl_entry.c
    bootloader/src/bl_exit.c
    bootloader/src/bl_utils.c
    bootloader/src/bl_virtualize.c
     "bootloader/include/efi/protocol/efi-bio.h" "bootloader/include/efi/protocol/efi_disk.h" "bootloader/include/efi/protocol/efi-dp2tp.h")

set_target_properties(cdboot PROPERTIES
    PREFIX ""
    OUTPUT_NAME "bootx64"
    SUFFIX ".efi"
    )

target_include_directories(cdboot SYSTEM PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/bootloader/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/bootloader/include/efi"
    )

if (MSVC)
    target_compile_options(cdboot PRIVATE
        /GS-
        /Oi-
        )
    
    target_link_options(cdboot PRIVATE
        /SUBSYSTEM:EFI_APPLICATION
        /ENTRY:EfiEntry
        /NODEFAULTLIB
        /DLL
        /MANIFEST:NO
        )
else()
endif()