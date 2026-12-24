# 48: MinGW-w64 GCC (Linux -> 64-bit Windows), to build and link the native Windows interface
# (XEPHEM_GUI=WIN32) without Windows.  The user's own Windows build is MSVC; this one only checks
# that everything compiles and links.  The win32 thread model: CowKit's prelude has its own
# pthread.h, which the posix model's C++ library (winpthreads) would clash with.
# cmake -DCMAKE_TOOLCHAIN_FILE=tests/mingw64-toolchain.cmake
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(CMAKE_C_COMPILER x86_64-w64-mingw32-gcc-win32)
set(CMAKE_CXX_COMPILER x86_64-w64-mingw32-g++-win32)
set(CMAKE_RC_COMPILER x86_64-w64-mingw32-windres)
# XEPHEM_CROSS_ROOT (environment): where a Qt built with this compiler is, for XEPHEM_DRAW=QPAINTER / QRHI
set(CMAKE_FIND_ROOT_PATH /usr/x86_64-w64-mingw32 $ENV{XEPHEM_CROSS_ROOT})
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
# one .exe that runs as it is on Windows (no libstdc++ / libgcc DLLs next to it)
set(CMAKE_EXE_LINKER_FLAGS_INIT "-static")
