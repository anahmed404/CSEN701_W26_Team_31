# Generated CMake Pico project file for Milestone 2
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

# Pull in Raspberry Pi Pico SDK
include(pico_sdk_import.cmake)

project(MS_02_Project C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Add executable with source files
add_executable(MS_02_Project
    main.c
    web_interface/web_server.c
    dc_motor/dc_motor.c
    # Add other teammate source files here as they are implemented:
    # servo/servo.c
    # ultrasonic/ultrasonic.c
    # lcd_i2c/lcd_i2c.c
    # peripherals/peripherals.c
)

pico_set_program_name(MS_02_Project "MS_02_Project")
pico_set_program_version(MS_02_Project "0.2")

# Enable USB serial output, disable UART
pico_enable_stdio_uart(MS_02_Project 0)
pico_enable_stdio_usb(MS_02_Project 1)

# Link all required Pico libraries and drivers
target_link_libraries(MS_02_Project
    pico_stdlib
    pico_cyw43_arch_lwip_threadsafe_background   # lwIP TCP/IP stack with background processing
    pico_mbedtls                                 # SHA-1 and Base64 for WebSocket handshake
    hardware_pwm                                 # Servos and DC Motor speed
    hardware_i2c                                 # 16x2 LCD with I2C adapter
    hardware_adc                                 # Potentiometer analog input
    hardware_gpio                                # Buttons, LEDs, Limit Switch, Buzzer
    hardware_timer                               # Precise timing (Ultrasonic sensor)
    pico_mbedtls 
)

# Include paths for all team modules
target_include_directories(MS_02_Project PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
    ${CMAKE_CURRENT_LIST_DIR}/web_interface
    ${CMAKE_CURRENT_LIST_DIR}/servo
    ${CMAKE_CURRENT_LIST_DIR}/dc_motor
    ${CMAKE_CURRENT_LIST_DIR}/ultrasonic
    ${CMAKE_CURRENT_LIST_DIR}/lcd_i2c
    ${CMAKE_CURRENT_LIST_DIR}/peripherals
)

# Separate dummy actuator test executable. Build/flash this UF2 instead of
# MS_02_Project while validating the DC motor.
add_executable(test_dc_motor
    dc_motor/test_dc_motor.c
    dc_motor/dc_motor.c
)

pico_set_program_name(test_dc_motor "test_dc_motor")
pico_set_program_version(test_dc_motor "0.1")
pico_enable_stdio_uart(test_dc_motor 0)
pico_enable_stdio_usb(test_dc_motor 1)

target_link_libraries(test_dc_motor
    pico_stdlib
    hardware_pwm
    hardware_gpio
)

target_include_directories(test_dc_motor PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
    ${CMAKE_CURRENT_LIST_DIR}/dc_motor
)

pico_add_extra_outputs(test_dc_motor)

# Generate UF2 and bin outputs
pico_add_extra_outputs(MS_02_Project)
