#pragma once
// unique_resource.h — Generic RAII wrapper template + concrete type aliases
//
// UniqueResource<Handle, Deleter> provides move-only ownership semantics
// for any handle type. One template replaces multiple hand-written classes.
//
// All concrete aliases for virtual memory, heap, locks, etc. are defined here.

#ifndef WIN32_NO_STATUS
#define WIN32_NO_STATUS
#include <phnt_windows.h>
#undef WIN32_NO_STATUS
#include <ntstatus.h>
#endif

#include <phnt.h>
#include <utility>

#include "mmpp_status.h"

namespace mmpp {

// ─────────────────────────────────────────────────────────────
// UniqueResource<Handle, Deleter>
// ─────────────────────────────────────────────────────────────
template <typename Handle, typename Deleter>
class UniqueResource {
    Handle handle_{};
    Deleter deleter_{};
    bool owns_ = false;

public:
    UniqueResource() noexcept = default;

    explicit UniqueResource(Handle h, Deleter d = {}) noexcept
        : handle_(h), deleter_(d), owns_(true) {}

    ~UniqueResource() noexcept {
        if (owns_) {
            deleter_(handle_);
        }
    }

    // Move construction
    UniqueResource(UniqueResource&& o) noexcept
        : handle_(o.handle_), deleter_(std::move(o.deleter_)), owns_(o.owns_) {
        o.owns_ = false;
    }

    // Move assignment
    UniqueResource& operator=(UniqueResource&& o) noexcept {
        if (this != &o) {
            if (owns_) {
                deleter_(handle_);
            }
            handle_ = o.handle_;
            deleter_ = std::move(o.deleter_);
            owns_ = o.owns_;
            o.owns_ = false;
        }
        return *this;
    }

    // Non-copyable
    UniqueResource(const UniqueResource&) = delete;
    UniqueResource& operator=(const UniqueResource&) = delete;

    /// Release ownership without invoking the deleter. Returns the handle.
    [[nodiscard]] Handle Release() noexcept {
        owns_ = false;
        return handle_;
    }

    /// Get the managed handle without releasing ownership.
    [[nodiscard]] Handle Get() const noexcept {
        return handle_;
    }

    /// Reset with a new handle (deletes old if owned).
    void Reset(Handle h = {}) noexcept {
        if (owns_) {
            deleter_(handle_);
        }
        handle_ = h;
        owns_ = (h != Handle{});
    }

    /// Check if this guard owns a resource.
    explicit operator bool() const noexcept {
        return owns_;
    }
};

// ─────────────────────────────────────────────────────────────
// Concrete deleters and type aliases
// ─────────────────────────────────────────────────────────────

// -- Virtual memory --
struct VirtualMemoryDeleter {
    void operator()(PVOID p) const noexcept {
        if (p) {
            VirtualFree(p, 0, MEM_RELEASE);
        }
    }
};
using VirtualMemoryGuard = UniqueResource<PVOID, VirtualMemoryDeleter>;

// -- Heap allocation --
template <typename T = void>
struct HeapDeleter {
    HANDLE heap = nullptr;

    void operator()(T* p) const noexcept {
        if (p && heap) {
            RtlFreeHeap(heap, 0, p);
        }
    }
};

template <typename T = void>
using HeapGuard = UniqueResource<T*, HeapDeleter<T>>;

// -- Critical section lock --
struct CriticalSectionUnlocker {
    void operator()(PCRITICAL_SECTION cs) const noexcept {
        if (cs) {
            LeaveCriticalSection(cs);
        }
    }
};
using CriticalSectionGuard = UniqueResource<PCRITICAL_SECTION, CriticalSectionUnlocker>;

// -- SRW lock (exclusive) --
struct SrwExclusiveUnlocker {
    void operator()(PSRWLOCK lk) const noexcept {
        if (lk) {
            ReleaseSRWLockExclusive(lk);
        }
    }
};
using SrwExclusiveGuard = UniqueResource<PSRWLOCK, SrwExclusiveUnlocker>;

// -- SRW lock (shared) --
struct SrwSharedUnlocker {
    void operator()(PSRWLOCK lk) const noexcept {
        if (lk) {
            ReleaseSRWLockShared(lk);
        }
    }
};
using SrwSharedGuard = UniqueResource<PSRWLOCK, SrwSharedUnlocker>;

// -- Loader lock --
struct LoaderLockUnlocker {
    ULONG_PTR cookie = 0;

    void operator()(void*) const noexcept {
        if (cookie) {
            LdrUnlockLoaderLock(0, cookie);
        }
    }
};
using LoaderLockGuard = UniqueResource<void*, LoaderLockUnlocker>;

// ─────────────────────────────────────────────────────────────
// PageProtectionGuard
//
// RAII guard for VirtualProtect: temporarily changes page
// protection for a memory region and restores it on destruction.
// Critical for safe InvertedFunctionTable modification.
// ─────────────────────────────────────────────────────────────
class PageProtectionGuard {
    PVOID base_ = nullptr;
    SIZE_T size_ = 0;
    DWORD restoreProtect_ = 0;
    bool armed_ = false;

    // Private constructor — use Create() factory
    PageProtectionGuard(PVOID base, SIZE_T size, DWORD oldProtect) noexcept
        : base_(base), size_(size), restoreProtect_(oldProtect), armed_(true) {}

public:
    PageProtectionGuard() noexcept = default;

    /// Factory: change protection to `targetProtect`, returning a guard
    /// that restores the original protection on destruction.
    [[nodiscard]] static auto Create(PVOID base, SIZE_T size, DWORD targetProtect) noexcept
        -> Expected<PageProtectionGuard>
    {
        DWORD oldProtect = 0;
        if (!VirtualProtect(base, size, targetProtect, &oldProtect)) {
            return tl::unexpected(MmppStatus::AccessViolation);
        }
        return PageProtectionGuard{base, size, oldProtect};
    }

    ~PageProtectionGuard() noexcept {
        if (armed_ && base_) {
            DWORD dummy = 0;
            VirtualProtect(base_, size_, restoreProtect_, &dummy);
        }
    }

    // Move-only
    PageProtectionGuard(PageProtectionGuard&& o) noexcept
        : base_(o.base_), size_(o.size_), restoreProtect_(o.restoreProtect_), armed_(o.armed_) {
        o.armed_ = false;
    }

    PageProtectionGuard& operator=(PageProtectionGuard&& o) noexcept {
        if (this != &o) {
            if (armed_ && base_) {
                DWORD dummy = 0;
                VirtualProtect(base_, size_, restoreProtect_, &dummy);
            }
            base_ = o.base_;
            size_ = o.size_;
            restoreProtect_ = o.restoreProtect_;
            armed_ = o.armed_;
            o.armed_ = false;
        }
        return *this;
    }

    PageProtectionGuard(const PageProtectionGuard&) = delete;
    PageProtectionGuard& operator=(const PageProtectionGuard&) = delete;
};

} // namespace mmpp
