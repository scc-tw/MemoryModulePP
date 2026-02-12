#pragma once
// mmpp_internal.h — Internal precompiled header
//
// Aggregates all core headers for convenient inclusion by
// implementation files. This is NOT a public header.

// Build configuration and platform detection
#include "mmpp_config.h"

// Error model: MmppStatus, Expected<T>, TRY macros
#include "mmpp_status.h"

// RAII resource management
#include "unique_resource.h"

// Scope-exit guard
#include "scope_guard.h"

// Expected composition helpers
#include "expected_helpers.h"
