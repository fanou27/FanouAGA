# fa_pont - pont USB <-> série pour la THEA1200 (Raspberry Pi Pico 2)
# (c) 2026 ALONSO Stéphane [Fanou] - licence MIT
cmake_minimum_required(VERSION 3.13)
set(PICO_BOARD pico2 CACHE STRING "carte")
include(pico_sdk_import.cmake)
project(fa_pont C CXX ASM)
set(CMAKE_C_STANDARD 11)
pico_sdk_init()

add_executable(fa_pont fa_pont.c usb_descriptors.c)
target_include_directories(fa_pont PRIVATE ${CMAKE_CURRENT_LIST_DIR})
target_link_libraries(fa_pont PRIVATE pico_stdlib pico_unique_id tinyusb_device hardware_uart)
pico_add_extra_outputs(fa_pont)
