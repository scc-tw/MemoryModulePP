#pragma once
// scope_guard.h — Generic RAII scope guard with CTAD deduction guide
//
// ScopeGuard<F> captures any callable as a destructor-invoked action.
// On scope exit, the callable is invoked unless Dismiss() was called.
//
// Usage:
//   auto guard = ScopeGuard([&]{ cleanup(); });
//   // ... do work ...
//   guard.Dismiss();  // cancel cleanup if work succeeded

#include <utility>

namespace mmpp {

template <typename F>
class [[nodiscard]] ScopeGuard {
    F fn_;
    bool active_ = true;

public:
    explicit ScopeGuard(F fn) noexcept
        : fn_(std::move(fn)) {}

    ~ScopeGuard() noexcept {
        if (active_) {
            fn_();
        }
    }

    /// Dismiss the guard — the cleanup function will NOT be called.
    void Dismiss() noexcept {
        active_ = false;
    }

    /// Check if the guard is still active.
    [[nodiscard]] bool IsActive() const noexcept {
        return active_;
    }

    // Move construction (transfers ownership)
    ScopeGuard(ScopeGuard&& o) noexcept
        : fn_(std::move(o.fn_)), active_(o.active_) {
        o.Dismiss();
    }

    // Non-copyable
    ScopeGuard(const ScopeGuard&) = delete;
    ScopeGuard& operator=(const ScopeGuard&) = delete;
    ScopeGuard& operator=(ScopeGuard&&) = delete;
};

// CTAD deduction guide (C++17)
template <typename F>
ScopeGuard(F) -> ScopeGuard<F>;

} // namespace mmpp
