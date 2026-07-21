cmake_minimum_required(VERSION 3.10)
project(lucifer_cli C)

add_executable(lucifer
	LUCIFER.C
	cli.c
)

target_include_directories(lucifer PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

option(ENHANCE "Enable ENHANCE variant of LUCIFER" OFF)
if (ENHANCE)
	target_compile_definitions(lucifer PRIVATE ENHANCE)
endif()

set_property(TARGET lucifer PROPERTY C_STANDARD 90)
