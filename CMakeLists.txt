cmake_minimum_required(VERSION 3.20)

# VERSION is the single source of truth for the project version.
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" FIREPLACE_VERSION_RAW)
string(STRIP "${FIREPLACE_VERSION_RAW}" FIREPLACE_VERSION)
if(NOT FIREPLACE_VERSION MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+$")
    message(FATAL_ERROR "VERSION must contain a semantic version of the form X.Y.Z")
endif()

project(terminal-fireplace VERSION ${FIREPLACE_VERSION} LANGUAGES CXX)

option(FIREPLACE_BUILD_TESTS "Build unit tests" OFF)

add_executable(fireplace
    src/main.cpp
    src/app/Application.cpp
    src/terminal/PosixTerminalBackend.cpp
    src/fire/FireEngine.cpp
    src/render/AsciiRenderer.cpp
    src/render/FrameBuffer.cpp
    src/render/PixelRenderer.cpp
    src/render/UnicodeRenderer.cpp
)

target_compile_features(fireplace PRIVATE cxx_std_20)
target_compile_definitions(fireplace PRIVATE FIREPLACE_VERSION_STR="${FIREPLACE_VERSION}")
target_include_directories(fireplace PRIVATE include)

if(APPLE OR UNIX)
    target_compile_definitions(fireplace PRIVATE FIREPLACE_POSIX_TERMINAL=1)
endif()

if(MSVC)
    target_compile_options(fireplace PRIVATE /W4 /permissive-)
else()
    target_compile_options(fireplace PRIVATE -Wall -Wextra -Wpedantic -march=x86-64-v2)
endif()

install(TARGETS fireplace RUNTIME DESTINATION bin)
