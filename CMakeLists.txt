cmake_minimum_required(VERSION 3.20)
project(terminal-fireplace VERSION 0.1.0 LANGUAGES CXX)

option(FIREPLACE_BUILD_TESTS "Build unit tests" OFF)

add_executable(fireplace
    src/main.cpp
    src/app/Application.cpp
    src/terminal/PosixTerminalBackend.cpp
    src/fire/FireEngine.cpp
    src/render/AsciiRenderer.cpp
)

target_compile_features(fireplace PRIVATE cxx_std_20)
target_include_directories(fireplace PRIVATE include)

if(APPLE OR UNIX)
    target_compile_definitions(fireplace PRIVATE FIREPLACE_POSIX_TERMINAL=1)
endif()

if(MSVC)
    target_compile_options(fireplace PRIVATE /W4 /permissive-)
else()
    target_compile_options(fireplace PRIVATE -Wall -Wextra -Wpedantic)
endif()

install(TARGETS fireplace RUNTIME DESTINATION bin)
