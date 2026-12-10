cmake_minimum_required(VERSION 3.20)
project(letsgo_ps4_toolchain_smoke C)

# Compile-only check: final executable linking is covered by bootstrap/Makefile.
add_library(letsgo_ps4_toolchain_smoke OBJECT main.c)
target_compile_options(letsgo_ps4_toolchain_smoke PRIVATE -Wall -Wextra -Werror)
