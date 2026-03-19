cmake_minimum_required(VERSION 3.5)

project(rv_plugins)

list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/lib/cmake-modules")

if(UNIX)
	set(CMAKE_CXX_FLAGS "-m32 -std=c++11")
	set(CMAKE_C_FLAGS "-m32")
	set_property(GLOBAL PROPERTY FIND_LIBRARY_USE_LIB64_PATHS OFF)
endif()

if(WIN32)
	set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_DEBUG   "${CMAKE_SOURCE_DIR}/test/plugins")
	set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_RELEASE "${CMAKE_SOURCE_DIR}/test/plugins")
endif()

add_definitions(-D_CRT_SECURE_NO_WARNINGS)

set(CMAKE_BINARY_DIR       ${CMAKE_SOURCE_DIR}/test/plugins)
set(EXECUTABLE_OUTPUT_PATH ${CMAKE_BINARY_DIR})
set(LIBRARY_OUTPUT_PATH    ${CMAKE_BINARY_DIR})

# ── SA:MP Plugin SDK ──────────────────────────────────────────────────────────
set(SDK_DIR "${PROJECT_SOURCE_DIR}/lib/samp-plugin-sdk")

include(AMXConfig)
include(AddSAMPPlugin)

include_directories(
	${SDK_DIR}
	${SDK_DIR}/amx
)

# ── python-bridge target ──────────────────────────────────────────────────────
add_samp_plugin(python-bridge
	src/main.cpp
	src/common.hpp
	src/natives.hpp
	src/natives.cpp
	src/impl.hpp
	src/impl.cpp
	src/bridge.hpp
	src/bridge.cpp
)

# Winsock — built-in MinGW, no install needed
if(WIN32)
	target_link_libraries(python-bridge ws2_32)
endif()
