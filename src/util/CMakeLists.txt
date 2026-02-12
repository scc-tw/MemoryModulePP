# src/util/CMakeLists.txt — STATIC library: mmpp_util
#
# Utility functions ported from the original Utils.cpp:
#   - Pattern search in PE sections (memory_search)
#   - DLL name/path generation (dll_name_resolver)
#   - Windows version checking (version_helpers)

add_library(mmpp_util STATIC
    memory_search.cpp
    dll_name_resolver.cpp
    version_helpers.cpp
)

target_include_directories(mmpp_util PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
)

target_link_libraries(mmpp_util PUBLIC
    mmpp_core
)

mmpp_apply_common_settings(mmpp_util)
