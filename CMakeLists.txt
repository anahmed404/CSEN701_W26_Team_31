# Generated Cmake Pico project file
cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    file(TO_CMAKE_PATH "$ENV{USERPROFILE}" USERHOME)
else()
    file(TO_CMAKE_PATH "$ENV{HOME}" USERHOME)
endif()
set(sdkVersion 2.3.1)
set(toolchainVersion 15_2_Rel1)
set(picotoolVersion 2.3.1)
set(picoVscode "${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake")
if (EXISTS "${picoVscode}")
    include("${picoVscode}")
endif()
# ====================================================================================
set(PICO_BOARD pico_w CACHE STRING "Board type")

# Pull in Raspberry Pi Pico SDK (must be before project)
include(MS_01/MS_01_Team_31_Code/pico_sdk_import.cmake)

project(Project C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Add executable targeting the source in MS_01/MS_01_Team_31_Code
add_executable(Project MS_01/MS_01_Team_31_Code/Project.c)

pico_set_program_name(Project "Project")
pico_set_program_version(Project "0.1")

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(Project 0)
pico_enable_stdio_usb(Project 1)

# Add the standard library to the build
target_link_libraries(Project
        pico_stdlib
        pico_cyw43_arch_lwip_threadsafe_background)

# Add the standard include files to the build
target_include_directories(Project PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}/MS_01/MS_01_Team_31_Code
)

# Add any user requested libraries
pico_add_extra_outputs(Project)
