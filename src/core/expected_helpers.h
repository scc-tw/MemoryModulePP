#pragma once
// expected_helpers.h — Additional helpers for monadic composition
//
// tl::expected already provides and_then, map, or_else, map_error.
// This file adds utility functions for combining multiple VoidExpected
// results and other convenience patterns.

#include "mmpp_status.h"

namespace mmpp {

// ─────────────────────────────────────────────────────────────
// combine_void — Evaluate multiple VoidExpected-returning callables
// in sequence. Short-circuits on first error.
// ─────────────────────────────────────────────────────────────

/// Evaluate a single VoidExpected-returning callable.
template <typename F>
[[nodiscard]] inline auto combine_void(F&& f) noexcept -> VoidExpected {
    return f();
}

/// Evaluate multiple VoidExpected-returning callables in sequence.
/// Returns the first error encountered, or success if all succeed.
template <typename F, typename... Fs>
[[nodiscard]] inline auto combine_void(F&& f, Fs&&... rest) noexcept -> VoidExpected {
    auto result = f();
    if (!result) {
        return result;
    }
    return combine_void(std::forward<Fs>(rest)...);
}

// ─────────────────────────────────────────────────────────────
// ok() — Create a successful VoidExpected
// ─────────────────────────────────────────────────────────────

/// Create a successful VoidExpected.
inline auto ok() noexcept -> VoidExpected {
    return {};
}

/// Create a successful Expected<T> from a value.
template <typename T>
[[nodiscard]] inline auto ok(T&& value) noexcept -> Expected<std::decay_t<T>> {
    return Expected<std::decay_t<T>>(std::forward<T>(value));
}

// ─────────────────────────────────────────────────────────────
// fail() — Create a failed Expected from MmppStatus
// ─────────────────────────────────────────────────────────────

/// Create an unexpected VoidExpected with the given status.
[[nodiscard]] inline auto fail(MmppStatus s) noexcept -> VoidExpected {
    return tl::unexpected<MmppStatus>(s);
}

/// Create an unexpected Expected<T> with the given status.
template <typename T>
[[nodiscard]] inline auto fail(MmppStatus s) noexcept -> Expected<T> {
    return tl::unexpected<MmppStatus>(s);
}

// ─────────────────────────────────────────────────────────────
// ntstatus_to_expected — Convert NTSTATUS to VoidExpected
// ─────────────────────────────────────────────────────────────

/// Convert a raw NTSTATUS to VoidExpected.
/// NT_SUCCESS(status) -> ok(), otherwise -> fail(from_ntstatus(status))
[[nodiscard]] inline auto ntstatus_to_expected(NTSTATUS status) noexcept -> VoidExpected {
    if (NT_SUCCESS(status)) {
        return ok();
    }
    return fail(from_ntstatus(status));
}

/// Convert a raw NTSTATUS to Expected<T>, using a value on success.
template <typename T>
[[nodiscard]] inline auto ntstatus_to_expected(NTSTATUS status, T&& value) noexcept -> Expected<std::decay_t<T>> {
    if (NT_SUCCESS(status)) {
        return ok(std::forward<T>(value));
    }
    return fail<std::decay_t<T>>(from_ntstatus(status));
}

} // namespace mmpp
