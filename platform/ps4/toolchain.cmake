# OpenOrbis cross-compilation toolchain.
# This file configures the PS4 FreeBSD-ABI compiler target only.
# Final ELF/SELF linking must use the OpenOrbis link.x + crt1.o + create-fself
# flow shown in platform/ps4/bootstrap/Makefile; do not use the host linker defaults.
#
# Configure with:
#   OO_PS4_TOOLCHAIN=/path/to/OpenOrbis cmake -S <src> -B <build> \
#     -DCMAKE_TOOLCHAIN_FILE=platform/ps4/toolchain.cmake

set(CMAKE_SYSTEM_NAME FreeBSD)
set(CMAKE_SYSTEM_VERSION 12)
set(CMAKE_SYSTEM_PROCESSOR x86_64)

if(NOT DEFINED ENV{OO_PS4_TOOLCHAIN} OR "$ENV{OO_PS4_TOOLCHAIN}" STREQUAL "")
  message(FATAL_ERROR "OO_PS4_TOOLCHAIN must point to the OpenOrbis PS4Toolchain directory")
endif()

set(OO_PS4_TOOLCHAIN "$ENV{OO_PS4_TOOLCHAIN}" CACHE PATH "OpenOrbis SDK root")
if(NOT EXISTS "${OO_PS4_TOOLCHAIN}/link.x" OR
   NOT EXISTS "${OO_PS4_TOOLCHAIN}/lib/crt1.o" OR
   NOT EXISTS "${OO_PS4_TOOLCHAIN}/include")
  message(FATAL_ERROR "OO_PS4_TOOLCHAIN does not look like an extracted OpenOrbis toolchain: ${OO_PS4_TOOLCHAIN}")
endif()

find_program(OO_CLANG clang REQUIRED)
find_program(OO_CLANGXX clang++ REQUIRED)
find_program(OO_LLD ld.lld REQUIRED)

set(CMAKE_C_COMPILER "${OO_CLANG}" CACHE FILEPATH "OpenOrbis Clang C compiler")
set(CMAKE_CXX_COMPILER "${OO_CLANGXX}" CACHE FILEPATH "OpenOrbis Clang C++ compiler")
set(CMAKE_LINKER "${OO_LLD}" CACHE FILEPATH "LLVM linker")

# Match OpenOrbis samples: PS4 homebrew uses the FreeBSD 12 ELF ABI.
# x86_64-scei-ps4 is not the target used by the bundled hello_world samples.
set(CMAKE_C_COMPILER_TARGET x86_64-pc-freebsd12-elf)
set(CMAKE_CXX_COMPILER_TARGET x86_64-pc-freebsd12-elf)

set(CMAKE_C_FLAGS_INIT "-fPIC -funwind-tables -isysroot ${OO_PS4_TOOLCHAIN} -isystem ${OO_PS4_TOOLCHAIN}/include")
set(CMAKE_CXX_FLAGS_INIT "${CMAKE_C_FLAGS_INIT} -isystem ${OO_PS4_TOOLCHAIN}/include/c++/v1")
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(CMAKE_FIND_ROOT_PATH "${OO_PS4_TOOLCHAIN}")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

# Intentionally do not inject generic executable linker flags here. PS4 links
# need the OpenOrbis link.x script, crt1.o, system libraries and create-fself;
# targets must specify that sequence explicitly.
