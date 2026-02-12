#pragma once
// hook_engine.h — Hook engine abstraction layer
//
// Defines the HookEngine concept (documented as C++17 static_assert interface),
// concrete DetoursHookEngine, variant-based dispatch, and RAII transaction guard.
//
// The HookEngine is used internally to install/remove API hooks (e.g., for
// TLS support, .NET hook layer). By abstracting it behind a variant, we can:
//   - Test with a mock hook engine
//   - Potentially swap Detours for another framework
//   - Keep Detours as a PRIVATE dependency of mmpp_hooks

#include "core/mmpp_internal.h"
#include <variant>
#include <type_traits>

namespace mmpp {

// Forward declaration — implementation in detour_engine.h/.cpp
struct DetoursHookEngine;

// ─────────────────────────────────────────────────────────────
// HookEngine Concept (C++17 documentation)
//
// Any HookEngine implementation must provide these methods:
//
//   auto begin_transaction() noexcept -> VoidExpected;
//   auto update_thread(HANDLE thread) noexcept -> VoidExpected;
//   auto attach(PVOID* target, PVOID detour) noexcept -> VoidExpected;
//   auto detach(PVOID* target, PVOID detour) noexcept -> VoidExpected;
//   auto commit_transaction() noexcept -> VoidExpected;
//   auto abort_transaction() noexcept -> VoidExpected;
//
// C++20 would express this as a concept:
//   template <typename T>
//   concept HookEngine = requires(T& e, PVOID* t, PVOID d, HANDLE h) {
//       { e.begin_transaction() } -> std::same_as<VoidExpected>;
//       { e.update_thread(h) } -> std::same_as<VoidExpected>;
//       { e.attach(t, d) } -> std::same_as<VoidExpected>;
//       { e.detach(t, d) } -> std::same_as<VoidExpected>;
//       { e.commit_transaction() } -> std::same_as<VoidExpected>;
//       { e.abort_transaction() } -> std::same_as<VoidExpected>;
//   };
// ─────────────────────────────────────────────────────────────

// C++17 static_assert validation (applied in detour_engine.h)
template <typename T, typename = void>
struct is_hook_engine : std::false_type {};

template <typename T>
struct is_hook_engine<T, std::void_t<
    decltype(std::declval<T&>().begin_transaction()),
    decltype(std::declval<T&>().update_thread(std::declval<HANDLE>())),
    decltype(std::declval<T&>().attach(std::declval<PVOID*>(), std::declval<PVOID>())),
    decltype(std::declval<T&>().detach(std::declval<PVOID*>(), std::declval<PVOID>())),
    decltype(std::declval<T&>().commit_transaction()),
    decltype(std::declval<T&>().abort_transaction())
>> : std::true_type {};

template <typename T>
inline constexpr bool is_hook_engine_v = is_hook_engine<T>::value;

// ─────────────────────────────────────────────────────────────
// HookEngine — variant-based type-erased hook engine
// ─────────────────────────────────────────────────────────────
using HookEngine = std::variant<DetoursHookEngine>;

// ─────────────────────────────────────────────────────────────
// Free function dispatch — forwards to the active variant
// ─────────────────────────────────────────────────────────────

[[nodiscard]] inline auto hook_begin_transaction(HookEngine& engine) noexcept -> VoidExpected {
    return std::visit([](auto& e) { return e.begin_transaction(); }, engine);
}

[[nodiscard]] inline auto hook_update_thread(HookEngine& engine, HANDLE thread) noexcept -> VoidExpected {
    return std::visit([thread](auto& e) { return e.update_thread(thread); }, engine);
}

[[nodiscard]] inline auto hook_attach(HookEngine& engine, PVOID* target, PVOID detour) noexcept -> VoidExpected {
    return std::visit([target, detour](auto& e) { return e.attach(target, detour); }, engine);
}

[[nodiscard]] inline auto hook_detach(HookEngine& engine, PVOID* target, PVOID detour) noexcept -> VoidExpected {
    return std::visit([target, detour](auto& e) { return e.detach(target, detour); }, engine);
}

[[nodiscard]] inline auto hook_commit_transaction(HookEngine& engine) noexcept -> VoidExpected {
    return std::visit([](auto& e) { return e.commit_transaction(); }, engine);
}

[[nodiscard]] inline auto hook_abort_transaction(HookEngine& engine) noexcept -> VoidExpected {
    return std::visit([](auto& e) { return e.abort_transaction(); }, engine);
}

// ─────────────────────────────────────────────────────────────
// DetourTransactionGuard — RAII wrapper for hook transactions
//
// Begins a transaction on construction. If not explicitly committed
// via Commit(), aborts the transaction on destruction.
//
// Template parameter Engine must satisfy the HookEngine concept.
// ─────────────────────────────────────────────────────────────
template <typename Engine>
class [[nodiscard]] DetourTransactionGuard {
    Engine* engine_ = nullptr;
    bool committed_ = false;

public:
    /// Factory: begin a transaction and return the guard.
    [[nodiscard]] static auto Create(Engine& engine) noexcept -> Expected<DetourTransactionGuard> {
        auto result = engine.begin_transaction();
        if (!result) {
            return tl::unexpected(result.error());
        }
        DetourTransactionGuard guard;
        guard.engine_ = &engine;
        return ok(std::move(guard));
    }

