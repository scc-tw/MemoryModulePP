// memory_search.cpp — Pattern search in PE module sections
//
// Ported from Utils.cpp:
//   RtlFindMemoryBlockFromModuleSection  -> find_pattern_in_section
//   RtlIsValidImageBuffer               -> validate_image_buffer
//   VirtualAccessCheckNoException        -> virtual_access_check
//   RtlCaptureImageExceptionValues       -> capture_image_exception_values (x86)

#include "memory_search.h"

// Link ntdll for RtlImageNtHeader, NtQueryVirtualMemory, etc.
#pragma comment(lib, "ntdll.lib")

namespace mmpp {

// ─────────────────────────────────────────────────────────────
// Internal helpers
// ─────────────────────────────────────────────────────────────
namespace detail {

#ifndef _WIN64
// On x86, RtlCompareMemory may need to be resolved dynamically
// for compatibility. On x64, it's always available.
static SIZE_T safe_compare_memory(
    const void* source1,
    const void* source2,
    SIZE_T length
) noexcept {
    return RtlCompareMemory(source1, source2, length);
}
#else
static SIZE_T safe_compare_memory(
    const void* source1,
    const void* source2,
    SIZE_T length
) noexcept {
    return RtlCompareMemory(source1, source2, length);
}
#endif

/// Compute a 16-bit checksum over a buffer (PE checksum algorithm).
static WORD calc_checksum(DWORD start_value, const void* base_address, DWORD word_count) noexcept {
    auto ptr = static_cast<const WORD*>(base_address);
    DWORD sum = start_value;
    for (DWORD i = 0; i < word_count; ++i) {
        sum += ptr[i];
        if (HIWORD(sum) != 0) {
            sum = LOWORD(sum) + HIWORD(sum);
        }
    }
    return static_cast<WORD>(LOWORD(sum) + HIWORD(sum));
}

/// Verify PE checksum against computed value.
static bool verify_checksum(const void* base_address, DWORD buffer_length, DWORD expected_checksum) noexcept {
    DWORD calc_sum = calc_checksum(0, base_address, (buffer_length + 1) / sizeof(WORD));
    DWORD hdr_sum = expected_checksum;

    if (LOWORD(calc_sum) >= LOWORD(hdr_sum)) {
        calc_sum -= LOWORD(hdr_sum);
    } else {
        calc_sum = ((LOWORD(calc_sum) - LOWORD(hdr_sum)) & 0xFFFF) - 1;
    }

    if (LOWORD(calc_sum) >= HIWORD(hdr_sum)) {
        calc_sum -= HIWORD(hdr_sum);
    } else {
        calc_sum = ((LOWORD(calc_sum) - HIWORD(hdr_sum)) & 0xFFFF) - 1;
    }

    calc_sum += buffer_length;
    return hdr_sum == calc_sum;
}

} // namespace detail

// ─────────────────────────────────────────────────────────────
// find_pattern_in_section
// ─────────────────────────────────────────────────────────────
auto find_pattern_in_section(
    HMODULE module_handle,
    const char* section_name,
    SearchContext& ctx
) noexcept -> VoidExpected {
    // Validate input
    if (!ctx.search_pattern || ctx.pattern_size == 0) {
        ctx.result = nullptr;
        ctx.memory_block_size = 0;
        return fail(MmppStatus::InvalidParameter);
    }

    if (ctx.result) {
        // Continue from previous match position
        ++ctx.result;
        --ctx.memory_block_size;
    } else {
        // First search: locate the named section
        PIMAGE_NT_HEADERS headers = RtlImageNtHeader(module_handle);
        if (!headers) {
            ctx.result = nullptr;
            ctx.memory_block_size = 0;
            return fail(MmppStatus::InvalidParameter);
        }

        PIMAGE_SECTION_HEADER section = IMAGE_FIRST_SECTION(headers);
        bool found = false;

        for (WORD i = 0; i < headers->FileHeader.NumberOfSections; ++i) {
            if (_strnicmp(section_name, reinterpret_cast<const char*>(section->Name), 8) == 0) {
                ctx.result = reinterpret_cast<BYTE*>(module_handle) + section->VirtualAddress;
                ctx.memory_block_size = section->Misc.VirtualSize;
                found = true;
                break;
            }
            ++section;
        }

        if (!found || !ctx.result || ctx.memory_block_size == 0 ||
            ctx.memory_block_size < ctx.pattern_size) {
            ctx.result = nullptr;
            ctx.memory_block_size = 0;
            return fail(MmppStatus::DllNotFound);
        }
    }

    // Perform linear pattern search
    BYTE* end = ctx.result + ctx.memory_block_size - ctx.pattern_size;
    while (ctx.result <= end) {
        if (detail::safe_compare_memory(ctx.search_pattern, ctx.result, ctx.pattern_size) == ctx.pattern_size) {
            return ok();
        }
        ++ctx.result;
        --ctx.memory_block_size;
    }

    // Pattern not found
    ctx.result = nullptr;
    ctx.memory_block_size = 0;
    return fail(MmppStatus::DllNotFound);
}

// ─────────────────────────────────────────────────────────────
// validate_image_buffer
// ─────────────────────────────────────────────────────────────
auto validate_image_buffer(
    PVOID buffer,
    size_t* out_size
) noexcept -> VoidExpected {
    if (out_size) {
        *out_size = 0;
    }

    union {
        PIMAGE_NT_HEADERS32 nt32;
        PIMAGE_NT_HEADERS64 nt64;
        PIMAGE_NT_HEADERS nt;
    } headers;

    headers.nt = RtlImageNtHeader(buffer);
    if (!headers.nt) {
        return fail(MmppStatus::InvalidImage);
    }

    PIMAGE_SECTION_HEADER sections = nullptr;
    size_t image_size = 0;
    DWORD checksum = 0;

    switch (headers.nt->OptionalHeader.Magic) {
    case IMAGE_NT_OPTIONAL_HDR32_MAGIC:
        sections = reinterpret_cast<PIMAGE_SECTION_HEADER>(
            reinterpret_cast<char*>(&headers.nt32->OptionalHeader) +
            headers.nt32->FileHeader.SizeOfOptionalHeader);
        image_size = headers.nt32->OptionalHeader.SizeOfHeaders;

        if (!probe_for_read(sections,
            headers.nt32->FileHeader.NumberOfSections * sizeof(IMAGE_SECTION_HEADER))) {
            return fail(MmppStatus::AccessViolation);
        }

        for (WORD i = 0; i < headers.nt32->FileHeader.NumberOfSections; ++i, ++sections) {
            image_size += sections->SizeOfRawData;
        }

        // Include signature size
        image_size += headers.nt32->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_SECURITY].Size;
        checksum = headers.nt32->OptionalHeader.CheckSum;
        break;

    case IMAGE_NT_OPTIONAL_HDR64_MAGIC:
        sections = reinterpret_cast<PIMAGE_SECTION_HEADER>(
            reinterpret_cast<char*>(&headers.nt64->OptionalHeader) +
            headers.nt64->FileHeader.SizeOfOptionalHeader);
        image_size = headers.nt64->OptionalHeader.SizeOfHeaders;

        if (!probe_for_read(sections,
            headers.nt64->FileHeader.NumberOfSections * sizeof(IMAGE_SECTION_HEADER))) {
            return fail(MmppStatus::AccessViolation);
        }

        for (WORD i = 0; i < headers.nt64->FileHeader.NumberOfSections; ++i, ++sections) {
            image_size += sections->SizeOfRawData;
        }

        image_size += headers.nt64->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_SECURITY].Size;
        checksum = headers.nt64->OptionalHeader.CheckSum;
        break;

