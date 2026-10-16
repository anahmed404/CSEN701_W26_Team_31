cmake_minimum_required(VERSION 3.13)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.1.1)
set(toolchainVersion 14_2_Rel1)
set(picotoolVersion 2.1.1)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================

# Set target board to Raspberry Pi Pico W
set(PICO_BOARD pico_w CACHE STRING "Board type (pico_w)")

# Pull in Raspberry Pi Pico SDK
include(pico_sdk_import.cmake)

project(embedded_systems_project C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# Initialize the Pico SDK
pico_sdk_init()

# Define project executable
add_executable(embedded_systems_project
    main.c
)

# Pull in required libraries
# pico_cyw43_arch_none: Driver for CYW43439 chip (used for Pico W onboard LED / wireless)
target_link_libraries(embedded_systems_project
    pico_stdlib
    pico_cyw43_arch_none
)

# Enable USB CDC serial output and disable UART serial output
pico_enable_stdio_usb(embedded_systems_project 1)
pico_enable_stdio_uart(embedded_systems_project 0)

# Create map/bin/hex/uf2 files alongside the elf binary
pico_add_extra_outputs(embedded_systems_project)
