# src/CMakeLists.txt — Component aggregator
#
# Lists all component subdirectories in dependency order.
# Uncomment subsequent phases as they are implemented.

add_subdirectory(core)
add_subdirectory(util)
add_subdirectory(hooks)

# Phase 3: Transaction + PE
# add_subdirectory(transaction)
# add_subdirectory(pe)

# Phase 4: Subsystems
# add_subdirectory(imports)
# add_subdirectory(ldr)
# add_subdirectory(exceptions)
# add_subdirectory(tls)
# add_subdirectory(dotnet)
# add_subdirectory(version)

# Phase 5: Orchestration + API
# add_subdirectory(loader)
# add_subdirectory(global)
# add_subdirectory(api)
