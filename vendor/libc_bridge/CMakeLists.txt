cmake_minimum_required(VERSION 3.14)

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    if(DEFINED ENV{VITASDK})
        set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "toolchain file")
    else()
        message(FATAL_ERROR "Please define VITASDK to point to your SDK path!")
    endif()
endif()

project(SceLibcBridge C)
include("${VITASDK}/share/vita.cmake" REQUIRED)

set(LIBC_BRIDGE_LIB_DIR "${CMAKE_CURRENT_BINARY_DIR}/lib")
file(MAKE_DIRECTORY "${LIBC_BRIDGE_LIB_DIR}")

add_custom_target(SceLibcBridge_gen ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/stubs"
    COMMAND vita-libs-gen-2 -yml="${CMAKE_CURRENT_SOURCE_DIR}/nids.yml" -output="${CMAKE_CURRENT_BINARY_DIR}/stubs" -cmake=false
    COMMAND make -C "${CMAKE_CURRENT_BINARY_DIR}/stubs"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_BINARY_DIR}/stubs/libSceLibcBridge_stub.a"
        "${LIBC_BRIDGE_LIB_DIR}/libSceLibcBridge_stub.a"
    COMMENT "Building stubs for SceLibcBridge"
)

add_library(libc_bridge_stubs INTERFACE)
add_dependencies(libc_bridge_stubs SceLibcBridge_gen)
target_include_directories(libc_bridge_stubs BEFORE INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_directories(libc_bridge_stubs BEFORE INTERFACE "${LIBC_BRIDGE_LIB_DIR}")
target_link_libraries(libc_bridge_stubs INTERFACE SceLibcBridge_stub)