    DetourTransactionGuard() noexcept = default;

    ~DetourTransactionGuard() noexcept {
        if (engine_ && !committed_) {
            // Best-effort abort — ignore errors during cleanup
            engine_->abort_transaction();
        }
    }

    /// Commit the transaction. After this, the destructor will not abort.
    [[nodiscard]] auto Commit() noexcept -> VoidExpected {
        if (!engine_) {
            return fail(MmppStatus::NotInitialized);
        }
        auto result = engine_->commit_transaction();
        if (result) {
            committed_ = true;
        }
        return result;
    }

    /// Update a thread for the current transaction.
    [[nodiscard]] auto UpdateThread(HANDLE thread) noexcept -> VoidExpected {
        if (!engine_) {
            return fail(MmppStatus::NotInitialized);
        }
        return engine_->update_thread(thread);
    }

    /// Attach a hook within the current transaction.
    [[nodiscard]] auto Attach(PVOID* target, PVOID detour) noexcept -> VoidExpected {
        if (!engine_) {
            return fail(MmppStatus::NotInitialized);
        }
        return engine_->attach(target, detour);
    }

    /// Detach a hook within the current transaction.
    [[nodiscard]] auto Detach(PVOID* target, PVOID detour) noexcept -> VoidExpected {
        if (!engine_) {
            return fail(MmppStatus::NotInitialized);
        }
        return engine_->detach(target, detour);
    }

    // Move-only
    DetourTransactionGuard(DetourTransactionGuard&& o) noexcept
        : engine_(o.engine_), committed_(o.committed_) {
        o.engine_ = nullptr;
        o.committed_ = true;
    }

    DetourTransactionGuard& operator=(DetourTransactionGuard&& o) noexcept {
        if (this != &o) {
            if (engine_ && !committed_) {
                engine_->abort_transaction();
            }
            engine_ = o.engine_;
            committed_ = o.committed_;
            o.engine_ = nullptr;
            o.committed_ = true;
        }
        return *this;
    }

    DetourTransactionGuard(const DetourTransactionGuard&) = delete;
    DetourTransactionGuard& operator=(const DetourTransactionGuard&) = delete;
};

} // namespace mmpp

// Include the concrete implementation header so HookEngine variant is complete
#include "detour_engine.h"

// C++17 concept validation (after DetoursHookEngine is fully defined)
static_assert(mmpp::is_hook_engine_v<mmpp::DetoursHookEngine>,
    "DetoursHookEngine must satisfy the HookEngine concept");
