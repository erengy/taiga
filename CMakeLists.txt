cmake_minimum_required(VERSION 3.25)

project(Taiga
	DESCRIPTION "The desktop tiger"
	HOMEPAGE_URL "https://taiga.moe/"
	LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

list(APPEND CMAKE_MODULE_PATH ${CMAKE_SOURCE_DIR}/cmake)

if (NOT CMAKE_RUNTIME_OUTPUT_DIRECTORY)
	set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin)
endif()

option(TAIGA_ENABLE_TESTS "Build tests" ON)
option(TAIGA_PORTABLE "Portable mode" ON)

include(CompileCommands)
include(StandardLibrary)
include(TaigaConfig)

add_subdirectory(deps)
add_subdirectory(src)

if (TAIGA_ENABLE_TESTS)
	enable_testing()
	add_subdirectory(tests)
endif()
