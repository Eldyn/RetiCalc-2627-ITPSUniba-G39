cmake_minimum_required(VERSION 3.20)

project(RetiCalc
    VERSION 0.1.0
    DESCRIPTION "RetiCalc"
    LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(RETICALC_WERROR "Treat compiler warnings as errors" OFF)

include(GNUInstallDirs)

function(reticalc_add_executable target)
    add_executable(${target} ${ARGN})
    target_compile_definitions(${target} PRIVATE RETICALC_VERSION="${PROJECT_VERSION}")

    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    if(RETICALC_WERROR)
        if(MSVC)
            target_compile_options(${target} PRIVATE /WX)
        else()
            target_compile_options(${target} PRIVATE -Werror)
        endif()
    endif()

    install(TARGETS ${target} RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endfunction()

reticalc_add_executable(reticalc-tcp src/TCP/main.c)
reticalc_add_executable(reticalc-udp src/UDP/main.c)
