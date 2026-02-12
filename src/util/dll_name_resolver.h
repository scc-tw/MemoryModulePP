#pragma once
// dll_name_resolver.h — DLL name and path generation utilities
//
// Ported from Utils.cpp: RtlResolveDllNameUnicodeString
// Generates UNICODE_STRING pairs (BaseDllName + FullDllName) for
// memory-loaded modules, with proper heap allocation and cleanup.
//
// The original code uses raw heap allocation with manual cleanup.
// This port wraps results in RAII guards and returns Expected<T>.

#include "core/mmpp_internal.h"

namespace mmpp {

// ─────────────────────────────────────────────────────────────
// DllNamePair — Holds resolved base and full DLL name strings
//
// Owns the heap-allocated UNICODE_STRING buffers. On destruction,
// frees both buffers from the process heap.
// ─────────────────────────────────────────────────────────────
struct DllNamePair {
    UNICODE_STRING base_dll_name{};
    UNICODE_STRING full_dll_name{};

    DllNamePair() noexcept = default;

    ~DllNamePair() noexcept {
        HANDLE heap = NtCurrentPeb()->ProcessHeap;
        if (base_dll_name.Buffer) {
            RtlFreeHeap(heap, 0, base_dll_name.Buffer);
            base_dll_name.Buffer = nullptr;
        }
        if (full_dll_name.Buffer) {
            RtlFreeHeap(heap, 0, full_dll_name.Buffer);
            full_dll_name.Buffer = nullptr;
        }
    }

    // Move-only
    DllNamePair(DllNamePair&& o) noexcept
        : base_dll_name(o.base_dll_name), full_dll_name(o.full_dll_name) {
        o.base_dll_name = {};
        o.full_dll_name = {};
    }

    DllNamePair& operator=(DllNamePair&& o) noexcept {
        if (this != &o) {
            HANDLE heap = NtCurrentPeb()->ProcessHeap;
            if (base_dll_name.Buffer) RtlFreeHeap(heap, 0, base_dll_name.Buffer);
            if (full_dll_name.Buffer) RtlFreeHeap(heap, 0, full_dll_name.Buffer);

            base_dll_name = o.base_dll_name;
            full_dll_name = o.full_dll_name;
            o.base_dll_name = {};
            o.full_dll_name = {};
        }
        return *this;
    }

    DllNamePair(const DllNamePair&) = delete;
    DllNamePair& operator=(const DllNamePair&) = delete;

    /// Release ownership of the UNICODE_STRING buffers.
    /// After calling this, the DllNamePair destructor will NOT free them.
    void Release() noexcept {
        base_dll_name = {};
        full_dll_name = {};
    }
};

// ─────────────────────────────────────────────────────────────
// resolve_dll_name
//
// Resolves DLL name and full path into UNICODE_STRING pairs.
// If dll_name is null or empty, generates a random hex name.
// If dll_full_name is null or empty, generates a random path prefix.
// Ensures names always end with ".dll" for GetModuleHandle compatibility.
//
// Returns:
//   Expected<DllNamePair> — on success, owns heap-allocated strings
//   NoMemory — heap allocation failure
//   InvalidParameter — name too long (>= 0xFFFF chars)
// ─────────────────────────────────────────────────────────────
[[nodiscard]] auto resolve_dll_name(
    const wchar_t* dll_name,
    const wchar_t* dll_full_name
) noexcept -> Expected<DllNamePair>;

} // namespace mmpp
