# src/core/CMakeLists.txt — INTERFACE library: mmpp_core
#
# Header-only library providing fundamental types:
#   MmppStatus, Expected<T>, UniqueResource, ScopeGuard,
#   SEH boundary functions, build config.

add_library(mmpp_core INTERFACE)

target_include_directories(mmpp_core INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/.."
)

target_link_libraries(mmpp_core INTERFACE
    tl::expected
    phnt
)

# Apply common settings (UNICODE, etc.)
mmpp_apply_common_settings(mmpp_core)

# ntdll link for NTSTATUS-related functions
target_link_libraries(mmpp_core INTERFACE ntdll)
