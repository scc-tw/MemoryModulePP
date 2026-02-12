// version_helpers.cpp — Windows version checking utilities
//
// Ported from Utils.cpp: RtlVerifyVersion, RtlIsWindowsVersionOrGreater,
// RtlIsWindowsVersionInScope.

#include "version_helpers.h"

#pragma comment(lib, "ntdll.lib")

namespace mmpp {

// ─────────────────────────────────────────────────────────────
// detect_os_version
// ─────────────────────────────────────────────────────────────
auto detect_os_version() noexcept -> Expected<OsVersionInfo> {
    RTL_OSVERSIONINFOW version_info{};
    version_info.dwOSVersionInfoSize = sizeof(version_info);

    NTSTATUS status = RtlGetVersion(&version_info);
    if (!NT_SUCCESS(status)) {
        return fail<OsVersionInfo>(from_ntstatus(status));
    }

    return ok(OsVersionInfo{
        version_info.dwMajorVersion,
        version_info.dwMinorVersion,
        version_info.dwBuildNumber
    });
}

// ─────────────────────────────────────────────────────────────
// verify_version
// ─────────────────────────────────────────────────────────────
bool verify_version(
    const OsVersionInfo& current,
    DWORD major_version,
    DWORD minor_version,
    DWORD build_number,
    BYTE flags
) noexcept {
    if (current.major_version != major_version) {
        return false;
    }

    if ((flags & kVerifyFlagsMinorVersion) &&
        current.minor_version != minor_version) {
        return false;
    }

    if ((flags & kVerifyFlagsBuildNumbers) &&
        current.build_number != build_number) {
        return false;
    }

    return true;
}

// ─────────────────────────────────────────────────────────────
// is_windows_version_or_greater
// ─────────────────────────────────────────────────────────────
bool is_windows_version_or_greater(
    const OsVersionInfo& current,
    DWORD major_version,
    DWORD minor_version,
    DWORD build_number
) noexcept {
    if (current.major_version != major_version) {
        return current.major_version > major_version;
    }

    if (current.minor_version != minor_version) {
        return current.minor_version > minor_version;
    }

    return current.build_number >= build_number;
}

// ─────────────────────────────────────────────────────────────
// is_windows_version_in_scope
// ─────────────────────────────────────────────────────────────
bool is_windows_version_in_scope(
    const OsVersionInfo& current,
    DWORD min_major, DWORD min_minor, DWORD min_build,
    DWORD max_major, DWORD max_minor, DWORD max_build
) noexcept {
    return is_windows_version_or_greater(current, min_major, min_minor, min_build) &&
           !is_windows_version_or_greater(current, max_major, max_minor, max_build);
}

} // namespace mmpp
