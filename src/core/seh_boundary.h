#pragma once
// seh_boundary.h — All SEH boundary functions (Layer A)
//
// CRITICAL CONSTRAINT: This file contains __try/__except blocks.
// Functions here MUST NOT have any local variables with non-trivial
// destructors (no std::string, no Expected, no ScopeGuard, no lambdas).
// MSVC enforces this via C2712.
//
// These functions form the boundary between user code (which may throw
// C++ exceptions or trigger SEH exceptions) and the library's internal
// noexcept C++ RAII layer (Layer B).
//
// All functions communicate via NTSTATUS, raw pointers, and POD types.

#ifndef WIN32_NO_STATUS
#define WIN32_NO_STATUS
#include <phnt_windows.h>
#undef WIN32_NO_STATUS
#include <ntstatus.h>
#endif

#include <phnt.h>

// Forward declarations for types used in boundary functions.
// These are POD/function-pointer types, safe in __try scope.
typedef BOOL(WINAPI* PLDR_INIT_ROUTINE)(HINSTANCE, DWORD, PVOID);
typedef HMODULE(*MMPP_LOAD_LIBRARY_FN)(LPCSTR name, PVOID context);

// Forward declaration: the internal load function called from the
// outermost SEH boundary. Defined in loader/ (Phase 5).
NTSTATUS load_dll_internal_extract(
    HMODULE* phModule,
    const void* buffer,
    SIZE_T size,
    const void* params
) noexcept;

namespace mmpp {

// ─────────────────────────────────────────────────────────────
// rollback_exception_filter
//
// Exception filter for rollback operations. Distinguishes between
// recoverable errors (swallow and continue) and unrecoverable
// corruption (fast-fail / terminate).
// ─────────────────────────────────────────────────────────────
inline LONG rollback_exception_filter(PEXCEPTION_POINTERS info) noexcept {
    switch (info->ExceptionRecord->ExceptionCode) {
    case STATUS_HEAP_CORRUPTION:
    case STATUS_STACK_BUFFER_OVERRUN:
        // Unrecoverable corruption — terminate immediately
        __fastfail(FAST_FAIL_CORRUPT_LIST_ENTRY);
        return EXCEPTION_CONTINUE_SEARCH; // unreachable, satisfies compiler
    default:
        // Recoverable — swallow the exception and continue rollback
        return EXCEPTION_EXECUTE_HANDLER;
    }
}

// ─────────────────────────────────────────────────────────────
// seh_invoke_dll_main
//
// Invokes a DLL's entry point (DllMain) within a SEH boundary.
// Catches any SEH/C++ exception from user code and converts to NTSTATUS.
// ─────────────────────────────────────────────────────────────
inline NTSTATUS seh_invoke_dll_main(
    PLDR_INIT_ROUTINE fn,
    PVOID base,
    DWORD reason,
    PVOID reserved
) noexcept {
    __try {
        BOOL ok = fn(reinterpret_cast<HINSTANCE>(base), reason, reserved);
        return ok ? STATUS_SUCCESS : STATUS_DLL_INIT_FAILED;
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        return static_cast<NTSTATUS>(GetExceptionCode());
    }
}

// ─────────────────────────────────────────────────────────────
// seh_invoke_tls_callback
//
// Invokes a single TLS callback within a SEH boundary.
// ─────────────────────────────────────────────────────────────
inline NTSTATUS seh_invoke_tls_callback(
    PIMAGE_TLS_CALLBACK fn,
    PVOID base,
    DWORD reason
) noexcept {
    __try {
        fn(base, reason, nullptr);
        return STATUS_SUCCESS;
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        return static_cast<NTSTATUS>(GetExceptionCode());
    }
}

// ─────────────────────────────────────────────────────────────
// seh_invoke_import_resolver
//
// Invokes a user-supplied import resolver callback within a SEH boundary.
// ─────────────────────────────────────────────────────────────
inline NTSTATUS seh_invoke_import_resolver(
    MMPP_LOAD_LIBRARY_FN fn,
    LPCSTR name,
    PVOID ctx,
    HMODULE* out
) noexcept {
    __try {
        *out = fn(name, ctx);
        return *out ? STATUS_SUCCESS : STATUS_DLL_NOT_FOUND;
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        *out = nullptr;
        return static_cast<NTSTATUS>(GetExceptionCode());
    }
}

// ─────────────────────────────────────────────────────────────
// seh_load_library_boundary
//
// Outermost SEH boundary for the public API. Wraps the entire
// internal load pipeline. Any unhandled exception from internal
// code (which should not happen since Layer B is noexcept) is
// caught here as a last resort.
//
// Note: phModule and params are POD pointers — no C++ destructors.
// ─────────────────────────────────────────────────────────────
inline NTSTATUS seh_load_library_boundary(
    HMODULE* phModule,
    const void* buffer,
    SIZE_T size,
    const void* params
) noexcept {
    __try {
        return load_dll_internal_extract(phModule, buffer, size, params);
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        return static_cast<NTSTATUS>(GetExceptionCode());
    }
}

// ─────────────────────────────────────────────────────────────
// seh_rollback_virtual_free
//
// Best-effort SEH-wrapped VirtualFree for rollback actions.
// Catches and swallows recoverable exceptions; fast-fails on
// heap corruption.
// ─────────────────────────────────────────────────────────────
inline void seh_rollback_virtual_free(PVOID base) noexcept {
    __try {
        if (base) {
            VirtualFree(base, 0, MEM_RELEASE);
        }
    }
    __except (rollback_exception_filter(GetExceptionInformation())) {
        // Logged. Continue remaining rollback actions.
    }
}

} // namespace mmpp
