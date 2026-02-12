# src/hooks/CMakeLists.txt — STATIC library: mmpp_hooks
#
# Hook engine abstraction layer:
#   - HookEngine variant type (currently only DetoursHookEngine)
#   - DetourTransactionGuard for RAII transaction management
#   - Free function dispatch via std::visit

add_library(mmpp_hooks STATIC
    detour_engine.cpp
)

target_include_directories(mmpp_hooks PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
)

target_link_libraries(mmpp_hooks
    PUBLIC mmpp_core
    PRIVATE detours
)

mmpp_apply_common_settings(mmpp_hooks)
