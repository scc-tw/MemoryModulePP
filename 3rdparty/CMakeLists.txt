# 3rdparty/CMakeLists.txt — Third-party dependency targets
#
# Provides:
#   tl::expected  (INTERFACE)  — Error handling via tl::expected<T, E>
#   phnt          (INTERFACE)  — Process Hacker NT headers
#   detours       (STATIC)     — Microsoft Detours hooking library

# ─────────────────────────────────────────────────────────────
# tl::expected (header-only)
# Include path: <tl/expected.hpp>
# The header lives at tl-expected/include/expected.hpp, so we
# create a wrapper include structure via an INTERFACE target.
# ─────────────────────────────────────────────────────────────
add_library(tl-expected INTERFACE)
add_library(tl::expected ALIAS tl-expected)

# The actual header is at tl-expected/include/expected.hpp.
# We need #include <tl/expected.hpp> to work. Create a wrapper
# path: set include dir to this directory, and provide tl/ subfolder
# with a forwarding header (created by cmake at configure time).
set(_tl_wrapper_dir "${CMAKE_CURRENT_BINARY_DIR}/tl-expected-wrapper/tl")
file(MAKE_DIRECTORY "${_tl_wrapper_dir}")
file(WRITE "${_tl_wrapper_dir}/expected.hpp"
    "#pragma once\n#include \"${CMAKE_CURRENT_SOURCE_DIR}/tl-expected/include/expected.hpp\"\n"
)
target_include_directories(tl-expected INTERFACE
    "${CMAKE_CURRENT_BINARY_DIR}/tl-expected-wrapper"
)

# ─────────────────────────────────────────────────────────────
# phnt (header-only)
# Include path: <phnt_windows.h>, <phnt.h>
# ─────────────────────────────────────────────────────────────
add_library(phnt INTERFACE)
target_include_directories(phnt INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/phnt/include"
)
# phnt requires WIN32_NO_STATUS to be defined before including
# phnt_windows.h, then undefined and ntstatus.h included.
# This is handled by consuming code, not by the target itself.

# ─────────────────────────────────────────────────────────────
# Detours (static library)
# Microsoft Detours 4.x — built from source files in Detours/
# ─────────────────────────────────────────────────────────────
set(DETOURS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Detours")

add_library(detours STATIC
    "${DETOURS_DIR}/detours.cpp"
    "${DETOURS_DIR}/disasm.cpp"
    "${DETOURS_DIR}/creatwth.cpp"
    "${DETOURS_DIR}/modules.cpp"
    "${DETOURS_DIR}/uimports.cpp"
    "${DETOURS_DIR}/image.cpp"
    "${DETOURS_DIR}/disolx86.cpp"
    "${DETOURS_DIR}/disolx64.cpp"
    "${DETOURS_DIR}/disolia64.cpp"
    "${DETOURS_DIR}/disolarm.cpp"
    "${DETOURS_DIR}/disolarm64.cpp"
)

target_include_directories(detours PUBLIC
    "${DETOURS_DIR}"
)

target_compile_definitions(detours PRIVATE
    WIN32_LEAN_AND_MEAN
    DETOURS_INTERNAL
)

# Detours compiles as C++
set_target_properties(detours PROPERTIES
    LINKER_LANGUAGE CXX
)

if(MSVC)
    target_compile_options(detours PRIVATE
        /W3
        /wd4100   # unreferenced formal parameter
        /wd4201   # nonstandard extension: nameless struct/union
        /wd4244   # conversion, possible loss of data
        /wd4456   # declaration hides previous local
        /wd4457   # declaration hides function parameter
        /wd4459   # declaration hides global
        /wd4706   # assignment within conditional expression
        /wd4740   # flow in or out of inline asm code suppresses global optimization
    )
endif()
