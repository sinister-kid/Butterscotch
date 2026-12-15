cmake_minimum_required(VERSION 3.14)

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    if(DEFINED ENV{VITASDK})
        set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "toolchain file")
    else()
        message(FATAL_ERROR "Please define VITASDK to point to your SDK path!")
    endif()
endif()

project(SceLibFios2 C)
include("${VITASDK}/share/vita.cmake" REQUIRED)

set(FIOS2_LIB_DIR "${CMAKE_CURRENT_BINARY_DIR}/lib")
file(MAKE_DIRECTORY "${FIOS2_LIB_DIR}")

# 1. Stub Userland (SceLibFios2) en su propia carpeta temporal
add_custom_target(SceLibFios2_gen ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/stubs_user"
    COMMAND vita-libs-gen-2 -yml="${CMAKE_CURRENT_SOURCE_DIR}/SceLibFios2.yml" -output="${CMAKE_CURRENT_BINARY_DIR}/stubs_user" -cmake=false
    COMMAND make -C "${CMAKE_CURRENT_BINARY_DIR}/stubs_user"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_BINARY_DIR}/stubs_user/libSceLibFios2_stub.a"
        "${FIOS2_LIB_DIR}/libSceLibFios2_stub.a"
    COMMENT "Building stubs for SceLibFios2"
)

# 2. Stub Kernel (SceLibFios2Kernel) en su propia carpeta temporal
add_custom_target(SceLibFios2Kernel_gen ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/stubs_kernel"
    COMMAND vita-libs-gen-2 -yml="${CMAKE_CURRENT_SOURCE_DIR}/SceLibFios2Kernel.yml" -output="${CMAKE_CURRENT_BINARY_DIR}/stubs_kernel" -cmake=false
    COMMAND make -C "${CMAKE_CURRENT_BINARY_DIR}/stubs_kernel"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_BINARY_DIR}/stubs_kernel/libSceLibFios2Kernel_stub.a"
        "${FIOS2_LIB_DIR}/libSceLibFios2Kernel_stub.a"
    COMMENT "Building stubs for SceLibFios2Kernel"
)

# 3. Target INTERFACE para el proyecto principal (prioriza FIOS2_LIB_DIR por encima de VitaSDK)
add_library(fios2_stubs INTERFACE)
add_dependencies(fios2_stubs SceLibFios2_gen SceLibFios2Kernel_gen)
target_include_directories(fios2_stubs BEFORE INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_directories(fios2_stubs BEFORE INTERFACE "${FIOS2_LIB_DIR}")
target_link_libraries(fios2_stubs INTERFACE SceLibFios2_stub SceLibFios2Kernel_stub)
