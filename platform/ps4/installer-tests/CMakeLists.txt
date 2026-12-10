cmake_minimum_required(VERSION 3.20)
project(letsgo_ps4_installer_tests C)

enable_testing()

add_executable(ps4_installer_test
  installer_test.c
  ../bootstrap/installer.c
)
target_include_directories(ps4_installer_test PRIVATE ../bootstrap)
target_compile_options(ps4_installer_test PRIVATE -Wall -Wextra -Werror)
target_compile_definitions(ps4_installer_test PRIVATE
  PS4_STORAGE_ROOT=\\"${CMAKE_CURRENT_BINARY_DIR}/ps4lgp-installer-test\\"
)
add_test(NAME ps4_installer_manual_url_and_rejection COMMAND ps4_installer_test)
