#pragma once
// detour_engine.h — DetoursHookEngine: Detours API wrapper
//
// Wraps Microsoft Detours transaction API calls and converts
// LONG error codes to MmppStatus via VoidExpected.
//
// This is the concrete implementation of the HookEngine concept.

#include "core/mmpp_internal.h"

namespace mmpp {

// ─────────────────────────────────────────────────────────────
// DetoursHookEngine
//
// Stateless wrapper around the Detours transaction API.
// All methods are noexcept and return VoidExpected.
// ─────────────────────────────────────────────────────────────
struct DetoursHookEngine {
    /// Begin a new Detours transaction.
    [[nodiscard]] auto begin_transaction() noexcept -> VoidExpected;

    /// Register a thread for hook update within the current transaction.
    [[nodiscard]] auto update_thread(HANDLE thread) noexcept -> VoidExpected;

    /// Attach a detour to a target function within the current transaction.
    /// target: pointer to the function pointer to detour (in/out)
    /// detour: pointer to the detour function
    [[nodiscard]] auto attach(PVOID* target, PVOID detour) noexcept -> VoidExpected;

    /// Detach a previously attached detour within the current transaction.
    /// target: pointer to the original function pointer (in/out)
    /// detour: pointer to the detour function
    [[nodiscard]] auto detach(PVOID* target, PVOID detour) noexcept -> VoidExpected;

    /// Commit the current transaction, applying all pending hooks.
    [[nodiscard]] auto commit_transaction() noexcept -> VoidExpected;

    /// Abort the current transaction, discarding all pending hooks.
    [[nodiscard]] auto abort_transaction() noexcept -> VoidExpected;
};

} // namespace mmpp
