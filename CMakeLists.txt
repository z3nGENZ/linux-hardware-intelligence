cmake_minimum_required(VERSION 3.16)
project(linux-hardware-intelligence C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra)

# libpci is used for PCI enumeration when available; the engine falls
# back to a pure sysfs scan otherwise, so the build never hard-fails.
find_path(PCI_INCLUDE_DIR pci/pci.h)
find_library(PCI_LIBRARY pci)
if(PCI_INCLUDE_DIR AND PCI_LIBRARY)
    message(STATUS "libpci found: full PCI names enabled")
    set(HAVE_LIBPCI 1)
else()
    message(STATUS "libpci not found: sysfs PCI fallback will be used")
endif()

add_library(lhi_core
    src/platform/procfs.c
    src/platform/sysfs.c
    src/platform/pci.c
    src/collectors/system.c
    src/collectors/cpu.c
    src/collectors/memory.c
    src/collectors/gpu.c
    src/collectors/storage.c
    src/collectors/network.c
    src/collectors/thermal.c
    src/collectors/devices.c
    src/engine/collector.c
    src/engine/json.c
)
target_include_directories(lhi_core PUBLIC src)
if(HAVE_LIBPCI)
    target_compile_definitions(lhi_core PRIVATE HAVE_LIBPCI=1)
    target_include_directories(lhi_core PRIVATE ${PCI_INCLUDE_DIR})
    target_link_libraries(lhi_core PUBLIC ${PCI_LIBRARY})
endif()

add_executable(lhi src/cli/main.c)
target_link_libraries(lhi PRIVATE lhi_core)

install(TARGETS lhi RUNTIME DESTINATION bin)

enable_testing()
add_executable(test_procfs tests/test_procfs.c)
target_link_libraries(test_procfs PRIVATE lhi_core)
add_test(NAME procfs COMMAND test_procfs)

add_executable(test_diff tests/test_diff.c)
target_link_libraries(test_diff PRIVATE lhi_core)
add_test(NAME diff COMMAND test_diff)
