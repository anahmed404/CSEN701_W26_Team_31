# Generated CMake Pico project file for Milestone 3 (FreeRTOS)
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

# Pull in FreeRTOS-Kernel (uses FREERTOS_KERNEL_PATH if provided, else fetches V11.1.0)
if (NOT DEFINED FREERTOS_KERNEL_PATH AND DEFINED ENV{FREERTOS_KERNEL_PATH})
    set(FREERTOS_KERNEL_PATH $ENV{FREERTOS_KERNEL_PATH})
endif()
if (NOT FREERTOS_KERNEL_PATH OR NOT EXISTS "${FREERTOS_KERNEL_PATH}/portable/ThirdParty/GCC/RP2040/FreeRTOS_Kernel_import.cmake")
    if (POLICY CMP0169)
        cmake_policy(SET CMP0169 OLD)
    endif()
    include(FetchContent)
    FetchContent_Declare(
        FreeRTOS-Kernel
        URL https://github.com/FreeRTOS/FreeRTOS-Kernel/archive/refs/tags/V11.1.0.tar.gz
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_Populate(FreeRTOS-Kernel)
    set(FREERTOS_KERNEL_PATH "${freertos-kernel_SOURCE_DIR}")
endif()

project(MS_03_Project C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Initialise FreeRTOS-Kernel for RP2040
include(${FREERTOS_KERNEL_PATH}/portable/ThirdParty/GCC/RP2040/FreeRTOS_Kernel_import.cmake)

# Add executable with source files
add_executable(MS_03_Project
    main.c
    web_interface/web_server.c
    dc_motor/dc_motor.c
    servo/servo.c
    launcher/launcher.c
)

pico_set_program_name(MS_03_Project "MS_03_Project")
pico_set_program_version(MS_03_Project "0.3")

# Enable USB serial output, disable UART
pico_enable_stdio_uart(MS_03_Project 0)
pico_enable_stdio_usb(MS_03_Project 1)

# Link all required Pico libraries, FreeRTOS, and drivers
target_link_libraries(MS_03_Project PRIVATE
    pico_stdlib
    pico_cyw43_arch_lwip_sys_freertos            # lwIP TCP/IP stack integrated with FreeRTOS
    FreeRTOS-Kernel-Heap4                        # FreeRTOS kernel with heap_4 allocator
    pico_mbedtls                                 # SHA-1 and Base64 for WebSocket handshake
    hardware_pwm                                 # Servos and DC Motor speed
    hardware_i2c                                 # 16x2 LCD with I2C adapter
    hardware_adc                                 # Potentiometer analog input
    hardware_gpio                                # Buttons, LEDs, Limit Switch, Buzzer
    hardware_timer                               # Precise timing (Ultrasonic sensor)
)

# Include paths for all team modules
target_include_directories(MS_03_Project PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
    ${CMAKE_CURRENT_LIST_DIR}/web_interface
    ${CMAKE_CURRENT_LIST_DIR}/servo
    ${CMAKE_CURRENT_LIST_DIR}/launcher
    ${CMAKE_CURRENT_LIST_DIR}/dc_motor
    ${CMAKE_CURRENT_LIST_DIR}/ultrasonic
    ${CMAKE_CURRENT_LIST_DIR}/lcd_i2c
    ${CMAKE_CURRENT_LIST_DIR}/peripherals
    ${CMAKE_CURRENT_LIST_DIR}/reward
    ${CMAKE_CURRENT_LIST_DIR}/limit_switch
    ${CMAKE_CURRENT_LIST_DIR}/push_button
    ${CMAKE_CURRENT_LIST_DIR}/rgb_led
    ${CMAKE_CURRENT_LIST_DIR}/passive_buzzer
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

option(COMPONENT_TEST_COMMON_ANODE "Use a common-anode RGB LED in the bench test" OFF)

function(add_component_test component)
    add_library(${component} STATIC ${component}/${component}.c)
    target_include_directories(${component} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/${component})
    target_link_libraries(${component} PRIVATE pico_stdlib ${ARGN})

    add_executable(test_${component} ${component}/test_${component}.c)
    target_link_libraries(test_${component} PRIVATE pico_stdlib ${component})
    pico_enable_stdio_uart(test_${component} 0)
    pico_enable_stdio_usb(test_${component} 1)
    pico_add_extra_outputs(test_${component})
endfunction()

add_component_test(push_button)
target_include_directories(push_button PRIVATE peripherals)
add_component_test(limit_switch)
target_include_directories(limit_switch PRIVATE peripherals)
add_component_test(rgb_led)
target_compile_definitions(test_rgb_led PRIVATE
    COMPONENT_TEST_COMMON_ANODE=$<BOOL:${COMPONENT_TEST_COMMON_ANODE}>
)
add_component_test(passive_buzzer hardware_clocks hardware_pwm)
add_component_test(potentiometer hardware_adc)
add_component_test(ultrasonic)
# 16x2 LCD over I2C (PCF8574). lcd_i2c.h includes hardware/i2c.h, so the
# test program needs hardware_i2c too (add_component_test links it privately).
add_component_test(lcd_i2c hardware_i2c)
target_link_libraries(test_lcd_i2c PRIVATE hardware_i2c)

# Subsystem 5: reward release (Servo 3 + RGB blue + victory jingle).
add_library(reward STATIC reward/reward.c)
target_include_directories(reward PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/reward
)
target_link_libraries(reward PRIVATE
    pico_stdlib
    hardware_pwm
    rgb_led
    passive_buzzer
)

add_executable(test_reward reward/test_reward.c)
target_link_libraries(test_reward PRIVATE
    pico_stdlib
    reward
    rgb_led
    passive_buzzer
    hardware_pwm
    hardware_clocks
)
pico_enable_stdio_uart(test_reward 0)
pico_enable_stdio_usb(test_reward 1)
pico_add_extra_outputs(test_reward)

# Wire subsystem modules into the main MS_03 firmware.
target_link_libraries(MS_03_Project PRIVATE
    reward
    ultrasonic
    limit_switch
    push_button
    rgb_led
    passive_buzzer
    lcd_i2c
    potentiometer
    hardware_pwm
    hardware_clocks
)

# Combined breadboard test uses the same drivers as the individual tests.
add_executable(test_components peripherals/test_components.c)
target_compile_definitions(test_components PRIVATE
    COMPONENT_TEST_COMMON_ANODE=$<BOOL:${COMPONENT_TEST_COMMON_ANODE}>
)
target_link_libraries(test_components PRIVATE
    pico_stdlib push_button limit_switch rgb_led passive_buzzer potentiometer
)
pico_enable_stdio_uart(test_components 0)
pico_enable_stdio_usb(test_components 1)
pico_add_extra_outputs(test_components)

# Generate UF2 and bin outputs
pico_add_extra_outputs(MS_03_Project)

# Standalone pin-check firmware: sets all used project GPIOs HIGH (3.3 V)
add_executable(test_pins peripherals/test_pins.c)
target_link_libraries(test_pins PRIVATE pico_stdlib)
pico_enable_stdio_uart(test_pins 0)
pico_enable_stdio_usb(test_pins 1)
pico_add_extra_outputs(test_pins)

# Simple LCD text test
add_executable(test_lcd_text lcd_i2c/test_lcd_text.c)
target_link_libraries(test_lcd_text PRIVATE pico_stdlib lcd_i2c hardware_i2c)
pico_enable_stdio_uart(test_lcd_text 0)
pico_enable_stdio_usb(test_lcd_text 1)
pico_add_extra_outputs(test_lcd_text)

# Independent 3-servo test (GP0, GP1, GP13)
add_executable(test_servos servo/test_servos.c servo/servo.c)
target_include_directories(test_servos PRIVATE ${CMAKE_CURRENT_LIST_DIR}/servo)
target_link_libraries(test_servos PRIVATE pico_stdlib hardware_pwm hardware_clocks)
pico_enable_stdio_uart(test_servos 0)
pico_enable_stdio_usb(test_servos 1)
pico_add_extra_outputs(test_servos)

# Hold all 3 servos at zero/closed position for attaching servo horns
add_executable(zero_servos servo/zero_servos.c servo/servo.c)
target_include_directories(zero_servos PRIVATE ${CMAKE_CURRENT_LIST_DIR}/servo)
target_link_libraries(zero_servos PRIVATE pico_stdlib hardware_pwm hardware_clocks)
pico_enable_stdio_uart(zero_servos 0)
pico_enable_stdio_usb(zero_servos 1)
pico_add_extra_outputs(zero_servos)

# DC motor button test: Button 1 = CCW (motor's POV), Button 2 = CW (motor's POV)
add_executable(test_dc_motor_buttons
    dc_motor/test_dc_motor_buttons.c
    dc_motor/dc_motor.c
)
target_include_directories(test_dc_motor_buttons PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
    ${CMAKE_CURRENT_LIST_DIR}/dc_motor
)
target_link_libraries(test_dc_motor_buttons PRIVATE
    pico_stdlib
    hardware_pwm
    hardware_gpio
    push_button
)
pico_enable_stdio_uart(test_dc_motor_buttons 0)
pico_enable_stdio_usb(test_dc_motor_buttons 1)
pico_add_extra_outputs(test_dc_motor_buttons)

# Aim & shoot calibration test: Potentiometer -> Aim Servo + terminal, Button 1 -> Gate Servo
add_executable(test_aim_shoot
    launcher/test_aim_shoot.c
    servo/servo.c
)
target_include_directories(test_aim_shoot PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
    ${CMAKE_CURRENT_LIST_DIR}/launcher
    ${CMAKE_CURRENT_LIST_DIR}/servo
)
target_link_libraries(test_aim_shoot PRIVATE
    pico_stdlib
    hardware_pwm
    hardware_clocks
    hardware_adc
    potentiometer
    push_button
)
pico_enable_stdio_uart(test_aim_shoot 0)
pico_enable_stdio_usb(test_aim_shoot 1)
pico_add_extra_outputs(test_aim_shoot)

# Aim servo & potentiometer live diagnostic test
add_executable(test_aim_diag
    launcher/test_aim_diag.c
    servo/servo.c
)
target_include_directories(test_aim_diag PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
    ${CMAKE_CURRENT_LIST_DIR}/servo
)
target_link_libraries(test_aim_diag PRIVATE
    pico_stdlib
    hardware_pwm
    hardware_clocks
    hardware_adc
    potentiometer
)
pico_enable_stdio_uart(test_aim_diag 0)
pico_enable_stdio_usb(test_aim_diag 1)
pico_add_extra_outputs(test_aim_diag)

# Motor + Ultrasonic calibration test: Button 1 = Front, Button 2 = Back, prints distance
add_executable(test_motor_ultrasonic
    dc_motor/test_motor_ultrasonic.c
    dc_motor/dc_motor.c
)
target_include_directories(test_motor_ultrasonic PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
    ${CMAKE_CURRENT_LIST_DIR}/dc_motor
)
target_link_libraries(test_motor_ultrasonic PRIVATE
    pico_stdlib
    hardware_pwm
    hardware_gpio
    push_button
    ultrasonic
)
pico_enable_stdio_uart(test_motor_ultrasonic 0)
pico_enable_stdio_usb(test_motor_ultrasonic 1)
pico_add_extra_outputs(test_motor_ultrasonic)

# Standalone reward servo open/close test (GP13, 0 deg closed -> 90 deg open)
add_executable(test_reward_servo reward/test_reward_servo.c)
target_include_directories(test_reward_servo PRIVATE ${CMAKE_CURRENT_LIST_DIR}/reward)
target_link_libraries(test_reward_servo PRIVATE pico_stdlib hardware_pwm)
pico_enable_stdio_uart(test_reward_servo 0)
pico_enable_stdio_usb(test_reward_servo 1)
pico_add_extra_outputs(test_reward_servo)

# Standalone piezo ADC peak monitor (GP27 / ADC1)
add_executable(test_piezo limit_switch/test_piezo.c)
target_link_libraries(test_piezo PRIVATE pico_stdlib hardware_adc)
pico_enable_stdio_uart(test_piezo 0)
pico_enable_stdio_usb(test_piezo 1)
pico_add_extra_outputs(test_piezo)

# Web + Motor + Ultrasonic calibration test
add_executable(test_web_motor_ultrasonic
    dc_motor/test_web_motor_ultrasonic.c
    dc_motor/dc_motor.c
    web_interface/web_server.c
)
target_include_directories(test_web_motor_ultrasonic PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
    ${CMAKE_CURRENT_LIST_DIR}/dc_motor
    ${CMAKE_CURRENT_LIST_DIR}/web_interface
    ${CMAKE_CURRENT_LIST_DIR}/lcd_i2c
    ${CMAKE_CURRENT_LIST_DIR}/ultrasonic
)
target_link_libraries(test_web_motor_ultrasonic PRIVATE
    pico_stdlib
    pico_cyw43_arch_lwip_threadsafe_background
    pico_mbedtls
    hardware_pwm
    hardware_gpio
    hardware_i2c
    lcd_i2c
    ultrasonic
)
pico_enable_stdio_uart(test_web_motor_ultrasonic 0)
pico_enable_stdio_usb(test_web_motor_ultrasonic 1)
pico_add_extra_outputs(test_web_motor_ultrasonic)
