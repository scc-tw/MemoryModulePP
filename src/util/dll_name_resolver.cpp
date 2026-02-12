// dll_name_resolver.cpp — DLL name and path generation
//
// Ported from Utils.cpp: RtlResolveDllNameUnicodeString
// Generates UNICODE_STRING pairs for memory-loaded DLL modules.

#include "dll_name_resolver.h"
#include <random>

#pragma comment(lib, "ntdll.lib")

namespace mmpp {

auto resolve_dll_name(
    const wchar_t* dll_name,
    const wchar_t* dll_full_name
) noexcept -> Expected<DllNamePair> {
    std::random_device random;
    HANDLE heap = NtCurrentPeb()->ProcessHeap;
    DllNamePair result;

    // ── Resolve BaseDllName ──────────────────────────────────

    if (dll_name && *dll_name) {
        bool extend = false;
        size_t length = wcslen(dll_name);

        // Append ".dll" if not already present
        if (length <= 4 || _wcsnicmp(dll_name + length - 4, L".dll", 4) != 0) {
            length += 4;
            extend = true;
        }

        // Account for null terminator
        if (++length >= 0xFFFF) {
            return fail<DllNamePair>(MmppStatus::InvalidParameter);
        }

        result.base_dll_name.MaximumLength = static_cast<USHORT>(length * sizeof(WCHAR));
        result.base_dll_name.Length = result.base_dll_name.MaximumLength - sizeof(WCHAR);
        result.base_dll_name.Buffer = static_cast<PWSTR>(
            RtlAllocateHeap(heap, 0, result.base_dll_name.MaximumLength));

        if (!result.base_dll_name.Buffer) {
            return fail<DllNamePair>(MmppStatus::NoMemory);
        }

        swprintf_s(result.base_dll_name.Buffer, length,
            extend ? L"%s.dll" : L"%s", dll_name);
    } else {
        // Generate random hex name: 16 hex chars + ".dll" + null
        dll_name = nullptr;

        result.base_dll_name.MaximumLength = (16 + 4 + 1) * sizeof(WCHAR);
        result.base_dll_name.Length = result.base_dll_name.MaximumLength - sizeof(WCHAR);
        result.base_dll_name.Buffer = static_cast<PWSTR>(
            RtlAllocateHeap(heap, 0, result.base_dll_name.MaximumLength));

        if (!result.base_dll_name.Buffer) {
            return fail<DllNamePair>(MmppStatus::NoMemory);
        }

        swprintf_s(result.base_dll_name.Buffer,
            result.base_dll_name.MaximumLength / sizeof(WCHAR),
            L"%016llX.DLL",
            (static_cast<ULONG64>(random()) << 32) | random());
    }

    // ── Resolve FullDllName ──────────────────────────────────

    if (dll_full_name && *dll_full_name) {
        bool extend = false;
        bool backslash = false;

        unsigned int base_wc = result.base_dll_name.Length / sizeof(WCHAR);
        size_t length = wcslen(dll_full_name);

        // Check if full name already ends with "\BaseDllName"
        if (length <= base_wc + 1 ||
            _wcsicmp(dll_full_name + length - base_wc, result.base_dll_name.Buffer) != 0 ||
            *(dll_full_name + length - base_wc - 1) != L'\\') {
            extend = true;

            if (dll_full_name[length - 1] != L'\\') {
                backslash = true;
                ++length;
            }

            length += result.base_dll_name.Length / sizeof(WCHAR);
        }

        if (++length >= 0xFFFF) {
            return fail<DllNamePair>(MmppStatus::InvalidParameter);
        }

        result.full_dll_name.MaximumLength = static_cast<USHORT>(length * sizeof(WCHAR));
        result.full_dll_name.Length = result.full_dll_name.MaximumLength - sizeof(WCHAR);
        result.full_dll_name.Buffer = static_cast<PWSTR>(
            RtlAllocateHeap(heap, 0, result.full_dll_name.MaximumLength));

        if (!result.full_dll_name.Buffer) {
            return fail<DllNamePair>(MmppStatus::NoMemory);
        }

        if (extend) {
            swprintf_s(result.full_dll_name.Buffer, length,
                backslash ? L"%s\\%s" : L"%s%s",
                dll_full_name, result.base_dll_name.Buffer);
        } else {
            swprintf_s(result.full_dll_name.Buffer, length,
                L"%s", dll_full_name);
        }
    } else {
        // Generate random path: hex(ULONG64) + "\" + BaseDllName + null
        result.full_dll_name.MaximumLength =
            (16 + 1 + 1) * sizeof(WCHAR) + result.base_dll_name.Length;
        result.full_dll_name.Length =
            result.full_dll_name.MaximumLength - sizeof(WCHAR);
        result.full_dll_name.Buffer = static_cast<PWSTR>(
            RtlAllocateHeap(heap, 0, result.full_dll_name.MaximumLength));

        if (!result.full_dll_name.Buffer) {
            return fail<DllNamePair>(MmppStatus::NoMemory);
        }

        swprintf_s(result.full_dll_name.Buffer,
            result.full_dll_name.MaximumLength / sizeof(WCHAR),
            L"%016llX\\%s",
            (static_cast<ULONG64>(random()) << 32) | random(),
            result.base_dll_name.Buffer);
    }

    return ok(std::move(result));
}

} // namespace mmpp
