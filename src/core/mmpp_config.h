#pragma once
// mmpp_config.h — Build configuration, version macros, platform detection

// ─────────────────────────────────────────────────────────────
// Version
// ─────────────────────────────────────────────────────────────
#define MMPP_VERSION_MAJOR 3
#define MMPP_VERSION_MINOR 0
#define MMPP_VERSION_PATCH 0

#define MMPP_VERSION_STRING "3.0.0"

#define MMPP_MAKE_VERSION(major, minor, patch) \
    (((major) << 24) | ((minor) << 16) | (patch))

#define MMPP_VERSION MMPP_MAKE_VERSION(MMPP_VERSION_MAJOR, MMPP_VERSION_MINOR, MMPP_VERSION_PATCH)

// ─────────────────────────────────────────────────────────────
// Platform detection
// ─────────────────────────────────────────────────────────────
#ifndef _WIN32
    #error "MemoryModulePP requires Windows"
#endif

#ifdef _WIN64
    #define MMPP_ARCH_X64 1
    #define MMPP_ARCH_X86 0
#else
    #define MMPP_ARCH_X64 0
    #define MMPP_ARCH_X86 1
#endif

// ─────────────────────────────────────────────────────────────
// Compiler detection
// ─────────────────────────────────────────────────────────────
#ifdef _MSC_VER
    #define MMPP_COMPILER_MSVC 1
    #define MMPP_COMPILER_VERSION _MSC_VER
#else
    #define MMPP_COMPILER_MSVC 0
    #define MMPP_COMPILER_VERSION 0
#endif

// ─────────────────────────────────────────────────────────────
// Build configuration macros
// ─────────────────────────────────────────────────────────────

// Force inline for hot-path small functions
#if MMPP_COMPILER_MSVC
    #define MMPP_FORCEINLINE __forceinline
#else
    #define MMPP_FORCEINLINE inline __attribute__((always_inline))
#endif

// Export/import for shared library builds
#ifdef MMPP_BUILD_SHARED
    #ifdef MMPP_EXPORTS
        #define MMPP_API __declspec(dllexport)
    #else
        #define MMPP_API __declspec(dllimport)
    #endif
#else
    #define MMPP_API
#endif

// ─────────────────────────────────────────────────────────────
// Feature flags (compile-time configuration)
// ─────────────────────────────────────────────────────────────

// Enable .NET hook support (always on by default per user decision)
#ifndef MMPP_FEATURE_DOTNET
    #define MMPP_FEATURE_DOTNET 1
#endif

// Enable debug-mode assertions and logging
#ifdef _DEBUG
    #define MMPP_DEBUG 1
#else
    #define MMPP_DEBUG 0
#endif

// ─────────────────────────────────────────────────────────────
// Static assertions for build environment
// ─────────────────────────────────────────────────────────────
static_assert(sizeof(void*) == 4 || sizeof(void*) == 8,
    "MemoryModulePP requires 32-bit or 64-bit platform");

#if __cplusplus < 201703L && (!defined(_MSVC_LANG) || _MSVC_LANG < 201703L)
    #error "MemoryModulePP requires C++17 or later"
#endif
