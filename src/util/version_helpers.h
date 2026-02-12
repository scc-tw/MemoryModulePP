#pragma once
// version_helpers.h — Windows version checking utilities
//
// Ported from Utils.cpp: RtlVerifyVersion, RtlIsWindowsVersionOrGreater,
// RtlIsWindowsVersionInScope.
//
// Unlike the original code which depends on global MmpGlobalDataPtr,
// these functions take version info as parameters for testability.

#include "core/mmpp_internal.h"

namespace mmpp {

// ─────────────────────────────────────────────────────────────
// OsVersionInfo — Lightweight OS version triple
// ─────────────────────────────────────────────────────────────
struct OsVersionInfo {
    DWORD major_version = 0;
    DWORD minor_version = 0;
    DWORD build_number = 0;
};

// ─────────────────────────────────────────────────────────────
// Version verification flags (matching original API)
// ─────────────────────────────────────────────────────────────
constexpr BYTE kVerifyFlagsMajorVersion = 0;
constexpr BYTE kVerifyFlagsMinorVersion = 1;
constexpr BYTE kVerifyFlagsBuildNumbers = 2;
constexpr BYTE kVerifyFlagsDefault =
    kVerifyFlagsMajorVersion | kVerifyFlagsMinorVersion | kVerifyFlagsBuildNumbers;

// ─────────────────────────────────────────────────────────────
// detect_os_version
//
// Detects the current OS version using RtlGetVersion (which is
// not subject to the compatibility shim that affects GetVersionEx).
//
// Returns an OsVersionInfo with the actual OS version.
// ─────────────────────────────────────────────────────────────
[[nodiscard]] auto detect_os_version() noexcept -> Expected<OsVersionInfo>;

// ─────────────────────────────────────────────────────────────
// verify_version
//
// Checks if the current OS matches the specified version exactly.
// The flags parameter controls which fields are compared:
//   kVerifyFlagsMinorVersion — also compare minor version
//   kVerifyFlagsBuildNumbers — also compare build number
//   Major version is always compared.
// ─────────────────────────────────────────────────────────────
[[nodiscard]] bool verify_version(
    const OsVersionInfo& current,
    DWORD major_version,
    DWORD minor_version,
    DWORD build_number,
    BYTE flags = kVerifyFlagsDefault
) noexcept;

// ─────────────────────────────────────────────────────────────
// is_windows_version_or_greater
//
// Returns true if the current OS version is >= the specified version.
// Comparison order: major, then minor, then build number.
// ─────────────────────────────────────────────────────────────
[[nodiscard]] bool is_windows_version_or_greater(
    const OsVersionInfo& current,
    DWORD major_version,
    DWORD minor_version,
    DWORD build_number
) noexcept;

// ─────────────────────────────────────────────────────────────
// is_windows_version_in_scope
//
// Returns true if the current OS version is in the range
// [min, max) — i.e., >= min AND < max.
// ─────────────────────────────────────────────────────────────
[[nodiscard]] bool is_windows_version_in_scope(
    const OsVersionInfo& current,
    DWORD min_major, DWORD min_minor, DWORD min_build,
    DWORD max_major, DWORD max_minor, DWORD max_build
) noexcept;

} // namespace mmpp
