cmake_minimum_required(VERSION 3.13)

include(pico_sdk_import.cmake)

project(my_ C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

pico_sdk_init()

add_executable(imu
imu_10.c
)

target_link_libraries(imu
	pico_stdlib
	hardware_adc
	hardware_pwm
	hardware_gpio
	hardware_i2c
	)

pico_add_extra_outputs(imu)
