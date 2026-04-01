cmake_minimum_required(VERSION 4.2)
add_library(cdboot MODULE
    src/entry.c
    )

add_library(

set_target_properties(cdboot PROPERTIES
    PREFIX ""
    OUTPUT_NAME "cdboot"
    SUFFIX ".efi"
    )

target_include_directories(cdboot SYSTEM PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/efi"
    )

if (MSVC)
    target_compile_options(cdboot PRIVATE
        /GS-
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