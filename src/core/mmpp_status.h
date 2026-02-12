#pragma once
// mmpp_status.h — Error model: MmppStatus enum, Expected<T> aliases, TRY macros
//
// All internal mmpp code returns Expected<T> or VoidExpected.
// MmppStatus wraps NTSTATUS values with type safety.

#ifndef WIN32_NO_STATUS
#define WIN32_NO_STATUS
#include <phnt_windows.h>
#undef WIN32_NO_STATUS
#include <ntstatus.h>
#endif

#include <phnt.h>
#include <tl/expected.hpp>

namespace mmpp {

// ─────────────────────────────────────────────────────────────
// MmppStatus — typed wrapper around NTSTATUS
// ─────────────────────────────────────────────────────────────
enum class MmppStatus : NTSTATUS {
    // Standard NTSTATUS codes
    Success              = STATUS_SUCCESS,
    NoMemory             = STATUS_NO_MEMORY,
    InvalidImage         = STATUS_INVALID_IMAGE_FORMAT,
    AccessViolation      = STATUS_ACCESS_VIOLATION,
    DllInitFailed        = STATUS_DLL_INIT_FAILED,
    InvalidParameter     = STATUS_INVALID_PARAMETER,
    DllNotFound          = STATUS_DLL_NOT_FOUND,
    EntryPointNotFound   = STATUS_ENTRYPOINT_NOT_FOUND,

    // Project-specific codes (customer range 0x2nnnnnnn)
    TlsPartialAlloc      = 0x20000001L,
    HookAttachFailed      = 0x20000002L,
    VersionUnsupported    = 0x20000003L,
    RefcountUnderflow     = 0x20000004L,
    TransactionFull       = 0x20000005L,
    NotInitialized        = 0x20000006L,
    RelocationOob         = 0x20000007L,
};

// ─────────────────────────────────────────────────────────────
// Expected aliases
// ─────────────────────────────────────────────────────────────
template <typename T>
using Expected = tl::expected<T, MmppStatus>;

using VoidExpected = tl::expected<void, MmppStatus>;

// ─────────────────────────────────────────────────────────────
// Conversion helpers
// ─────────────────────────────────────────────────────────────

/// Convert MmppStatus back to raw NTSTATUS for public API boundary.
constexpr NTSTATUS to_ntstatus(MmppStatus s) noexcept {
    return static_cast<NTSTATUS>(s);
}

/// Convert raw NTSTATUS to MmppStatus (unchecked cast).
constexpr MmppStatus from_ntstatus(NTSTATUS s) noexcept {
    return static_cast<MmppStatus>(s);
}

/// Create an unexpected result from a status code.
inline auto make_unexpected(MmppStatus s) noexcept {
    return tl::unexpected<MmppStatus>(s);
}

// ─────────────────────────────────────────────────────────────
// TRY macros — MSVC-compatible (no GCC statement expressions)
//
// MMPP_TRY(var, expr):
//   Evaluates expr (must return Expected<T>). If error, propagates.
//   Otherwise, binds the value to `var`.
//
// MMPP_TRY_VOID(expr):
//   Evaluates expr (must return VoidExpected). If error, propagates.
// ─────────────────────────────────────────────────────────────

#define MMPP_TRY(var, expr)                                          \
    auto var##_result_ = (expr);                                     \
    if (!var##_result_) return tl::unexpected(var##_result_.error()); \
    auto var = std::move(*var##_result_)

#define MMPP_TRY_VOID(expr)                                          \
    do {                                                             \
        auto _mmpp_try_r_ = (expr);                                  \
        if (!_mmpp_try_r_) return tl::unexpected(_mmpp_try_r_.error()); \
    } while (false)

} // namespace mmpp