    default:
        return fail(MmppStatus::InvalidImage);
    }

    // Verify the buffer is readable up to the computed image size
    if (!probe_for_read(buffer, image_size)) {
        return fail(MmppStatus::AccessViolation);
    }

    if (out_size) {
        *out_size = image_size;
    }

    // If no checksum is set, the image passes
    if (checksum == 0) {
        return ok();
    }

    // Verify the PE checksum
    if (!detail::verify_checksum(buffer, static_cast<DWORD>(image_size), checksum)) {
        return fail(MmppStatus::InvalidImage);
    }

    return ok();
}

// ─────────────────────────────────────────────────────────────
// virtual_access_check
// ─────────────────────────────────────────────────────────────
auto virtual_access_check(
    LPCVOID buffer,
    size_t size,
    ACCESS_MASK protect
) noexcept -> bool {
    if (size == 0) {
        return true;
    }

    MEMORY_BASIC_INFORMATION mbi{};
    SIZE_T len = 0;

    NTSTATUS status = NtQueryVirtualMemory(
        NtCurrentProcess(),
        const_cast<PVOID>(buffer),
        MemoryBasicInformation,
        &mbi,
        sizeof(mbi),
        &len);

    if (!NT_SUCCESS(status)) {
        return false;
    }

    return (mbi.Protect & protect) != 0;
}

// ─────────────────────────────────────────────────────────────
// capture_image_exception_values (x86 only)
// ─────────────────────────────────────────────────────────────
#ifndef _WIN64
int capture_image_exception_values(
    PVOID base_address,
    DWORD* seh_handler_table,
    DWORD* seh_handler_count
) noexcept {
    // Check if NO_SEH flag is set
    PIMAGE_NT_HEADERS nt_headers = RtlImageNtHeader(base_address);
    if (!nt_headers) {
        *seh_handler_table = 0;
        *seh_handler_count = 0;
        return 0;
    }

    if (nt_headers->OptionalHeader.DllCharacteristics & IMAGE_DLLCHARACTERISTICS_NO_SEH) {
        *seh_handler_table = static_cast<DWORD>(-1);
        *seh_handler_count = static_cast<DWORD>(-1);
        return 0;
    }

    // Get SEH table from load config directory
    ULONG config_size = 0;
    auto load_config = static_cast<PIMAGE_LOAD_CONFIG_DIRECTORY>(
        RtlImageDirectoryEntryToData(base_address, TRUE, IMAGE_DIRECTORY_ENTRY_LOAD_CONFIG, &config_size));

    if (load_config) {
        if (config_size == 0x40 && load_config->Size >= 0x48u) {
            if (load_config->SEHandlerTable && load_config->SEHandlerCount) {
                *seh_handler_table = load_config->SEHandlerTable;
                *seh_handler_count = load_config->SEHandlerCount;
                return static_cast<int>(load_config->SEHandlerCount);
            }
        }
    }

    // Check for .NET assembly
    ULONG com_size = 0;
    auto cor20 = static_cast<PIMAGE_COR20_HEADER>(
        RtlImageDirectoryEntryToData(base_address, TRUE, IMAGE_DIRECTORY_ENTRY_COM_DESCRIPTOR, &com_size));

    DWORD value = (cor20 && (cor20->Flags & 1)) ? static_cast<DWORD>(-1) : 0;
    *seh_handler_table = value;
    *seh_handler_count = value;
    return 0;
}
#endif

} // namespace mmpp
