# OpenOrbis cross-compilation toolchain.
# Configure with: -DCMAKE_TOOLCHAIN_FILE=platform/ps4/toolchain.cmake
# Requires OO_PS4_TOOLCHAIN and LLVM clang/lld on PATH.
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR x86_64)

if(NOT DEFINED ENV{OO_PS4_TOOLCHAIN})
  message(FATAL_ERROR "OO_PS4_TOOLCHAIN is not set. Install OpenOrbis and export its root directory.")
endif()
set(OO_PS4_TOOLCHAIN "$ENV{OO_PS4_TOOLCHAIN}" CACHE PATH "OpenOrbis SDK root")

find_program(OO_CLANG clang REQUIRED)
find_program(OO_CLANGXX clang++ REQUIRED)
find_program(OO_LLD ld.lld REQUIRED)
set(CMAKE_C_COMPILER "${OO_CLANG}")
set(CMAKE_CXX_COMPILER "${OO_CLANGXX}")
set(CMAKE_C_COMPILER_TARGET x86_64-scei-ps4)
set(CMAKE_CXX_COMPILER_TARGET x86_64-scei-ps4)
set(CMAKE_EXE_LINKER_FLAGS_INIT "-fuse-ld=lld -Wl,-L,${OO_PS4_TOOLCHAIN}/lib")
set(CMAKE_C_FLAGS_INIT "-fPIC -DPS4")
set(CMAKE_CXX_FLAGS_INIT "-fPIC -DPS4")
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
