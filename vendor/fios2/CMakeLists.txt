cmake_minimum_required(VERSION 3.14)

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    if(DEFINED ENV{VITASDK})
        set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "toolchain file")
    else()
        message(FATAL_ERROR "Please define VITASDK to point to your SDK path!")
    endif()
endif()

project(SceLibFios2)
include("${VITASDK}/share/vita.cmake" REQUIRED)

add_custom_target(SceLibFios2 ALL
        COMMAND vita-libs-gen-2 -yml="${CMAKE_CURRENT_SOURCE_DIR}/SceLibFios2.yml" -output="${CMAKE_CURRENT_BINARY_DIR}/stubs" -cmake=false
        COMMAND make -C ${CMAKE_CURRENT_BINARY_DIR}/stubs
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_BINARY_DIR}/stubs/*.a"
                "${CMAKE_CURRENT_SOURCE_DIR}/"
        COMMENT "Building stubs for SceLibFios2"
)

add_custom_target(SceLibFios2Kernel ALL
        COMMAND vita-libs-gen-2 -yml="${CMAKE_CURRENT_SOURCE_DIR}/SceLibFios2Kernel.yml" -output="${CMAKE_CURRENT_BINARY_DIR}/stubs" -cmake=false
        COMMAND make -C ${CMAKE_CURRENT_BINARY_DIR}/stubs
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_BINARY_DIR}/stubs/*.a"
                "${CMAKE_CURRENT_SOURCE_DIR}/"
        COMMENT "Building stubs for SceLibFios2Kernel"
)

#install(DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/stubs/
#        DESTINATION ${CMAKE_CURRENT_SOURCE_DIR}
#        FILES_MATCHING PATTERN "*.a"
#)
