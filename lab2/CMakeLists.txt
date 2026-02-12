cmake_minimum_required(VERSION 3.13)

include(pico_sdk_import.cmake)

project(my_ C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

pico_sdk_init()

add_executable(7sb
sev_segment_display_flash.c
)

target_link_libraries(7sb
	pico_stdlib
	)

pico_add_extra_outputs(7sb)
