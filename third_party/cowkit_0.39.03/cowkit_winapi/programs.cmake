# ---- CowKit 0.38.09, requested by Forrest Cowcat: a Windows program's own project in a few lines.
# Resource scripts are compiled by GNU windres, from the package binutils-mingw-w64-x86-64 (or any windres: YOURS_WINDRES).
function(cowkit_winapi_res out in)   # .rc -> .res; more arguments: folders for its #include and files
  find_program(YOURS_WINDRES NAMES x86_64-w64-mingw32-windres i686-w64-mingw32-windres aarch64-w64-mingw32-windres windres)
  if(NOT YOURS_WINDRES)
    message(FATAL_ERROR "YOURS: no windres for ${in}. On Ubuntu: sudo apt install binutils-mingw-w64-x86-64")
  endif()
  set(_f)
  foreach(_d ${ARGN})
    list(APPEND _f "-I${_d}")
  endforeach()
  get_filename_component(_dir "${in}" DIRECTORY)
  add_custom_command(OUTPUT "${out}"
    COMMAND "${YOURS_WINDRES}" "--preprocessor=${CMAKE_CXX_COMPILER}" --preprocessor-arg=-E --preprocessor-arg=-xc --preprocessor-arg=-DRC_INVOKED
            -c 1252 -O res ${_f} "-I${_dir}" "-I${_yours_root}/include/rc" -i "${in}" -o "${out}"
    DEPENDS "${in}" WORKING_DIRECTORY "${_dir}" COMMENT "Resources ${in}" VERBATIM)
endfunction()
function(cowkit_winapi_rc target in)   # the program's own resources, inside it
  set(_res "${CMAKE_CURRENT_BINARY_DIR}/${target}.res")
  set(_s "${CMAKE_CURRENT_BINARY_DIR}/${target}_rc.S")
  cowkit_winapi_res("${_res}" "${in}" ${ARGN})
  file(WRITE "${_s}" "    .section .rodata\n    .globl yours_rc_begin\n    .globl yours_rc_end\n    .balign 16\nyours_rc_begin:\n"
    "    .incbin \"${_res}\"\nyours_rc_end:\n    .byte 0\n#if defined(__linux__) && defined(__ELF__)\n    .section .note.GNU-stack,\"\",%progbits\n#endif\n")
  set_source_files_properties("${_s}" PROPERTIES LANGUAGE CXX COMPILE_OPTIONS "-xassembler-with-cpp" OBJECT_DEPENDS "${_res}")
  target_sources(${target} PRIVATE "${_s}")
endfunction()
# Windows' programs write <CommCtrl.h> or <commctrl.h>, and Windows does not care: both, for file systems that do
function(cowkit_winapi_spellings target)
  set(_d "${CMAKE_CURRENT_BINARY_DIR}/yours_spellings")
  foreach(_h Windows.h CommCtrl.h CommDlg.h ShellAPI.h ShellApi.h ShlObj.h Shlwapi.h ShLwApi.h WindowsX.h MMSystem.h ObjBase.h OleAuto.h Pbt.h Process.h WinSock2.h Vfw.h InitGuid.h)
    string(TOLOWER ${_h} _l)
    if(NOT EXISTS "${_d}/${_h}")
      file(WRITE "${_d}/${_h}" "#include <${_l}>\n")
    endif()
  endforeach()
  target_include_directories(${target} PRIVATE "${_d}")
endfunction()
# A program that calls Windows before main (constructors of global objects): YOURS' own globals have to be there first, and
# that is the order of linking.
function(cowkit_winapi_first target)
  add_dependencies(${target} cowkit_winapi)
  target_link_options(${target} BEFORE PRIVATE "SHELL:-Wl,--whole-archive $<TARGET_FILE:cowkit_winapi> -Wl,--no-whole-archive")
endfunction()
add_library(cowkit_winapi_drives OBJECT EXCLUDE_FROM_ALL "${_yours_root}/core/drives.cpp")   # file names as Z:\\home\\...
add_library(CowKit::WinApiDrives ALIAS cowkit_winapi_drives)
target_include_directories(cowkit_winapi_drives PRIVATE "${_yours_root}/include")
target_compile_features(cowkit_winapi_drives PRIVATE cxx_std_17)
