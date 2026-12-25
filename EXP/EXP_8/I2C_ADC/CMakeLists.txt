cmake_minimum_required(VERSION 3.22)
project(I2C_ADC LANGUAGES C ASM)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(PLATFORM_DIR "${CMAKE_CURRENT_SOURCE_DIR}/stm32f1-spl-platform")
if(NOT EXISTS "${PLATFORM_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "Initialize the platform: git submodule update --init --recursive")
endif()
add_subdirectory("${PLATFORM_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/platform")

add_executable(${PROJECT_NAME}
    core/src/main.c
    core/src/i2c.c
    core/src/pcf8591.c
    core/src/control.c
    core/src/board.c
    core/src/stm32f10x_it.c
)
target_include_directories(${PROJECT_NAME} PRIVATE core/inc)
stm32f1_configure_target(${PROJECT_NAME}
    MCU STM32F103RCT6
    CLOCK HSE8_72
)
