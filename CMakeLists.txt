cmake_minimum_required(VERSION 3.13)

include($ENV{PICO_SDK_PATH}/external/pico_sdk_import.cmake)

project(vera_pico C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

pico_sdk_init()

add_executable(vera_pico main.c)

target_link_libraries(vera_pico pico_stdlib)

pico_set_program_name(vera_pico "vera_pico")
pico_set_program_version(vera_pico "0.1")

pico_enable_stdio_usb(vera_pico 1)
pico_enable_stdio_uart(vera_pico 0)

pico_add_extra_outputs(vera_pico)
