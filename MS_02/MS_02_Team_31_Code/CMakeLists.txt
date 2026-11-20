# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.3.1)
set(toolchainVersion 15_2_Rel1)
set(picotoolVersion 2.3.1)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico_w CACHE STRING "Board type")

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(MS_02 C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Application (main.c) + one .c per driver (HAL layer)
add_executable(MS_02
        main.c
        dc_motor.c
        ultrasonic.c
        lcd_i2c.c
)

pico_set_program_name(MS_02 "MS_02")
pico_set_program_version(MS_02 "0.1")

# printf goes over USB, not UART
pico_enable_stdio_uart(MS_02 0)
pico_enable_stdio_usb(MS_02 1)

# hardware_pwm: motor speed (ENA)   hardware_i2c: LCD backpack
target_link_libraries(MS_02
        pico_stdlib
        hardware_pwm
        hardware_i2c
        pico_cyw43_arch_none)

target_include_directories(MS_02 PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
)

# Produce .uf2 / .hex / .bin alongside the .elf
pico_add_extra_outputs(MS_02)
