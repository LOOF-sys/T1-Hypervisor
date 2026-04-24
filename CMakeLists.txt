cmake_minimum_required(VERSION 4.2)
enable_language(ASM_MASM)

# Bootloader
add_library(cdboot MODULE
    bootloader/src/bl_entry.c
    bootloader/src/bl_exit.c
    bootloader/src/bl_utils.c
    bootloader/src/bl_virtualize.c
    bootloader/src/bl_spoofer.c
    bootloader/src/bl_cr3m.asm
)

set_target_properties(cdboot PROPERTIES
    PREFIX ""
    OUTPUT_NAME "bootx64"
    SUFFIX ".efi"
)

target_include_directories(cdboot SYSTEM PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/bootloader/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/bootloader/include/efi"
)

# Hypervisor
add_library(hypervisor MODULE
    hypervisor/src/hv_entry.c
    hypervisor/src/hv_entry_asm.asm
    hypervisor/src/intrinsics.asm
)

set_target_properties(hypervisor PROPERTIES
    PREFIX ""
    OUTPUT_NAME "hypervisor"
    SUFFIX ""
)

target_include_directories(hypervisor SYSTEM PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/hypervisor/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/hypervisor/include/std"
)

if (MSVC)
    # Bootloader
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

    # Hypervisor
    target_compile_options(hypervisor PRIVATE
        /GS-
        /Oi-
        )
    
    target_link_options(hypervisor PRIVATE
        /SUBSYSTEM:EFI_APPLICATION
        /ENTRY:HvEntry
        /NODEFAULTLIB
        /DLL
        /MANIFEST:NO
        )
else()
endif()