# mmpp_common.cmake — Shared compile settings for all mmpp targets
#
# Usage: mmpp_apply_common_settings(<target>)
# Applies /EHa, UNICODE definitions, warning settings, and common
# include directories to the given target.

function(mmpp_apply_common_settings TARGET_NAME)
    # Determine linkage type for property propagation
    get_target_property(_target_type ${TARGET_NAME} TYPE)

    if(_target_type STREQUAL "INTERFACE_LIBRARY")
        set(_scope INTERFACE)
    else()
        set(_scope PUBLIC)
    endif()

    # --- Compile definitions ---
    target_compile_definitions(${TARGET_NAME} ${_scope}
        UNICODE
        _UNICODE
        WIN32_LEAN_AND_MEAN
        NOMINMAX
    )

    # --- MSVC-specific flags ---
    if(MSVC)
        # /EHa: Enable SEH as C++ exceptions (required for Layer A/B architecture)
        # Remove default /EHsc if present and replace with /EHa
        if(NOT _target_type STREQUAL "INTERFACE_LIBRARY")
            # For non-interface targets, set compile options directly
            target_compile_options(${TARGET_NAME} PRIVATE
                /EHa        # Async exception handling (SEH as C++ exceptions)
                /W4         # High warning level
                /wd4324     # structure was padded due to alignment specifier
                /wd4201     # nonstandard extension: nameless struct/union
            )

            # Strip /EHsc from default flags if present
            string(REPLACE "/EHsc" "" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
            set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}" PARENT_SCOPE)
        endif()
    endif()
endfunction()
