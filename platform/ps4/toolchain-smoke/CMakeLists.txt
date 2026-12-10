cmake_minimum_required(VERSION 3.20)
project(letsgo_ps4_toolchain_smoke C CXX)

# C checks cover the bootstrap and persistent storage layer.
add_library(letsgo_ps4_toolchain_smoke OBJECT
  main.c
  ../bootstrap/storage.c
)
target_include_directories(letsgo_ps4_toolchain_smoke PRIVATE ../bootstrap)
target_compile_options(letsgo_ps4_toolchain_smoke PRIVATE -Wall -Wextra -Werror)

# C++ standard-library probe for facilities used by the upstream runtime.
add_library(letsgo_ps4_cpp_toolchain_smoke OBJECT cpp_runtime_probe.cpp)
target_compile_features(letsgo_ps4_cpp_toolchain_smoke PRIVATE cxx_std_20)
target_compile_options(letsgo_ps4_cpp_toolchain_smoke PRIVATE -Wall -Wextra -Werror)

# Compile the real DualShock 4 adapter against OpenOrbis headers. Link/runtime
# integration is a later step; this target deliberately does not fake it.
add_library(letsgo_ps4_pad_smoke OBJECT ../pad_input.cpp)
target_include_directories(letsgo_ps4_pad_smoke PRIVATE ../ ../../../runtime/include)
target_compile_features(letsgo_ps4_pad_smoke PRIVATE cxx_std_20)
target_compile_options(letsgo_ps4_pad_smoke PRIVATE -Wall -Wextra -Werror)
