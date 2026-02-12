#pragma once
// memory_search.h — Pattern search in PE module sections
//
// Ported from Utils.cpp: RtlFindMemoryBlockFromModuleSection
// Provides a C++-idiomatic interface using Expected<T> for error handling.
//
// Used internally to locate undocumented ntdll data structures
// (e.g., LdrpModuleBaseAddressIndex, LdrpInvertedFunctionTable)
// by scanning known code patterns in ntdll sections.

#include "core/mmpp_internal.h"

namespace mmpp {

// ─────────────────────────────────────────────────────────────
// SearchContext — state for iterative pattern search
// ─────────────────────────────────────────────────────────────
struct SearchContext {
    // Input: pattern to search for
    const BYTE* search_pattern = nullptr;
    SIZE_T pattern_size = 0;

    // Output: current match position and remaining block size
    BYTE* result = nullptr;
    SIZE_T memory_block_size = 0;
};

// ─────────────────────────────────────────────────────────────
// find_pattern_in_section
//
// Searches for a byte pattern within a named section of a loaded
// PE module. Supports iterative searching: call repeatedly with
// the same SearchContext to find subsequent matches.
//
// On first call, result should be nullptr. The function locates
// the named section and begins the search. On subsequent calls,
// it continues from the last match position.
//
// Returns:
//   ok() — match found, context.result points to match
//   InvalidParameter — null pattern or zero size
//   DllNotFound — section not found or no more matches
//   from_ntstatus(code) — SEH exception during search
// ─────────────────────────────────────────────────────────────
[[nodiscard]] auto find_pattern_in_section(
    HMODULE module_handle,
    const char* section_name,
    SearchContext& ctx
) noexcept -> VoidExpected;

// ─────────────────────────────────────────────────────────────
// Image validation helpers
// ─────────────────────────────────────────────────────────────

/// Validate that a memory buffer contains a valid PE image.
/// On success, returns the computed image size.
/// Checks PE header integrity and optionally verifies checksum.
[[nodiscard]] auto validate_image_buffer(
    PVOID buffer,
    size_t* out_size = nullptr
) noexcept -> VoidExpected;

/// Check if a virtual memory region has the specified access protection.
/// Returns true if the region is accessible with the given protection mask.
[[nodiscard]] auto virtual_access_check(
    LPCVOID buffer,
    size_t size,
    ACCESS_MASK protect
) noexcept -> bool;

// ─────────────────────────────────────────────────────────────
// Convenience access check macros (matching original API)
// ─────────────────────────────────────────────────────────────
inline bool probe_for_read(LPCVOID buffer, size_t size) noexcept {
    return virtual_access_check(buffer, size,
        PAGE_READONLY | PAGE_READWRITE | PAGE_EXECUTE |
        PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE |
        PAGE_EXECUTE_WRITECOPY | PAGE_WRITECOPY);
}

inline bool probe_for_write(LPCVOID buffer, size_t size) noexcept {
    return virtual_access_check(buffer, size,
        PAGE_READWRITE | PAGE_WRITECOPY |
        PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY);
}

inline bool probe_for_execute(LPCVOID buffer, size_t size) noexcept {
    return virtual_access_check(buffer, size,
        PAGE_EXECUTE | PAGE_EXECUTE_READ |
        PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY);
}

#ifndef _WIN64
/// Capture SEH handler table and count from a 32-bit PE image.
/// Returns 0 on success, populates SEHandlerTable and SEHandlerCount.
int capture_image_exception_values(
    PVOID base_address,
    DWORD* seh_handler_table,
    DWORD* seh_handler_count
) noexcept;
#endif

} // namespace mmpp
