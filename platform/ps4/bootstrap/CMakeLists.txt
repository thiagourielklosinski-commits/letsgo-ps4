cmake_minimum_required(VERSION 3.20)
project(letsgo_ps4_bootstrap C)
add_executable(letsgo_ps4_bootstrap
  main.c
  storage.c
  installer.c
)
target_compile_options(letsgo_ps4_bootstrap PRIVATE -Wall -Wextra -Werror)
