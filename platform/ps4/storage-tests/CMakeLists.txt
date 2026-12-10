cmake_minimum_required(VERSION 3.20)
project(letsgo_ps4_storage_tests C)

enable_testing()

add_executable(ps4_storage_test
  storage_test.c
  ../bootstrap/storage.c
)
target_include_directories(ps4_storage_test PRIVATE ../bootstrap)
target_compile_options(ps4_storage_test PRIVATE -Wall -Wextra -Werror)
target_compile_definitions(ps4_storage_test PRIVATE
  PS4_STORAGE_ROOT=\\"${CMAKE_CURRENT_BINARY_DIR}/ps4lgp-test\\"
)

add_test(NAME ps4_storage_first_and_repeat_start COMMAND ps4_storage_test)
