// detour_engine.cpp — DetoursHookEngine implementation
//
// Wraps Microsoft Detours API calls. Converts LONG return codes
// to MmppStatus-based VoidExpected results.
//
// Error mapping:
//   NO_ERROR (0)                -> Success
//   ERROR_INVALID_BLOCK         -> HookAttachFailed
//   ERROR_INVALID_HANDLE        -> InvalidParameter
//   ERROR_INVALID_OPERATION     -> NotInitialized
//   ERROR_NOT_ENOUGH_MEMORY     -> NoMemory
//   Other                       -> HookAttachFailed (generic)

#include "hook_engine.h"

// Detours header — only included in this translation unit
// to keep it as a PRIVATE dependency
#include <detours.h>

namespace mmpp {

namespace detail {

/// Convert a Detours LONG error code to VoidExpected.
static auto detours_result_to_expected(LONG result) noexcept -> VoidExpected {
    if (result == NO_ERROR) {
        return ok();
    }

    switch (result) {
    case ERROR_INVALID_HANDLE:
        return fail(MmppStatus::InvalidParameter);
    case ERROR_INVALID_OPERATION:
        return fail(MmppStatus::NotInitialized);
    case ERROR_NOT_ENOUGH_MEMORY:
        return fail(MmppStatus::NoMemory);
    case ERROR_INVALID_BLOCK:
    default:
        return fail(MmppStatus::HookAttachFailed);
    }
}

} // namespace detail

// ─────────────────────────────────────────────────────────────
// DetoursHookEngine method implementations
// ─────────────────────────────────────────────────────────────

auto DetoursHookEngine::begin_transaction() noexcept -> VoidExpected {
    return detail::detours_result_to_expected(DetourTransactionBegin());
}

auto DetoursHookEngine::update_thread(HANDLE thread) noexcept -> VoidExpected {
    return detail::detours_result_to_expected(DetourUpdateThread(thread));
}

auto DetoursHookEngine::attach(PVOID* target, PVOID detour) noexcept -> VoidExpected {
    if (!target || !detour) {
        return fail(MmppStatus::InvalidParameter);
    }
    return detail::detours_result_to_expected(DetourAttach(target, detour));
}

auto DetoursHookEngine::detach(PVOID* target, PVOID detour) noexcept -> VoidExpected {
    if (!target || !detour) {
        return fail(MmppStatus::InvalidParameter);
    }
    return detail::detours_result_to_expected(DetourDetach(target, detour));
}

auto DetoursHookEngine::commit_transaction() noexcept -> VoidExpected {
    return detail::detours_result_to_expected(DetourTransactionCommit());
}

auto DetoursHookEngine::abort_transaction() noexcept -> VoidExpected {
    return detail::detours_result_to_expected(DetourTransactionAbort());
}

} // namespace mmpp
