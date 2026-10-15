cmake_minimum_required(VERSION 3.13)

# Pull in Raspberry Pi Pico SDK
include(pico_sdk_import.cmake)

project(embedded_systems_project C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# Set target board to Raspberry Pi Pico W
set(PICO_BOARD pico_w CACHE STRING "Board type (pico_w)")

# Initialize the Pico SDK
pico_sdk_init()

# Define project executable
add_executable(embedded_systems_project
    main.c
)

# Pull in required libraries
# pico_cyw43_arch_none: Driver for CYW43439 chip (used for Pico W onboard LED / low-level wireless)
# If full networking/TCP-IP is needed later, replace with pico_cyw43_arch_lwip_poll or pico_cyw43_arch_lwip_threadsafe_background
target_link_libraries(embedded_systems_project
    pico_stdlib
    pico_cyw43_arch_none
)

# Enable USB CDC serial output and disable UART serial output (tweak as needed)
pico_enable_stdio_usb(embedded_systems_project 1)
pico_enable_stdio_uart(embedded_systems_project 0)

# Create map/bin/hex/uf2 files alongside the elf binary
pico_add_extra_outputs(embedded_systems_project)
