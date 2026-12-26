# CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
# 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
# The pieces other GUI toolkits have and Qt does not, written from scratch in C++17, collected while
# porting real programs to Qt 6. One folder per toolkit the pieces come from (cowkit_juce, ...), with
# the original toolkit's names so that ported code keeps its call sites; no code of those toolkits is
# used. Forrest Cowcat's own interface parts are in cowkit_originals.
#
# 如果我是dj 你会爱我吗
# If I were a DJ, would you love me?
#
# @forrestcowcat | Spotify: ... | ASOT 1251: ...
# https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
# https://www.youtube.com/watch?v=rkD7QUqlqDw
# "To John Ioannidis, your code fire burns forever in this repository."

cmake_minimum_required(VERSION 3.21)
project(cowkit VERSION 0.39.03 DESCRIPTION "CowKit, the Cowcat SDK: the pieces other GUI toolkits have and Qt does not" LANGUAGES C CXX)   # full number in VERSION.txt (CMake takes four at most); 0.37.4: C too (cowkit_x11 compiles libX11's .c files)

# [patched] CowKit 0.37.40.00, requested by Forrest Cowcat (2026-12-23 16:25, the Nestopia line's fix as the rule): no file in this
# folder may have the name of a standard C++ header, in any case.  A program has this folder on its include path;
# Windows' file names ignore case, so MSVC's "#include <version>" (its STL and Qt pull it in) found not_cowkit's old
# root file VERSION, a text file: "version(1): error C2059: syntax error: 'constant'" (Nestopia Qt 1.540.104, the first
# Windows build with it; Linux never saw it).  Found by the Nestopia line, which renamed the file to VERSION.txt; this
# stops the configure if such a file comes back.
set(_cowkit_std_headers algorithm any array atomic barrier bit bitset charconv chrono codecvt compare complex concepts condition_variable coroutine deque exception execution expected filesystem format forward_list fstream functional future generator initializer_list iomanip ios iosfwd iostream istream iterator latch limits list locale map mdspan memory memory_resource mutex new numbers numeric optional ostream print queue random ranges ratio regex scoped_allocator semaphore set shared_mutex source_location span spanstream sstream stack stacktrace stdexcept stdfloat stop_token streambuf string string_view strstream syncstream system_error thread tuple type_traits typeindex typeinfo unordered_map unordered_set utility valarray variant vector version)
file(GLOB _cowkit_root_files LIST_DIRECTORIES false RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/*)
foreach(_cowkit_f IN LISTS _cowkit_root_files)
  string(TOLOWER "${_cowkit_f}" _cowkit_l)
  if(_cowkit_l IN_LIST _cowkit_std_headers)
    message(FATAL_ERROR "CowKit: the file ${_cowkit_f} in ${CMAKE_CURRENT_SOURCE_DIR} has the name of a standard C++ header "
                        "(Windows ignores case: #include <${_cowkit_l}> would find it).  Give it an extension.")
  endif()
endforeach()
# (0.36.0: on macOS one Objective-C++ file, the window's size hook -- juce_gui_basics/native)
if(APPLE)
  enable_language(OBJCXX)
endif()

# CowKit 0.16.0 (requested by Forrest Cowcat): one switch per source toolkit (COWKIT_JUCE; later
# COWKIT_GTK, COWKIT_VCL ...) plus COWKIT_ORIGINALS. Inside a layer the files are split by their name:
# a file without _qt uses only the C++ standard library (it can run on an audio thread and goes into
# the layer's own library), a file ending _qt needs Qt (it goes into the layer's _qt library, built
# when COWKIT_QT is on). The headers are reached from this folder:
#   #include <cowkit_juce/juce_audio_basics/midi/MidiMessage.h>
#   #include <cowkit_originals/theme/UiTheme_qt.h>
# (until 0.15.2: include/cowkit/<midi, gui, ui ...>/; the libraries cowkit, cowkit_gui and cowkit_ui
# are now cowkit_juce, cowkit_juce_qt and cowkit_originals; the namespaces cowkit::juce and
# cowkit::originals. 0.17.0, requested by Forrest Cowcat: cowkit_original became cowkit_originals --
# the folder, the namespace, the library, COWKIT_ORIGINALS and its macros, the test program.)
option(COWKIT_JUCE "Build cowkit_juce: what JUCE has and Qt does not" ON)
option(COWKIT_QT "Build the _qt half of each chosen layer (needs Qt 6 Gui and Widgets)" ${PROJECT_IS_TOP_LEVEL})
option(COWKIT_ORIGINALS "Build cowkit_originals: Forrest Cowcat's own Qt interface parts (needs Qt 6 Widgets)"
       ${PROJECT_IS_TOP_LEVEL})
# CowKit 0.16.3, in the mainline from 0.22.0 (requested by Forrest Cowcat): cowkit_motif, what Motif / Xt / Xlib give a program and
# Qt does not (first used in the Consed port). Every file needs Qt: one library, like cowkit_originals.
option(COWKIT_MOTIF "Build cowkit_motif: what Motif, Xt and Xlib have and Qt does not (needs Qt 6 Widgets)"
       ${PROJECT_IS_TOP_LEVEL})
# CowKit 0.16.6 (requested by Forrest Cowcat): cowkit_posix, what POSIX gives a program and Windows
# does not (first used in the Consed port). Only the C / C++ library and the system's API.
option(COWKIT_POSIX "Build cowkit_posix: what POSIX has and Windows does not (no Qt)" ${PROJECT_IS_TOP_LEVEL})
# CowKit 0.16.8 (requested by Forrest Cowcat): cowkit_win32, what the Win32 API gives a Windows
# program and Qt does not (first used in the Consed port). Built on Windows only (elsewhere nothing).
# Its _qt files make the library cowkit_win32_qt (Qt 6 Widgets); part 4's xpthunk is in
# cowkit_win32/xpthunk/ (MinGW, and MSVC from 0.16.16; no Qt).
option(COWKIT_WIN32 "Build cowkit_win32: what the Win32 API has and Qt does not (Windows only)" ${PROJECT_IS_TOP_LEVEL})
# Tests use QtTest (only the tests need Qt). Off when CowKit is built inside another project.
option(COWKIT_JUCE_AUDIO_DEVICES
       "Build cowkit_juce_audio_devices: JUCE's sound card and MIDI input classes, on RtAudio and RtMidi (needs COWKIT_QT)"
       ${PROJECT_IS_TOP_LEVEL})
option(COWKIT_BUILD_TESTS "Build the CowKit tests (needs Qt 6 Test)" ${PROJECT_IS_TOP_LEVEL})

# CowKit 0.16.15 (from part 4 of the Consed port, requested by Forrest Cowcat): the Qt the Qt parts
# are built with, 6 (the default) or 5 -- Consed's Qt 5 builds (VS2019 for Windows 7, the XP build)
# use Qt 5.15. Every name below says Qt${COWKIT_QT_MAJOR}. The parts that need Qt 6 itself say so
# and are left out with Qt 5 (README.md, "Qt 5"); the ones that need Qt 5 (win7_qt: QtWinExtras is
# not in Qt 6) are left out with Qt 6.
set(COWKIT_QT_MAJOR 6 CACHE STRING "The Qt major version CowKit's Qt parts are built with: 6 or 5")
set_property(CACHE COWKIT_QT_MAJOR PROPERTY STRINGS 6 5)
if(NOT COWKIT_QT_MAJOR MATCHES "^[56]$")
  message(FATAL_ERROR "COWKIT_QT_MAJOR is 6 or 5 (not ${COWKIT_QT_MAJOR})")
endif()
set(_ckQt Qt${COWKIT_QT_MAJOR})

# 0.37.1: MSVC's exception flag per target.  CMake's default CMAKE_CXX_FLAGS carry /EHsc, and the two
# targets that must run without exceptions (cowkit_win32_xpthunk, cowkit_win32_servicepack) add
# /EHs-c-, so MSVC said "D9025: overriding '/EHs' with '/EHs-'" twice on each of their files (Vital
# 1.0.6.83 on Windows, 6 warnings).  In CowKit's folder /EHsc is taken out of CMAKE_CXX_FLAGS and given
# back to every target that does not set COWKIT_NO_EXCEPTIONS; those two set it.  Every file gets the
# same flag as before, only without the override.  (The parent project's flags are not touched.)
if(MSVC)
  string(REPLACE "/EHsc" "" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
  add_compile_options($<$<AND:$<COMPILE_LANGUAGE:CXX>,$<NOT:$<BOOL:$<TARGET_PROPERTY:COWKIT_NO_EXCEPTIONS>>>>:/EHsc>)
endif()

# Resources (0.16.15): Qt 6's qt_add_resources( target name PREFIX BASE FILES ); Qt 5's qt5_add_resources
# has only the old form, so with Qt 5 the same files are written into a .qrc and that is compiled.
function(cowkit_add_resources target name)
  cmake_parse_arguments(ARG "" "PREFIX;BASE" "FILES" ${ARGN})
  if(COWKIT_QT_MAJOR EQUAL 6)
    qt_add_resources(${target} ${name} PREFIX ${ARG_PREFIX} BASE ${ARG_BASE} FILES ${ARG_FILES})
  else()
    set(_qrc "${CMAKE_CURRENT_BINARY_DIR}/${name}.qrc")
    set(_text "<RCC><qresource prefix=\"${ARG_PREFIX}\">\n")
    foreach(_file ${ARG_FILES})
      file(RELATIVE_PATH _alias "${CMAKE_CURRENT_SOURCE_DIR}/${ARG_BASE}" "${CMAKE_CURRENT_SOURCE_DIR}/${_file}")
      string(APPEND _text "  <file alias=\"${_alias}\">${CMAKE_CURRENT_SOURCE_DIR}/${_file}</file>\n")
    endforeach()
    string(APPEND _text "</qresource></RCC>\n")
    file(WRITE "${_qrc}" "${_text}")
    qt5_add_resources(_rcc_sources "${_qrc}")
    target_sources(${target} PRIVATE ${_rcc_sources})
  endif()
endfunction()

# Warnings are shown, not hidden.
function(cowkit_warnings target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W3 /utf-8)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra)
  endif()
endfunction()

if(COWKIT_QT OR COWKIT_ORIGINALS OR COWKIT_MOTIF OR (COWKIT_WIN32 AND WIN32))
  find_package(${_ckQt} REQUIRED COMPONENTS Core Gui Widgets)
endif()

# ---- cowkit_juce: JUCE's names (Raw Material Software), no JUCE code; folders as JUCE's modules ----
if(COWKIT_JUCE)
  add_library(cowkit_juce STATIC
    cowkit_juce/juce_audio_basics/midi/MidiMessage.cpp
    cowkit_juce/juce_audio_basics/midi/MidiBuffer.cpp
    cowkit_juce/juce_audio_basics/midi/MidiKeyboardState.cpp
    cowkit_juce/juce_audio_basics/midi/MidiRPNDetector.cpp
    cowkit_juce/juce_audio_basics/mpe/MPEZoneLayout.cpp
    cowkit_juce/juce_audio_plugin_client/VST3/VST3WrapperState.cpp
    cowkit_juce/juce_core/text/NaturalStringCompare.cpp
    cowkit_juce/juce_core/time/Time.cpp
    cowkit_juce/juce_core/system/SystemStats.cpp
    cowkit_juce/juce_audio_devices/midi_io/MidiMessageCollector.cpp
  )
  target_include_directories(cowkit_juce PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
  target_compile_features(cowkit_juce PUBLIC cxx_std_17)
  if(WIN32)
    target_link_libraries(cowkit_juce PRIVATE dbghelp)   # 0.35.0: SystemStats::getStackBacktrace (SymFromAddr)
  endif()
  cowkit_warnings(cowkit_juce)

  # the _qt half (until 0.15.2 cowkit_gui): things JUCE has and Qt does not that need Qt's own
  # types -- QPainterPath, QWidget, QColor, QFont
  if(COWKIT_QT AND COWKIT_QT_MAJOR EQUAL 6)
    add_library(cowkit_juce_qt STATIC
      cowkit_juce/juce_core/files/FileFunctions_qt.cpp
      cowkit_juce/juce_core/memory/MemoryBlockFunctions_qt.cpp
      cowkit_juce/juce_core/network/URL_qt.cpp
      cowkit_juce/juce_core/threads/Process_qt.cpp
      cowkit_juce/juce_core/zip/ZipFile_qt.cpp
      cowkit_juce/juce_core/text/StringFunctions_qt.cpp
      cowkit_juce/juce_graphics/colour/ColourFunctions_qt.cpp
      cowkit_juce/juce_graphics/contexts/GraphicsFunctions_qt.cpp
      cowkit_juce/juce_graphics/effects/DropShadow_qt.cpp
      cowkit_juce/juce_graphics/fonts/GlyphArrangement_qt.cpp
      cowkit_juce/juce_graphics/geometry/PathFunctions_qt.cpp
      cowkit_juce/juce_gui_basics/buttons/Button_qt.cpp
      cowkit_juce/juce_gui_basics/buttons/HyperlinkButton_qt.cpp
      cowkit_juce/juce_gui_basics/buttons/ShapeButton_qt.cpp
      cowkit_juce/juce_gui_basics/components/ComponentColours_qt.cpp
      cowkit_juce/juce_gui_basics/components/ComponentFunctions_qt.cpp
      cowkit_juce/juce_gui_basics/desktop/Displays_qt.cpp
      cowkit_juce/juce_gui_basics/drawables/Drawable_qt.cpp
      cowkit_juce/juce_gui_basics/keyboard/KeyPress_qt.cpp
      cowkit_juce/juce_gui_basics/keyboard/ModifierKeys_qt.cpp
      cowkit_juce/juce_gui_basics/layout/ScrollBar_qt.cpp
      cowkit_juce/juce_gui_basics/layout/Viewport_qt.cpp
      cowkit_juce/juce_gui_basics/layout/ComponentBoundsConstrainer_qt.cpp
      cowkit_juce/juce_gui_basics/layout/ResizableCornerComponent_qt.cpp
      cowkit_juce/juce_gui_basics/lookandfeel/LookAndFeel_qt.cpp
      cowkit_juce/juce_gui_basics/mouse/FileDragAndDropTarget_qt.cpp
      cowkit_juce/juce_gui_basics/mouse/MouseInputSource_qt.cpp
      cowkit_juce/juce_gui_basics/widgets/Slider_qt.cpp
      cowkit_juce/juce_gui_basics/widgets/Label_qt.cpp
      cowkit_juce/juce_gui_basics/widgets/ComboBox_qt.cpp
      cowkit_juce/juce_gui_basics/lookandfeel/LookAndFeel_V4_qt.cpp
      cowkit_juce/juce_gui_basics/windows/CallOutBox_qt.cpp
    )
    target_include_directories(cowkit_juce_qt PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
    target_compile_features(cowkit_juce_qt PUBLIC cxx_std_17)
    target_link_libraries(cowkit_juce_qt PUBLIC cowkit_juce ${_ckQt}::Core ${_ckQt}::Gui ${_ckQt}::Widgets)
    # (0.25.0: URL::readEntireTextStream reads with Qt's network access)
    find_package(${_ckQt} REQUIRED COMPONENTS Network)
    target_link_libraries(cowkit_juce_qt PRIVATE ${_ckQt}::Network)
    if(WIN32)
      target_link_libraries(cowkit_juce_qt PRIVATE shell32)   # 0.17.0: revealToUser (SHOpenFolderAndSelectItems)
    elseif(APPLE)
      # (0.36.0: JUCE's ComponentPeer::setConstrainer for a Qt window on macOS, through its NSWindow's delegate)
      target_sources(cowkit_juce_qt PRIVATE cowkit_juce/juce_gui_basics/native/NativeWindowConstrainer_mac.mm)
      target_link_libraries(cowkit_juce_qt PRIVATE "-framework AppKit")
    endif()
    cowkit_warnings(cowkit_juce_qt)
    if(NOT MSVC)
      # (0.14.2: JUCE's getDoubleValue gives NaN and infinity for "nan" / "inf". A program that builds CowKit
      # with -ffast-math (Vital does) would have GCC turn infinity into the largest finite number here, so
      # this one file keeps the infinities)
      set_source_files_properties(cowkit_juce/juce_core/text/StringFunctions_qt.cpp PROPERTIES COMPILE_OPTIONS
                                  "-fno-finite-math-only")
    endif()
  endif()
endif()

if(COWKIT_JUCE AND COWKIT_QT AND NOT COWKIT_QT_MAJOR EQUAL 6)
  message(STATUS "cowkit_juce_qt: Qt 6 only (QMouseEvent::position, QList as QVector ...) -- left out with Qt 5")
endif()

# ---- cowkit_juce_audio_devices (0.35.0): JUCE's AudioDeviceManager, AudioIODevice(Type), MidiInput,
# AudioSourcePlayer, AudioAppComponent, ChangeBroadcaster. Sound cards through RtAudio 6.0.1 and MIDI ports through
# RtMidi 6.0.0 (Gary P. Scavone, MIT-style licences; third_party/), with the drivers JUCE's standalone uses on each
# system: Windows WASAPI and DirectSound (no ASIO) and Windows MIDI; Linux ALSA (and JACK if its headers are
# there); macOS CoreAudio and CoreMIDI. ----
if(COWKIT_JUCE AND TARGET cowkit_juce_qt AND COWKIT_JUCE_AUDIO_DEVICES)   # (0.37.0: cowkit_juce_qt, so Qt 6)
  add_library(cowkit_rtaudio STATIC third_party/rtaudio-6.0.1/RtAudio.cpp)
  add_library(cowkit_rtmidi STATIC third_party/rtmidi-6.0.0/RtMidi.cpp)
  target_include_directories(cowkit_rtaudio PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/third_party/rtaudio-6.0.1)
  target_include_directories(cowkit_rtmidi PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/third_party/rtmidi-6.0.0)
  target_compile_features(cowkit_rtaudio PUBLIC cxx_std_17)
  target_compile_features(cowkit_rtmidi PUBLIC cxx_std_17)
  find_package(Threads REQUIRED)
  if(WIN32)
    # (NOMINMAX: windows.h's min / max macros kept out, as in the rest of CowKit; the two libraries do not use them)
    target_compile_definitions(cowkit_rtaudio PRIVATE __WINDOWS_WASAPI__ __WINDOWS_DS__ NOMINMAX)
    target_link_libraries(cowkit_rtaudio PRIVATE ole32 winmm ksuser mfplat mfuuid wmcodecdspuuid dsound)
    target_compile_definitions(cowkit_rtmidi PRIVATE __WINDOWS_MM__ NOMINMAX)
    target_link_libraries(cowkit_rtmidi PRIVATE winmm)
  elseif(APPLE)
    target_compile_definitions(cowkit_rtaudio PRIVATE __MACOSX_CORE__)
    target_link_libraries(cowkit_rtaudio PRIVATE "-framework CoreAudio" "-framework CoreFoundation")
    target_compile_definitions(cowkit_rtmidi PRIVATE __MACOSX_CORE__)
    target_link_libraries(cowkit_rtmidi PRIVATE "-framework CoreMIDI" "-framework CoreAudio" "-framework CoreFoundation")
  else()
    find_package(ALSA REQUIRED)
    target_compile_definitions(cowkit_rtaudio PRIVATE __LINUX_ALSA__)
    target_link_libraries(cowkit_rtaudio PRIVATE ALSA::ALSA Threads::Threads)
    target_compile_definitions(cowkit_rtmidi PRIVATE __LINUX_ALSA__)
    target_link_libraries(cowkit_rtmidi PRIVATE ALSA::ALSA Threads::Threads)
    find_package(PkgConfig QUIET)
    if(PKG_CONFIG_FOUND)
      pkg_check_modules(COWKIT_JACK QUIET IMPORTED_TARGET jack)
    endif()
    if(COWKIT_JACK_FOUND)
      target_compile_definitions(cowkit_rtaudio PRIVATE __UNIX_JACK__)
      target_link_libraries(cowkit_rtaudio PRIVATE PkgConfig::COWKIT_JACK)
      target_compile_definitions(cowkit_rtmidi PRIVATE __UNIX_JACK__ JACK_HAS_PORT_RENAME)
      target_link_libraries(cowkit_rtmidi PRIVATE PkgConfig::COWKIT_JACK)
      message(STATUS "CowKit: RtAudio and RtMidi with JACK")
    else()
      message(STATUS "CowKit: RtAudio and RtMidi without JACK (no jack.pc found)")
    endif()
  endif()

  cowkit_warnings(cowkit_rtaudio)
  cowkit_warnings(cowkit_rtmidi)

  add_library(cowkit_juce_audio_devices STATIC
    cowkit_juce/juce_audio_devices/audio_io/AudioDeviceManager_qt.cpp
    cowkit_juce/juce_audio_devices/audio_io/AudioIODeviceType_qt.cpp
    cowkit_juce/juce_audio_devices/midi_io/MidiDevices_qt.cpp
    cowkit_juce/juce_audio_devices/sources/AudioSourcePlayer_qt.cpp
    cowkit_juce/juce_audio_utils/gui/AudioAppComponent_qt.cpp
    cowkit_juce/juce_audio_utils/gui/AudioDeviceSelectorComponent_qt.cpp
    cowkit_juce/juce_events/broadcasters/ChangeBroadcaster_qt.cpp
  )
  target_include_directories(cowkit_juce_audio_devices PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
  target_compile_features(cowkit_juce_audio_devices PUBLIC cxx_std_17)
  target_link_libraries(cowkit_juce_audio_devices PUBLIC cowkit_juce cowkit_juce_qt ${_ckQt}::Core ${_ckQt}::Widgets
                        PRIVATE cowkit_rtaudio cowkit_rtmidi)
  cowkit_warnings(cowkit_juce_audio_devices)
endif()

# ---- cowkit_originals (until 0.15.2 cowkit_ui; CowKit 0.3.0, requested by Forrest Cowcat): Forrest
# Cowcat's own Qt interface parts, first written in his Consed Qt port (Cowcat Blue, the Glass theme,
# the performance display, the HDR switch) and his Vital Qt port (the widget-tree input, the window
# visibility). Folders by purpose: theme, settings, rhi, window, input. ----
# 0.38.07, requested by Forrest Cowcat: sound out, one interface (cowkit_originals/audio/SoundSink.h) over WASAPI (Windows),
# AAudio (Android 8.0 and later) and ALSA (Linux: sudo apt install libasound2-dev).  No Qt: a library of its own
option(COWKIT_SOUND "Build cowkit_sound alone (no Qt; comes with COWKIT_ORIGINALS anyway)" OFF)
if(COWKIT_SOUND OR COWKIT_ORIGINALS)
  add_library(cowkit_sound STATIC cowkit_originals/audio/WasapiSink.cpp cowkit_originals/audio/AlsaSink.cpp cowkit_originals/audio/PulseStream.cpp
    cowkit_originals/audio/AaudioSink.cpp)   # each is empty on the others' systems
  add_library(CowKit::Sound ALIAS cowkit_sound)
  target_compile_features(cowkit_sound PUBLIC cxx_std_14)
  target_include_directories(cowkit_sound PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/cowkit_originals/audio")
  cowkit_warnings(cowkit_sound)
  if(WIN32)
    target_link_libraries(cowkit_sound PUBLIC ole32)
  elseif(ANDROID)
    target_link_libraries(cowkit_sound PUBLIC aaudio)   # minSdkVersion 26 or more
  elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    find_package(ALSA QUIET)
    if(ALSA_FOUND)
      target_compile_definitions(cowkit_sound PRIVATE COWKIT_HAVE_ALSA)
      target_link_libraries(cowkit_sound PUBLIC ALSA::ALSA)
    else()
      message(STATUS "CowKit: no alsa-lib (sudo apt install libasound2-dev): AlsaSink says so when it is opened")
    endif()
  endif()
  if(COWKIT_BUILD_TESTS AND NOT ANDROID)
    enable_testing()
    find_package(Threads REQUIRED)
    if(WIN32 OR CMAKE_SYSTEM_NAME STREQUAL "Linux")
      add_executable(cowkit_sound_smoke cowkit_originals/tests/sound_sink_smoke.cpp)
      target_link_libraries(cowkit_sound_smoke PRIVATE cowkit_sound Threads::Threads)
      cowkit_warnings(cowkit_sound_smoke)
      add_test(NAME cowkit_sound_smoke COMMAND cowkit_sound_smoke)
    endif()
    set(COWKIT_AAUDIO_INCLUDE "" CACHE PATH "Folder with aaudio/AAudio.h (the NDK's sysroot/usr/include): AaudioSink against a stand-in for a phone")
    if(COWKIT_AAUDIO_INCLUDE AND NOT WIN32)
      add_executable(cowkit_aaudio_test cowkit_originals/tests/aaudio_stand_in_test.cpp cowkit_originals/tests/sound_sink_smoke.cpp
        cowkit_originals/audio/AaudioSink.cpp)
      target_include_directories(cowkit_aaudio_test SYSTEM PRIVATE "${COWKIT_AAUDIO_INCLUDE}")
      target_compile_definitions(cowkit_aaudio_test PRIVATE COWKIT_AAUDIO_STAND_IN COWKIT_SOUND_STAND_IN)
      if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")   # clang knows these; a function-like macro cannot be a definition of CMake's
        target_compile_options(cowkit_aaudio_test PRIVATE -D_Nonnull= -D_Nullable= -D_Null_unspecified= "-D__INTRODUCED_IN(x)=")
      endif()
      target_link_libraries(cowkit_aaudio_test PRIVATE Threads::Threads)
      cowkit_warnings(cowkit_aaudio_test)
      add_test(NAME cowkit_aaudio_test COMMAND cowkit_aaudio_test)
    endif()
  endif()
endif()

if(COWKIT_ORIGINALS)
  add_library(cowkit_originals STATIC
    cowkit_originals/settings/UiSettings_qt.cpp
    cowkit_originals/theme/UiTheme_qt.cpp
    cowkit_originals/theme/UiFontPreference_qt.cpp   # 0.16.6
    cowkit_originals/app/appLog_qt.cpp               # 0.16.6
    cowkit_originals/app/appHomeAppData.cpp          # 0.16.6
    cowkit_originals/process/WslRunner_qt.cpp        # 0.16.8
    cowkit_originals/app/CrashReport.cpp             # 0.37.30.01, from Nestopia Qt (no Qt; Windows only, elsewhere it does nothing)
    # 0.37.35.02, from Nestopia Qt (requested by Forrest Cowcat: what the original's Win32 had and Qt has not)
    cowkit_originals/dialog/DialogUnits_qt.cpp       # Windows' dialog units (DLU) for rc2ui's .ui files
    cowkit_originals/dialog/ColorDialog_qt.cpp       # Windows' ChooseColor (elsewhere QColorDialog)
    cowkit_originals/input/KeyMessages_qt.cpp        # the keyboard from WM_INPUT / WM_KEY*, at DirectInput codes (KeyCodes.h)
    cowkit_originals/process/CpuScheduling.cpp       # EcoQoS off, the fast cores of a hybrid CPU
    cowkit_originals/win32res/ResourceDll.cpp        # 0.37.35.03: a resource-only DLL's dialogs, menus, strings, read from the file (Qt Core)
    # 0.37.35.55.03, from Nestopia Qt 1.540.102 (requested by Forrest Cowcat), plain C++
    cowkit_originals/audio/OnsetBeatDetector.cpp     # a song's beat from its loudness, a number a frame
    cowkit_originals/midi/DjDeckMidi.cpp             # one deck of a DJ controller (a DDJ-FLX4's numbers): MIDI to actions
    cowkit_originals/rhi/rhiHdrBrightness_qt.cpp     # the picture brightness kept twice, HDR on / HDR off
    cowkit_originals/settings/PortableSettings_qt.cpp   # 0.37.35.55.05, from Nestopia Qt: where a program keeps its settings
  )
  target_link_libraries(cowkit_originals PUBLIC cowkit_sound)   # 0.38.07: WasapiSink is there now, with its brothers
  # (0.16.15) these three use Qt 6's API (QMouseEvent::position, QNativeInterface ...): with Qt 5
  # they are left out (README.md, "Qt 5")
  if(COWKIT_QT_MAJOR EQUAL 6)
    target_sources(cowkit_originals PRIVATE
      cowkit_originals/rhi/rhiCornerSwitch_qt.cpp
      cowkit_originals/rhi/rhiPerfOverlay_qt.cpp
      cowkit_originals/rhi/rhiHdrDecide_qt.cpp       # 0.37.35.55.04: RhiHdrQt (no QRhi: out of rhiHdr_qt.cpp)
      cowkit_originals/rhi/rhiSwitchReveal_qt.cpp    # 0.37.35.55.05, from Nestopia Qt: the switches fading in near the mouse
      cowkit_originals/dj/CdjTempoPanel_qt.cpp       # 0.37.35.55.05, from Nestopia Qt: a CDJ's tempo section, a window
      cowkit_originals/window/NativeWindowVisibility_qt.cpp
      cowkit_originals/window/WindowDrops_qt.cpp)    # 0.37.30.01, from Nestopia Qt
  else()
    message(STATUS "cowkit_originals (Qt 5): rhiCornerSwitch_qt, rhiPerfOverlay_qt, NativeWindowVisibility_qt left out (Qt 6 only)")
  endif()
  target_include_directories(cowkit_originals PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
  # isNativeWindowVisibleQt (0.11.0): on Windows it needs dwmapi (cloaked windows). On Linux it asks
  # the X server through Qt's own X11 connection, so it needs libxcb's header and library; without
  # them it is built anyway and answers "visible" (it cannot tell), as on Wayland.
  if(WIN32)
    target_link_libraries(cowkit_originals PRIVATE dwmapi dbghelp comdlg32 user32)   # dbghelp: CrashReport (0.37.30.01); comdlg32: ColorDialog_qt, user32: KeyMessages_qt (0.37.35.02)
  elseif(UNIX AND NOT APPLE)
    find_path(COWKIT_XCB_INCLUDE_DIR xcb/xcb.h)
    find_library(COWKIT_XCB_LIBRARY xcb)
    if(COWKIT_XCB_INCLUDE_DIR AND COWKIT_XCB_LIBRARY)
      target_include_directories(cowkit_originals PRIVATE ${COWKIT_XCB_INCLUDE_DIR})
      target_link_libraries(cowkit_originals PRIVATE ${COWKIT_XCB_LIBRARY})
      target_compile_definitions(cowkit_originals PRIVATE COWKIT_ORIGINALS_XCB)
    else()
      message(STATUS "cowkit_originals: no libxcb -- isNativeWindowVisibleQt cannot tell, answers visible")
    endif()
  endif()
  target_compile_features(cowkit_originals PUBLIC cxx_std_17)
  target_link_libraries(cowkit_originals PUBLIC ${_ckQt}::Core ${_ckQt}::Gui ${_ckQt}::Widgets)
  # WidgetTreeInputQt (0.8.0) uses Qt's private QApplicationPrivate::setActiveWindow, so it is built
  # when this Qt has its private headers (the Qt installer's and a Qt built from source do; some Linux
  # distributions put them in a package of their own). COWKIT_ORIGINALS_WIDGET_TREE_INPUT tells whoever
  # uses cowkit_originals whether it is there.
  # 0.19.0: from Qt 6.5 on only. QApplicationPrivate::setActiveWindow came in 6.5, when the public
  # QApplication::setActiveWindow was deprecated; with Qt 6.4's private headers installed the file did not
  # compile (found by Forrest Cowcat; it was so since 0.8.0).
  # (Consed line 0.16.15: Qt 6 only: it is the Qt 6 private API; with Qt 5 it is left out)
  set(_cowkit_widget_tree_input_min_qt 6.5)
  set(_cowkit_has_widgets_private OFF)
  if(NOT COWKIT_QT_MAJOR EQUAL 6)
    message(STATUS "cowkit_originals: WidgetTreeInputQt left out (Qt 6 only)")
  elseif(${_ckQt}_VERSION VERSION_LESS _cowkit_widget_tree_input_min_qt)
    message(STATUS "cowkit_originals: WidgetTreeInputQt left out (needs Qt ${_cowkit_widget_tree_input_min_qt} or later, this is ${${_ckQt}_VERSION})")
  else()
    find_package(${_ckQt} QUIET COMPONENTS WidgetsPrivate)
  endif()
  if(COWKIT_QT_MAJOR EQUAL 6 AND NOT ${_ckQt}_VERSION VERSION_LESS _cowkit_widget_tree_input_min_qt AND TARGET ${_ckQt}::WidgetsPrivate)
    # (some Qt packages define the target without shipping the headers: look for the one we need, where
    # this Qt keeps its headers)
    if(EXISTS "${QT6_INSTALL_PREFIX}/${QT6_INSTALL_HEADERS}/QtWidgets/${${_ckQt}_VERSION}/QtWidgets/private/qapplication_p.h")
      set(_cowkit_has_widgets_private ON)
    endif()
  endif()
  if(_cowkit_has_widgets_private)
    # (Vital 0.37.4, in the trunk since 0.38.00: WidgetPainting_qt too -- it uses the private QWidgetPrivate)
    target_sources(cowkit_originals PRIVATE cowkit_originals/input/WidgetTreeInput_qt.cpp
                   cowkit_originals/input/WidgetPainting_qt.cpp)
    target_link_libraries(cowkit_originals PRIVATE ${_ckQt}::WidgetsPrivate)
    target_compile_definitions(cowkit_originals PUBLIC COWKIT_ORIGINALS_WIDGET_TREE_INPUT)
    set(COWKIT_ORIGINALS_WIDGET_TREE_INPUT ON)
  else()
    if(COWKIT_QT_MAJOR EQUAL 6 AND NOT ${_ckQt}_VERSION VERSION_LESS _cowkit_widget_tree_input_min_qt)
      message(STATUS "cowkit_originals: WidgetTreeInputQt left out (this Qt has no WidgetsPrivate headers)")
    endif()
    set(COWKIT_ORIGINALS_WIDGET_TREE_INPUT OFF)
  endif()
  if(NOT PROJECT_IS_TOP_LEVEL)
    set(COWKIT_ORIGINALS_WIDGET_TREE_INPUT ${COWKIT_ORIGINALS_WIDGET_TREE_INPUT} PARENT_SCOPE)
  endif()
  if(WIN32)
    target_link_libraries(cowkit_originals PRIVATE pdh)   # the GPU load (rhiPerfOverlay_qt.cpp)
  endif()

  # rhi_qt5 (from the Consed Qt port 29.1.0.19): RhiWidgetQt5, GPU drawing in widgets with Qt 5.15.2
  # patched with not_cowkit's not_cowkit_qtbase/5.15.2 (public QRhi); left out by itself with another Qt
  if(COWKIT_QT_MAJOR EQUAL 5)
    add_subdirectory(cowkit_originals/rhi_qt5)
  endif()

  # The HDR window (rhiHdr_qt): QRhi, Qt 6.7 or later as in Consed (gui-private).
  if(${_ckQt}_VERSION VERSION_GREATER_EQUAL 6.7)
    set(_cowkit_rhi_default ON)
  else()
    set(_cowkit_rhi_default OFF)
  endif()
  option(COWKIT_ORIGINALS_RHI "cowkit_originals: the HDR window (needs Qt 6.7 or later)" ${_cowkit_rhi_default})
  if(COWKIT_ORIGINALS_RHI)
    if(${_ckQt}_VERSION VERSION_LESS 6.7)
      message(FATAL_ERROR "COWKIT_ORIGINALS_RHI needs Qt 6.7 or later (this is Qt ${${_ckQt}_VERSION})")
    endif()
    # [patched] CowKit 0.38.00: a package of its own from Qt 6.10 on; before that the target comes with Gui
    if(NOT TARGET ${_ckQt}::GuiPrivate)
      find_package(${_ckQt} REQUIRED COMPONENTS GuiPrivate)
    endif()
    target_sources(cowkit_originals PRIVATE cowkit_originals/rhi/rhiHdr_qt.cpp
      cowkit_originals/rhi/rhiShaderCache_qt.cpp    # 0.37.35.55.03, from Nestopia Qt: QRhi's pipeline cache in a file
      cowkit_originals/rhi/rhiSpriteLayer_qt.cpp)   # 0.37.35.55.05, from Nestopia Qt: pictures over a swap chain's frame
    target_link_libraries(cowkit_originals PRIVATE ${_ckQt}::GuiPrivate)
    target_compile_definitions(cowkit_originals PUBLIC COWKIT_ORIGINALS_RHI)
    # the shaders, compiled with qsb (README.md), as files: :/cowkit/rhi_qt/... (the resource path is
    # the same as before 0.16.0)
    cowkit_add_resources(cowkit_originals cowkit_originals_shaders
      PREFIX /cowkit/rhi_qt
      BASE cowkit_originals/rhi/rhi_qt
      FILES cowkit_originals/rhi/rhi_qt/drawingArea_qt.vert.qsb cowkit_originals/rhi/rhi_qt/rhiHdr_qt.frag.qsb)
  endif()

  # The Android parts (0.37.41.00, requested by Forrest Cowcat 2026-12-23: from the Android line of his
  # Consed Qt port, 29.3.0.28): a desktop for the program's windows, the touch screen as a mouse, zoom,
  # the UI size, a console, why Android ended the program, command-line programs out of the APK, the
  # start-up.  Qt 6 with its private Gui headers (QWindowSystemInterface, QHighDpiScaling).  ON by
  # default on Android only; elsewhere it builds the parts that need no Android (not the console, the
  # exit reasons and the start-up: they call Android through JNI) so that their test can run.
  if(ANDROID)
    set(_cowkit_android_default ON)
  else()
    set(_cowkit_android_default OFF)
  endif()
  option(COWKIT_ORIGINALS_ANDROID "cowkit_originals: the Android parts (Qt 6; elsewhere only what their test needs)" ${_cowkit_android_default})
  if(COWKIT_ORIGINALS_ANDROID)
    if(NOT COWKIT_QT_MAJOR EQUAL 6)
      message(FATAL_ERROR "COWKIT_ORIGINALS_ANDROID needs Qt 6 (this is Qt ${${_ckQt}_VERSION})")
    endif()
    # the private headers: a package of their own from Qt 6.10, part of Gui's before
    find_package(${_ckQt} QUIET COMPONENTS GuiPrivate)
    if(NOT TARGET ${_ckQt}::GuiPrivate)
      message(FATAL_ERROR "COWKIT_ORIGINALS_ANDROID needs Qt's private Gui headers (${_ckQt}::GuiPrivate)")
    endif()
    target_sources(cowkit_originals PRIVATE
      cowkit_originals/android/androidConfig_qt.cpp
      cowkit_originals/android/androidDesktop_qt.cpp
      cowkit_originals/android/androidInput_qt.cpp
      cowkit_originals/android/androidMiddleButton_qt.cpp
      cowkit_originals/android/androidZoom_qt.cpp
      cowkit_originals/android/androidInputAndroidZoom3dr_qt.cpp
      cowkit_originals/android/androidInputAndroidMiddleButton3dr_qt.cpp
      cowkit_originals/android/androidUiScale_qt.cpp
      cowkit_originals/android/androidWallpaper_qt.cpp
      cowkit_originals/android/androidSwapchain_qt.cpp
      cowkit_originals/android/androidTools_qt.cpp)
    if(ANDROID)
      target_sources(cowkit_originals PRIVATE
        cowkit_originals/android/androidConsole_qt.cpp
        cowkit_originals/android/androidExitInfo_qt.cpp
        cowkit_originals/android/androidStartup_qt.cpp)
      target_link_libraries(cowkit_originals PRIVATE log)
    endif()
    target_link_libraries(cowkit_originals PRIVATE ${_ckQt}::GuiPrivate)
    target_compile_definitions(cowkit_originals PUBLIC COWKIT_ORIGINALS_ANDROID)
    # the desktop's picture: :/cowkit/android/wallpaper_qt.png
    cowkit_add_resources(cowkit_originals cowkit_originals_android
      PREFIX /cowkit/android
      BASE cowkit_originals/android/res
      FILES cowkit_originals/android/res/wallpaper_qt.png)
  endif()

  # Windows 11's touches (win11_qt): Windows, Qt 6.7 or later.
  # (CowKit 0.16.4, from Consed 29.2.5.61 (requested by Forrest Cowcat): chosen at run
  # time -- the Windows 11 look on Windows 11, nothing on Windows 10 -- so it is on by default on
  # Windows with Qt 6.7 or later; until 0.16.3 off by default, and a program with it stopped on
  # Windows 10.)
  set(_cowkit_win11_default OFF)
  if(WIN32 AND ${_ckQt}_VERSION VERSION_GREATER_EQUAL 6.7)
    set(_cowkit_win11_default ON)
  endif()
  option(COWKIT_ORIGINALS_WIN11 "cowkit_originals: the Windows 11 look, chosen at run time (Windows, Qt 6.7 or later)" ${_cowkit_win11_default})
  if(COWKIT_ORIGINALS_WIN11)
    if(NOT WIN32 OR ${_ckQt}_VERSION VERSION_LESS 6.7)
      message(FATAL_ERROR "COWKIT_ORIGINALS_WIN11 is for Windows with Qt 6.7 or later")
    endif()
    target_sources(cowkit_originals PRIVATE cowkit_originals/window/win11_qt.cpp)
    target_link_libraries(cowkit_originals PRIVATE dwmapi)
    target_compile_definitions(cowkit_originals PUBLIC COWKIT_ORIGINALS_WIN11)
  endif()

  # Windows 7's touches (win7_qt; CowKit 0.16.15, from Consed 29.1.0.10, part 4): Aero glass, the
  # taskbar's busy progress, the jump list, each decided at run time.  Qt 5 on Windows only (Qt 5's
  # QtWinExtras; Qt 6 has none), so on by default there when this Qt 5 has WinExtras.
  set(_cowkit_win7_default OFF)
  if(WIN32 AND COWKIT_QT_MAJOR EQUAL 5)
    find_package(Qt5 QUIET COMPONENTS WinExtras)
    if(TARGET Qt5::WinExtras)
      set(_cowkit_win7_default ON)
    endif()
  endif()
  option(COWKIT_ORIGINALS_WIN7 "cowkit_originals: the Windows 7 touches, chosen at run time (Windows, Qt 5 with WinExtras)" ${_cowkit_win7_default})
  if(COWKIT_ORIGINALS_WIN7)
    if(NOT WIN32 OR NOT COWKIT_QT_MAJOR EQUAL 5)
      message(FATAL_ERROR "COWKIT_ORIGINALS_WIN7 is for Windows with Qt 5 (QtWinExtras)")
    endif()
    find_package(Qt5 REQUIRED COMPONENTS WinExtras)
    target_sources(cowkit_originals PRIVATE cowkit_originals/window/win7_qt.cpp)
    target_link_libraries(cowkit_originals PUBLIC Qt5::WinExtras)
    target_compile_definitions(cowkit_originals PUBLIC COWKIT_ORIGINALS_WIN7)
  endif()

  # slots (CowKit 0.16.4, from Consed 29.2.5.64, requested by Forrest Cowcat): AdSlotWidget,
  # MusicSlotWidget, adAndMusic_qt. They need Qt 6 Multimedia and Network, so they are on by default
  # only when CowKit is built by itself and this Qt has both; a project that has CowKit inside it
  # turns them on itself.
  # (Qt 6 only: they use Qt 6 Multimedia's QMediaPlayer / QAudioOutput, which Qt 5 does not have)
  set(_cowkit_slots_default OFF)
  if(COWKIT_QT_MAJOR EQUAL 6)
    find_package(${_ckQt} QUIET COMPONENTS Multimedia Network)
  endif()
  if(PROJECT_IS_TOP_LEVEL AND COWKIT_QT_MAJOR EQUAL 6 AND TARGET ${_ckQt}::Multimedia AND TARGET ${_ckQt}::Network)
    set(_cowkit_slots_default ON)
  endif()
  option(COWKIT_ORIGINALS_SLOTS "cowkit_originals: the slots (needs Qt 6 Multimedia and Network)" ${_cowkit_slots_default})
  if(COWKIT_ORIGINALS_SLOTS)
    if(NOT COWKIT_QT_MAJOR EQUAL 6)
      message(FATAL_ERROR "COWKIT_ORIGINALS_SLOTS needs Qt 6 (Qt 6 Multimedia)")
    endif()
    find_package(${_ckQt} REQUIRED COMPONENTS Multimedia Network)
    target_sources(cowkit_originals PRIVATE
      cowkit_originals/slots/adAndMusic_qt.cpp
      cowkit_originals/slots/AdFetcher_qt.cpp
      cowkit_originals/slots/AdSlotWidget_qt.cpp
      cowkit_originals/slots/MusicSlotWidget_qt.cpp
      # the headers too, so that AUTOMOC finds their Q_OBJECT classes
      cowkit_originals/slots/adAndMusic_qt.h
      cowkit_originals/slots/AdSlotWidget_qt.h
      cowkit_originals/slots/MusicSlotWidget_qt.h)
    set_target_properties(cowkit_originals PROPERTIES AUTOMOC ON)
    target_link_libraries(cowkit_originals PUBLIC ${_ckQt}::Multimedia ${_ckQt}::Network)
    target_compile_definitions(cowkit_originals PUBLIC COWKIT_ORIGINALS_SLOTS)
  endif()

  cowkit_warnings(cowkit_originals)
endif()

# ---- cowkit_motif (CowKit 0.16.3): Motif's / X's names, no Motif or X code; folders as Motif's
# own libraries: Xm (the widgets), Xt (the toolkit's types), Xlib (colors) ----
if(COWKIT_MOTIF)
  add_library(cowkit_motif STATIC
    cowkit_motif/Xlib/x11ColorNames_qt.cpp
    cowkit_motif/Xm/DrawingA_qt.cpp
    cowkit_motif/Xm/Form_qt.cpp
    cowkit_motif/Xm/ScrollBar_qt.cpp
    cowkit_motif/Xm/ScrolledW_qt.cpp
    # CowKit 0.16.4 (requested by Forrest Cowcat)
    cowkit_motif/Xlib/GC_qt.cpp
    cowkit_motif/Xlib/fixedFonts_qt.cpp
    cowkit_motif/Xm/MenuHelpWidget_qt.cpp
    cowkit_motif/Xm/Protocols_qt.cpp
    cowkit_motif/Xm/SameWidth_qt.cpp
    cowkit_motif/Xt/Resources_qt.cpp
  )
  # X's 9x15 and 7x13B as TrueType fonts (fixedFonts_qt.h): :/cowkit/motif/fonts/... (public
  # domain glyphs, kept in CowKit by Forrest Cowcat's choice: cowkit_motif/Xlib/fonts/NOTICE.txt)
  cowkit_add_resources(cowkit_motif cowkit_motif_fonts
    PREFIX /cowkit/motif/fonts
    BASE cowkit_motif/Xlib/fonts
    FILES cowkit_motif/Xlib/fonts/CowKit9x15.ttf cowkit_motif/Xlib/fonts/CowKit7x13B.ttf)
  target_include_directories(cowkit_motif PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
  target_compile_features(cowkit_motif PUBLIC cxx_std_17)
  target_link_libraries(cowkit_motif PUBLIC ${_ckQt}::Core ${_ckQt}::Gui ${_ckQt}::Widgets)
  cowkit_warnings(cowkit_motif)
endif()
# 0.37.35.04 (requested by Forrest Cowcat): the half without Qt, for native Win32 programs
option(COWKIT_MOTIF_CORE "Build cowkit_motif_core / _xcanvas: what Motif, Xt and Xlib have and Win32 does not (no Qt)" OFF)
if(COWKIT_MOTIF_CORE)
  include(cowkit_motif/cowkit_motif_core.cmake)
endif()

# ---- cowkit_posix (CowKit 0.16.6): POSIX's names, no POSIX, MinGW or Consed code; folders by
# what they stand for: msvc (headers MSVC lacks), stdio, process ----
if(COWKIT_POSIX)
  add_library(cowkit_posix STATIC cowkit_posix/process/killListOfProcessesAndDescendants.cpp)   # (Windows only inside)
  target_include_directories(cowkit_posix PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
  target_compile_features(cowkit_posix PUBLIC cxx_std_17)
  cowkit_warnings(cowkit_posix)
  # The headers MSVC lacks (unistd.h, strings.h) and msvcPosix.h forced into every file, for a
  # program whose POSIX sources compile unchanged with MSVC. Off by default: they define macros
  # (off_t, strcasecmp, popen ...) in every file of whoever links cowkit_posix. unistd.h includes
  # the program's getopt.h unless COWKIT_POSIX_NO_GETOPT is defined.
  option(COWKIT_POSIX_MSVC_HEADERS "cowkit_posix: unistd.h, strings.h and the forced msvcPosix.h for MSVC" OFF)
  if(COWKIT_POSIX_MSVC_HEADERS AND MSVC)
    target_include_directories(cowkit_posix INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/cowkit_posix/msvc)
    target_compile_options(cowkit_posix INTERFACE "/FI${CMAKE_CURRENT_SOURCE_DIR}/cowkit_posix/msvc/msvcPosix.h")
  endif()
endif()

# ---- cowkit_posix/prelude (CowKit 0.37.2, built here from 0.37.4, requested by Forrest Cowcat): the
# Motif line's MSVC POSIX prelude -- the POSIX headers MSVC lacks (unistd.h, pthread.h, dirent.h,
# regex.h, pwd.h ...) and their code; cowkit_posix_prelude.h maps the POSIX / C names MSVC warns
# about (C4996) to the safe ones.  Windows only.  Built when asked, or when cowkit_x11 needs it.
#   cowkit_posix_prelude         STATIC: the code; its include folder for whoever links it
#   cowkit_posix_prelude_forced  INTERFACE: the same + cowkit_posix_prelude.h forced into every file
#                                (MSVC /FI), for a program whose POSIX sources compile unchanged
# (Until 0.37.3 the Consed Motif tree built these three files itself as cowkit_posix_compat.)
option(COWKIT_POSIX_PRELUDE "Build cowkit_posix/prelude: the POSIX prelude for MSVC and, from 0.37.37.00, MinGW-w64 (Windows only)" OFF)
option(COWKIT_X11 "Build cowkit_x11: libX11 with no X server, on Qt 6 (needs COWKIT_X11_LIBX11_DIR)" OFF)
if(WIN32 AND (COWKIT_POSIX_PRELUDE OR COWKIT_X11))
  add_library(cowkit_posix_prelude STATIC
    cowkit_posix/prelude/src/pthread_compat.cpp
    cowkit_posix/prelude/src/posix_files_compat.cpp
    cowkit_posix/prelude/src/posix_win32_compat.cpp
    cowkit_posix/prelude/src/posix_text_compat.cpp)   # [patched] 0.37.23.05: fnmatch, strptime (found porting XEphem)
  target_include_directories(cowkit_posix_prelude PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/cowkit_posix/prelude/include)
  # [patched] 0.37.23.07 (XEphem): C++17 like the rest of CowKit (0.37.23.06 asked for C++20 here,
  # for std::atomic_ref; pthread_compat.cpp no longer uses it)
  target_compile_features(cowkit_posix_prelude PRIVATE cxx_std_17)
  if(MSVC)
    target_compile_options(cowkit_posix_prelude PRIVATE /W4 /utf-8)
  else()
    target_compile_options(cowkit_posix_prelude PRIVATE -Wall -Wextra)
  endif()
  add_library(cowkit_posix_prelude_forced INTERFACE)
  target_link_libraries(cowkit_posix_prelude_forced INTERFACE cowkit_posix_prelude)
  if(MSVC)
    target_compile_options(cowkit_posix_prelude_forced INTERFACE
        "/FI${CMAKE_CURRENT_SOURCE_DIR}/cowkit_posix/prelude/include/cowkit_posix_prelude.h")
  else()
    target_compile_options(cowkit_posix_prelude_forced INTERFACE
        -include ${CMAKE_CURRENT_SOURCE_DIR}/cowkit_posix/prelude/include/cowkit_posix_prelude.h)
  endif()
  # [patched] 0.37.37.00, requested by Forrest Cowcat (2026-12-22 20:51 "你知道我说的 要补的是 mingw支持吧"): MinGW-w64
  # (x64 and i686; gcc's win32 and posix thread models).  The prelude's headers pass on to MinGW-w64's own where it
  # has them (#include_next) and its code leaves out what MinGW-w64 has itself (dirent, sleep, basename, pthreads).
  # _FILE_OFFSET_BITS=64: off_t and fseeko 64-bit, as the prelude makes them for MSVC.  The Winsock / advapi32
  # libraries by name (MSVC finds them through the Windows SDK's default libraries).  The test runs under Wine too.
  if(MINGW)
    target_compile_definitions(cowkit_posix_prelude PUBLIC _FILE_OFFSET_BITS=64)
    target_link_libraries(cowkit_posix_prelude PUBLIC ws2_32 advapi32)
    add_executable(cowkit_posix_mingw_prelude_test cowkit_posix/tests/mingw_prelude_test.cpp)
    target_compile_features(cowkit_posix_mingw_prelude_test PRIVATE cxx_std_17)
    target_compile_options(cowkit_posix_mingw_prelude_test PRIVATE -Wall -Wextra)
    target_link_libraries(cowkit_posix_mingw_prelude_test PRIVATE cowkit_posix_prelude_forced pthread)
    target_link_options(cowkit_posix_mingw_prelude_test PRIVATE -static)
    enable_testing()
    add_test(NAME cowkit_posix_mingw_prelude_test COMMAND cowkit_posix_mingw_prelude_test)
  endif()
endif()

# [patched] 0.37.23.05, requested by Forrest Cowcat (found while porting XEphem): the prelude's fnmatch and
# strptime are plain C++, so they are checked where the C library has its own -- on Linux, against glibc
option(COWKIT_POSIX_TEXT_TEST "Linux: cowkit_posix_text_compat_test (the prelude's fnmatch / strptime against glibc's)" OFF)
if(COWKIT_POSIX_TEXT_TEST AND NOT WIN32)
  add_executable(cowkit_posix_text_compat_test cowkit_posix/tests/text_compat_test.cpp
    cowkit_posix/prelude/src/posix_text_compat.cpp)
  target_compile_options(cowkit_posix_text_compat_test PRIVATE -Wall -Wextra)
  add_test(NAME cowkit_posix_text_compat COMMAND cowkit_posix_text_compat_test)
  set_tests_properties(cowkit_posix_text_compat PROPERTIES PASS_REGULAR_EXPRESSION "TEXT_COMPAT_TEST RESULT: PASS")
endif()

# ---- cowkit_x11 (CowKit 0.37.2, built here from 0.37.4): libX11 with no X server (cowkit_x11.cmake) ----
if(COWKIT_X11)
  include(cowkit_x11/cowkit_x11.cmake)
endif()

# ---- cowkit_win32 (CowKit 0.16.8): files named after the Windows SDK header the API comes from
# (shlobj.h -> shlobj_qt.h); no Windows SDK or Consed code ----
if(COWKIT_WIN32 AND WIN32)
  add_library(cowkit_win32_qt STATIC cowkit_win32/shlobj_qt.cpp)
  target_include_directories(cowkit_win32_qt PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
  target_compile_features(cowkit_win32_qt PUBLIC cxx_std_17)
  # SHBrowseForFolderW / SHGetPathFromIDListW: shell32; CoTaskMemFree: ole32
  target_link_libraries(cowkit_win32_qt PUBLIC ${_ckQt}::Core ${_ckQt}::Widgets PRIVATE shell32 ole32)
  cowkit_warnings(cowkit_win32_qt)
elseif(COWKIT_WIN32)
  message(STATUS "cowkit_win32: Windows only -- nothing to build here")
endif()

# ---- cowkit_win32/xpthunk (CowKit 0.16.15, from part 4 of the Consed port): the Win32 functions
# Windows XP does not have, as an object library linked into each module that must load on XP.
# It defines the modules' __imp_ import slots; no Qt.  Independent of COWKIT_WIN32, so a build that
# only wants it needs no Qt: -DCOWKIT_WIN32=OFF -DCOWKIT_WIN32_XPTHUNK=ON
# 0.16.16 (part 6, requested by Forrest Cowcat, for the Qt 6 XP / Vista builds): also MSVC.  The
# slots are then in MASM (cowkit_win32/xpthunk/msvc/xpthunk_slots_<arch>.asm, made by gen_slots.py),
# and the functions Qt 6.12 adds are in.  On by default for MinGW only: an MSVC build turns it on
# itself (-DCOWKIT_WIN32_XPTHUNK=ON) when it is made for XP or Vista. ----
set(_cowkit_xpthunk_default OFF)
if(MINGW AND COWKIT_WIN32)
  set(_cowkit_xpthunk_default ON)
endif()
option(COWKIT_WIN32_XPTHUNK "cowkit_win32/xpthunk: Windows XP thunks (MinGW-w64 or MSVC, no Qt)" ${_cowkit_xpthunk_default})
if(COWKIT_WIN32_XPTHUNK)
  if(NOT MINGW AND NOT MSVC)
    message(FATAL_ERROR "cowkit_win32/xpthunk needs MinGW-w64 (GNU ld) or MSVC (with MASM)")
  endif()
  set(_cowkit_xpthunk_sources
    cowkit_win32/xpthunk/src/xpthunk_resolve.cpp
    cowkit_win32/xpthunk/src/xpthunk_kernel32.cpp
    cowkit_win32/xpthunk/src/xpthunk_sync.cpp
    cowkit_win32/xpthunk/src/xpthunk_threadpool.cpp
    cowkit_win32/xpthunk/src/xpthunk_user32.cpp
    cowkit_win32/xpthunk/src/xpthunk_shell32.cpp
    cowkit_win32/xpthunk/src/xpthunk_graphics.cpp
    cowkit_win32/xpthunk/src/xpthunk_iphlpapi.cpp
    cowkit_win32/xpthunk/src/xpthunk_winrt.cpp
    cowkit_win32/xpthunk/src/xpthunk_cng.cpp
    cowkit_win32/xpthunk/src/xpthunk_pdh.cpp
    cowkit_win32/xpthunk/src/xpthunk_avrt.cpp      # 0.37.35.01 (Qt Multimedia on XP)
    cowkit_win32/xpthunk/src/xpthunk_propsys.cpp   # 0.37.35.01
    cowkit_win32/xpthunk/src/xpthunk_mf.cpp        # 0.37.35.54 (Qt's FFmpeg plugin on XP)
    cowkit_win32/xpthunk/src/xpthunk_uiautomation.cpp
  )
  if(MINGW)
    list(APPEND _cowkit_xpthunk_sources cowkit_win32/xpthunk/src/xpthunk_msvcrt.cpp)
  else()
    # MSVC: the slots, from MASM (ml /safeseh for x86, ml64 for x64)
    enable_language(ASM_MASM)
    if(CMAKE_SIZEOF_VOID_P EQUAL 4)
      set(_cowkit_xpthunk_asm cowkit_win32/xpthunk/msvc/xpthunk_slots_x86.asm)
      set_source_files_properties(${_cowkit_xpthunk_asm} PROPERTIES COMPILE_OPTIONS /safeseh)
    else()
      set(_cowkit_xpthunk_asm cowkit_win32/xpthunk/msvc/xpthunk_slots_x64.asm)
    endif()
    list(APPEND _cowkit_xpthunk_sources ${_cowkit_xpthunk_asm})
  endif()
  add_library(cowkit_win32_xpthunk OBJECT ${_cowkit_xpthunk_sources})
  target_compile_features(cowkit_win32_xpthunk PRIVATE cxx_std_11)
  if(MSVC)
    # no C runtime of its own (/Zl: works with /MT and /MD), no exceptions, no RTTI, and no
    # thread-safe statics (they need TLS that XP does not give LoadLibrary'd DLLs)
    target_compile_options(cowkit_win32_xpthunk PRIVATE
      $<$<COMPILE_LANGUAGE:CXX>:/Zl /GR- /EHs-c- /Zc:threadSafeInit->)
    set_target_properties(cowkit_win32_xpthunk PROPERTIES COWKIT_NO_EXCEPTIONS ON)   # (0.37.1)
  else()
    target_compile_options(cowkit_win32_xpthunk PRIVATE -fno-exceptions -fno-rtti)
  endif()
  cowkit_warnings(cowkit_win32_xpthunk)
  # the test programs: call each thunked function; run them as they are and with
  # COWKIT_XPTHUNK_FALLBACK=1 (not QtTest programs: they have to start on XP with nothing but
  # themselves, so they are built whenever CowKit is built on its own, also without Qt).
  # xpthunk_test: Qt 5.15's set (0.16.15); xpthunk_qt6_test: what 0.16.16 added for Qt 6.
  if(PROJECT_IS_TOP_LEVEL)
    foreach(_t xpthunk_test xpthunk_qt6_test)
      add_executable(cowkit_win32_${_t} cowkit_win32/xpthunk/test/${_t}.cpp)
      if(_t STREQUAL "xpthunk_qt6_test")
        # (0.23.7) CreateFile2 / CopyFile2 / D3D12: in a file compiled for Windows 8 headers
        target_sources(cowkit_win32_${_t} PRIVATE cowkit_win32/xpthunk/test/xpthunk_qt6_test_win8.cpp)
      endif()
      target_link_libraries(cowkit_win32_${_t} PRIVATE cowkit_win32_xpthunk
        shell32 ole32 iphlpapi dwmapi psapi)
      if(MSVC)
        # the static C runtime, and an exe XP accepts (subsystem 5.01 for x86, 5.02 for x64)
        set_target_properties(cowkit_win32_${_t} PROPERTIES MSVC_RUNTIME_LIBRARY MultiThreaded)
        if(CMAKE_SIZEOF_VOID_P EQUAL 4)
          target_link_options(cowkit_win32_${_t} PRIVATE /SUBSYSTEM:CONSOLE,5.01)
        else()
          target_link_options(cowkit_win32_${_t} PRIVATE /SUBSYSTEM:CONSOLE,5.02)
        endif()
      else()
        target_link_options(cowkit_win32_${_t} PRIVATE -static)
      endif()
      cowkit_warnings(cowkit_win32_${_t})
      if(NOT CMAKE_CROSSCOMPILING)
        add_test(NAME cowkit_win32_${_t} COMMAND cowkit_win32_${_t})
        add_test(NAME cowkit_win32_${_t}_fallback COMMAND cowkit_win32_${_t})
        set_tests_properties(cowkit_win32_${_t}_fallback PROPERTIES ENVIRONMENT COWKIT_XPTHUNK_FALLBACK=1)
      endif()
    endforeach()
  endif()
endif()

# ---- cowkit_win32/versionhelpers_sp (CowKit 0.23.6, requested by Forrest Cowcat, for Consed's Qt 6
# Vista / XP builds): the lowest service pack a program for old Windows accepts (XP SP3, Server 2003 /
# XP x64 SP2, Vista / Server 2008 SP2), checked from the program's entry point, before the C runtime
# and Qt start, with a message box below it.  A static library with the check and both entry points
# (the linker takes only the one /ENTRY names); no Qt, no C runtime of its own.  Independent of
# COWKIT_WIN32 (needs no Qt): -DCOWKIT_WIN32=OFF -DCOWKIT_WIN32_SERVICEPACK=ON
# Use: link cowkit_win32_servicepack, define cowkitServicePackProgramName(), and
#   MSVC  /ENTRY:cowkitServicePackWinMainEntry  (or ...MainEntry for a console program)
#   MinGW -Wl,-e,cowkitServicePackWinMainEntry  (i686: _cowkitServicePackWinMainEntry)
# See cowkit_win32/versionhelpers_sp.h. ----
set(_cowkit_servicepack_default OFF)
# (0.37.1: and only when cowkit_win32 is built -- as xpthunk's default -- so a project that uses
# CowKit for other layers, like Vital, does not build it; it still turns on by itself)
if(WIN32 AND (MINGW OR MSVC) AND COWKIT_WIN32)
  set(_cowkit_servicepack_default ON)
endif()
option(COWKIT_WIN32_SERVICEPACK "cowkit_win32/versionhelpers_sp: service-pack check at the entry point (MinGW-w64 or MSVC, no Qt)" ${_cowkit_servicepack_default})
if(COWKIT_WIN32_SERVICEPACK)
  if(NOT MINGW AND NOT MSVC)
    message(FATAL_ERROR "cowkit_win32/versionhelpers_sp needs MinGW-w64 or MSVC")
  endif()
  add_library(cowkit_win32_servicepack STATIC
    cowkit_win32/versionhelpers_sp.h
    cowkit_win32/versionhelpers_sp.cpp
    cowkit_win32/versionhelpers_sp_winmain.cpp
    cowkit_win32/versionhelpers_sp_main.cpp
  )
  target_include_directories(cowkit_win32_servicepack PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
  target_compile_features(cowkit_win32_servicepack PRIVATE cxx_std_11)
  if(MSVC)
    # it runs before the C runtime has started: no C runtime of its own (/Zl), no exceptions, no
    # RTTI, and no /GS stack cookie (the C runtime sets the cookie up only after this code runs)
    target_compile_options(cowkit_win32_servicepack PRIVATE /Zl /GR- /EHs-c- /GS-)
    set_target_properties(cowkit_win32_servicepack PROPERTIES COWKIT_NO_EXCEPTIONS ON)   # (0.37.1)
  else()
    target_compile_options(cowkit_win32_servicepack PRIVATE -fno-exceptions -fno-rtti -fno-stack-protector)
  endif()
  cowkit_warnings(cowkit_win32_servicepack)
  if(PROJECT_IS_TOP_LEVEL)
    # versionhelpers_sp_entry_test: the console form (main) and the GUI form (WinMain); each checks
    # that the exe's entry point is versionhelpers_sp's and that the C runtime started after it
    foreach(_form console gui)
      set(_t cowkit_win32_versionhelpers_sp_entry_test_${_form})
      add_executable(${_t} cowkit_win32/tests/versionhelpers_sp_entry_test.cpp)
      target_link_libraries(${_t} PRIVATE cowkit_win32_servicepack)
      if(_form STREQUAL "gui")
        target_compile_definitions(${_t} PRIVATE COWKIT_SP_TEST_GUI)
        set_target_properties(${_t} PROPERTIES WIN32_EXECUTABLE ON)
        set(_entry cowkitServicePackWinMainEntry)
      else()
        set(_entry cowkitServicePackMainEntry)
      endif()
      if(MSVC)
        set_target_properties(${_t} PROPERTIES MSVC_RUNTIME_LIBRARY MultiThreaded)
        target_link_options(${_t} PRIVATE /ENTRY:${_entry})
      else()
        if(CMAKE_SIZEOF_VOID_P EQUAL 4)
          set(_entry _${_entry})
        endif()
        target_link_options(${_t} PRIVATE -static -Wl,-e,${_entry})
      endif()
      cowkit_warnings(${_t})
      if(NOT CMAKE_CROSSCOMPILING)
        add_test(NAME ${_t} COMMAND ${_t})
      endif()
    endforeach()
  endif()
endif()

# ---- tests: one program per library ----
# 0.38.07: cowkit_sound alone has its tests above and wants no Qt
if(COWKIT_BUILD_TESTS AND (NOT COWKIT_SOUND OR COWKIT_JUCE OR COWKIT_QT OR COWKIT_ORIGINALS OR COWKIT_MOTIF OR COWKIT_POSIX OR COWKIT_WIN32 OR COWKIT_X11))
  find_package(${_ckQt} REQUIRED COMPONENTS Test)
  enable_testing()
  # versionhelpers_sp's service-pack rule (CowKit 0.23.6): pure, no Windows calls, on every system
  add_executable(cowkit_win32_versionhelpers_sp_rule_test cowkit_win32/tests/versionhelpers_sp_rule_test.cpp)
  target_include_directories(cowkit_win32_versionhelpers_sp_rule_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
  cowkit_warnings(cowkit_win32_versionhelpers_sp_rule_test)
  add_test(NAME cowkit_win32_versionhelpers_sp_rule_test COMMAND cowkit_win32_versionhelpers_sp_rule_test)
  if(COWKIT_JUCE)
    add_executable(cowkit_juce_tests
      cowkit_juce/tests/main.cpp
      cowkit_juce/tests/midi_message_test.cpp
      cowkit_juce/tests/midi_buffer_test.cpp
      cowkit_juce/tests/midi_keyboard_state_test.cpp
      cowkit_juce/tests/midi_rpn_detector_test.cpp
      cowkit_juce/tests/mpe_zone_layout_test.cpp
      cowkit_juce/tests/audio_buffer_test.cpp
      cowkit_juce/tests/natural_string_compare_test.cpp
      cowkit_juce/tests/vst3_wrapper_state_test.cpp
      cowkit_juce/tests/midi_message_collector_test.cpp
      cowkit_juce/tests/system_stats_test.cpp
    )
    set_target_properties(cowkit_juce_tests PROPERTIES AUTOMOC ON)
    target_link_libraries(cowkit_juce_tests PRIVATE cowkit_juce ${_ckQt}::Test)
    cowkit_warnings(cowkit_juce_tests)
    add_test(NAME cowkit_juce_tests COMMAND cowkit_juce_tests)
    if(COWKIT_QT AND COWKIT_QT_MAJOR EQUAL 6)
      add_executable(cowkit_juce_qt_tests
        cowkit_juce/tests/qt/gui_main.cpp
        cowkit_juce/tests/qt/path_functions_test.cpp
        cowkit_juce/tests/qt/drawable_test.cpp
        cowkit_juce/tests/qt/component_colours_test.cpp
        cowkit_juce/tests/qt/colour_functions_test.cpp
        cowkit_juce/tests/qt/glyph_arrangement_test.cpp
        cowkit_juce/tests/qt/look_and_feel_test.cpp
        cowkit_juce/tests/qt/slider_test.cpp
        cowkit_juce/tests/qt/button_test.cpp
        cowkit_juce/tests/qt/graphics_functions_test.cpp
        cowkit_juce/tests/qt/listener_list_test.cpp
        cowkit_juce/tests/qt/string_functions_test.cpp
        cowkit_juce/tests/qt/component_hierarchy_test.cpp
        cowkit_juce/tests/qt/viewport_test.cpp
        cowkit_juce/tests/qt/component_bounds_constrainer_test.cpp
        cowkit_juce/tests/qt/file_functions_test.cpp
        cowkit_juce/tests/qt/mouse_input_source_test.cpp
        cowkit_juce/tests/qt/call_out_box_test.cpp
        cowkit_juce/tests/qt/file_drag_and_drop_target_test.cpp
        cowkit_juce/tests/qt/memory_block_functions_test.cpp
        cowkit_juce/tests/qt/url_test.cpp
        cowkit_juce/tests/qt/zip_file_test.cpp
        cowkit_juce/tests/qt/key_press_test.cpp
        cowkit_juce/tests/qt/widgets_test.cpp
      )
      set_target_properties(cowkit_juce_qt_tests PROPERTIES AUTOMOC ON)
      target_link_libraries(cowkit_juce_qt_tests PRIVATE cowkit_juce_qt ${_ckQt}::Test ${_ckQt}::Network)   # (0.25.0: URLTest's server)
      if(TARGET cowkit_juce_audio_devices)
        # (0.35.0: the sound card and MIDI classes, when built)
        target_sources(cowkit_juce_qt_tests PRIVATE cowkit_juce/tests/qt/audio_device_manager_test.cpp
                                                   cowkit_juce/tests/qt/audio_device_selector_test.cpp)
        target_compile_definitions(cowkit_juce_qt_tests PRIVATE COWKIT_TEST_AUDIO_DEVICES=1)
        target_link_libraries(cowkit_juce_qt_tests PRIVATE cowkit_juce_audio_devices)
      endif()
      cowkit_warnings(cowkit_juce_qt_tests)
      add_test(NAME cowkit_juce_qt_tests COMMAND cowkit_juce_qt_tests)
      set_tests_properties(cowkit_juce_qt_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    endif()
  endif()
  if(COWKIT_ORIGINALS)
    add_executable(cowkit_originals_tests
      cowkit_originals/tests/ui_main.cpp
      cowkit_originals/tests/ui_settings_test.cpp
      cowkit_originals/tests/ui_theme_test.cpp
      cowkit_originals/tests/cowcat_blue_test.cpp
      cowkit_originals/tests/ui_font_preference_test.cpp   # 0.16.6
      cowkit_originals/tests/app_home_test.cpp             # 0.16.6
      cowkit_originals/tests/app_log_test.cpp              # 0.16.6
      cowkit_originals/tests/wsl_runner_test.cpp           # 0.16.8
      cowkit_originals/tests/nestopia_parts_test.cpp       # 0.37.35.55.03
    )
    if(COWKIT_QT_MAJOR EQUAL 6)   # (0.16.15: the Qt 6-only parts' tests)
      target_sources(cowkit_originals_tests PRIVATE
        cowkit_originals/tests/corner_switch_test.cpp
        cowkit_originals/tests/perf_overlay_test.cpp
        cowkit_originals/tests/native_window_visibility_test.cpp)
    endif()
    if(COWKIT_ORIGINALS_WIDGET_TREE_INPUT)
      target_sources(cowkit_originals_tests PRIVATE cowkit_originals/tests/widget_tree_input_test.cpp
                     cowkit_originals/tests/widget_painting_test.cpp)
    endif()
    if(COWKIT_ORIGINALS_SLOTS)
      target_sources(cowkit_originals_tests PRIVATE cowkit_originals/tests/slots_test.cpp)
    endif()
    if(COWKIT_ORIGINALS_WIN7)
      target_sources(cowkit_originals_tests PRIVATE cowkit_originals/tests/win7_test.cpp)
    endif()
    set_target_properties(cowkit_originals_tests PROPERTIES AUTOMOC ON)
    target_link_libraries(cowkit_originals_tests PRIVATE cowkit_originals ${_ckQt}::Test)
    if(COWKIT_ORIGINALS_RHI)   # [patched] CowKit 0.38.00: nestopia_parts_test includes rhi/qrhi.h
      target_link_libraries(cowkit_originals_tests PRIVATE ${_ckQt}::GuiPrivate)
    endif()
    cowkit_warnings(cowkit_originals_tests)
    add_test(NAME cowkit_originals_tests COMMAND cowkit_originals_tests)
    if(WIN32)   # 0.37.35.55.07: WasapiSink on the default output, half a second of a quiet tone (no Qt)
      add_executable(cowkit_wasapi_smoke cowkit_originals/tests/wasapi_smoke.cpp cowkit_originals/audio/WasapiSink.cpp)
      target_link_libraries(cowkit_wasapi_smoke PRIVATE ole32)
      cowkit_warnings(cowkit_wasapi_smoke)
      add_test(NAME cowkit_wasapi_smoke COMMAND cowkit_wasapi_smoke)
    endif()
    set_tests_properties(cowkit_originals_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    # 0.37.41.00: the Android manifest script against stand-ins for Qt's templates (plain Python, any system)
    find_package(Python3 QUIET COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)
      add_test(NAME cowkit_android_manifest_test COMMAND Python3::Interpreter -I
               ${CMAKE_CURRENT_SOURCE_DIR}/cowkit_originals/tests/android_manifest_test.py
               ${CMAKE_CURRENT_SOURCE_DIR}/cowkit_originals/android/tools/make_android_manifest_qt.py)
    else()
      message(STATUS "cowkit_android_manifest_test: needs Python 3 -- not run")
    endif()
    if(COWKIT_ORIGINALS_ANDROID AND NOT ANDROID)   # 0.37.41.00: the Android parts that need no Android, on a desktop system
      # a program of its own: the parts put every window of the program into their desktop and take
      # every touch, which the other tests must not meet
      add_executable(cowkit_android_parts_tests cowkit_originals/tests/android_parts_test.cpp)
      set_target_properties(cowkit_android_parts_tests PROPERTIES AUTOMOC ON)
      target_link_libraries(cowkit_android_parts_tests PRIVATE cowkit_originals ${_ckQt}::Test)
      cowkit_warnings(cowkit_android_parts_tests)
      add_test(NAME cowkit_android_parts_tests COMMAND cowkit_android_parts_tests)
      set_tests_properties(cowkit_android_parts_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    endif()
  endif()
  if(COWKIT_POSIX)
    add_executable(cowkit_posix_tests
      cowkit_posix/tests/posix_main.cpp
      cowkit_posix/tests/text_line_test.cpp
      cowkit_posix/tests/kill_process_test.cpp
    )
    if(MSVC)
      # the MSVC headers as a program uses them (without a getopt.h)
      target_sources(cowkit_posix_tests PRIVATE cowkit_posix/tests/msvc_headers_test.cpp)
      target_include_directories(cowkit_posix_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/cowkit_posix/msvc)
      target_compile_options(cowkit_posix_tests PRIVATE "/FI${CMAKE_CURRENT_SOURCE_DIR}/cowkit_posix/msvc/msvcPosix.h")
      target_compile_definitions(cowkit_posix_tests PRIVATE COWKIT_POSIX_NO_GETOPT)
    endif()
    set_target_properties(cowkit_posix_tests PROPERTIES AUTOMOC ON)
    target_link_libraries(cowkit_posix_tests PRIVATE cowkit_posix ${_ckQt}::Test)
    cowkit_warnings(cowkit_posix_tests)
    add_test(NAME cowkit_posix_tests COMMAND cowkit_posix_tests)
    if(UNIX AND NOT ANDROID)   # 0.37.41.00: <sys/timeb.h> for Android's C library, on a system that can run it
      add_executable(cowkit_bionic_timeb_test cowkit_posix/tests/bionic_timeb_test.c)
      target_include_directories(cowkit_bionic_timeb_test BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/cowkit_posix/bionic/include)
      cowkit_warnings(cowkit_bionic_timeb_test)
      add_test(NAME cowkit_bionic_timeb_test COMMAND cowkit_bionic_timeb_test)
    endif()
  endif()
  # cowkit_win32_tests (0.16.8): Windows only; it opens the real folder browser and closes it from a
  # second thread, so it runs on the real "windows" platform (not offscreen: the browser's owner
  # must be a real window)
  if(COWKIT_WIN32 AND WIN32)
    add_executable(cowkit_win32_tests cowkit_win32/tests/win32_main.cpp cowkit_win32/tests/shlobj_test.cpp)
    set_target_properties(cowkit_win32_tests PROPERTIES AUTOMOC ON)
    target_link_libraries(cowkit_win32_tests PRIVATE cowkit_win32_qt ${_ckQt}::Test)
    cowkit_warnings(cowkit_win32_tests)
    add_test(NAME cowkit_win32_tests COMMAND cowkit_win32_tests)
  endif()
  if(COWKIT_MOTIF)
    add_executable(cowkit_motif_tests
      cowkit_motif/tests/motif_main.cpp
      cowkit_motif/tests/color_names_test.cpp
      cowkit_motif/tests/drawing_area_test.cpp
      cowkit_motif/tests/form_test.cpp
      cowkit_motif/tests/scroll_bar_test.cpp
      cowkit_motif/tests/scrolled_window_test.cpp
      cowkit_motif/tests/gc_test.cpp
      cowkit_motif/tests/fixed_fonts_test.cpp
      cowkit_motif/tests/menu_help_widget_test.cpp
      cowkit_motif/tests/protocols_test.cpp
      cowkit_motif/tests/same_width_test.cpp
      cowkit_motif/tests/resources_test.cpp
    )
    set_target_properties(cowkit_motif_tests PROPERTIES AUTOMOC ON)
    # 0.16.5: a test font made for CowKit (tools/make_test_font.py), for fixed_fonts_test.cpp
    cowkit_add_resources(cowkit_motif_tests cowkit_motif_test_font
      PREFIX /cowkit/motif/tests
      BASE cowkit_motif/tests/data
      FILES cowkit_motif/tests/data/cowkit_test_5x7.ttf cowkit_motif/tests/data/cowkit_test_5x7.bdf)
    target_link_libraries(cowkit_motif_tests PRIVATE cowkit_motif ${_ckQt}::Test)
    cowkit_warnings(cowkit_motif_tests)
    add_test(NAME cowkit_motif_tests COMMAND cowkit_motif_tests)
    set_tests_properties(cowkit_motif_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
  endif()
endif()

# consed_diff (CowKit 0.3.0): Consed's own files beside CowKit's, compared. Only when the
# Consed tree is given (-DCOWKIT_CONSED_DIR=...); its files are copied into the build folder
# and are not part of CowKit. Linux only: Consed's own code keeps its settings with
# QSettings( "Consed", "QtPort" ), on Windows in the registry (the user's real Consed settings,
# which nothing may redirect) and on macOS in its preferences; on Linux a file in
# XDG_CONFIG_HOME, which consed_diff points at a temporary folder.
set(COWKIT_CONSED_DIR "" CACHE PATH "Consed Qt port tree (skeleton29) for consed_diff")
if(COWKIT_ORIGINALS AND COWKIT_BUILD_TESTS AND COWKIT_CONSED_DIR AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
  set(_consed_copy ${CMAKE_BINARY_DIR}/consed_copy)
  foreach(_f UiTheme_qt.h UiTheme_qt.cpp rhiCornerSwitch_qt.h rhiCornerSwitch_qt.cpp
             rhiPerfOverlay_qt.h rhiPerfOverlay_qt.cpp)
    configure_file(${COWKIT_CONSED_DIR}/${_f} ${_consed_copy}/${_f} COPYONLY)
  endforeach()
  foreach(_f colorDefaults.h guicolortext.h UiFontPreference_qt.h)
    configure_file(cowkit_originals/tests/consed_diff/stubs/${_f} ${_consed_copy}/${_f} COPYONLY)
  endforeach()
  add_executable(consed_diff cowkit_originals/tests/consed_diff/consed_diff.cpp
    ${_consed_copy}/UiTheme_qt.cpp ${_consed_copy}/rhiCornerSwitch_qt.cpp ${_consed_copy}/rhiPerfOverlay_qt.cpp)
  target_include_directories(consed_diff PRIVATE ${_consed_copy})
  target_link_libraries(consed_diff PRIVATE cowkit_originals)
  add_test(NAME consed_diff COMMAND consed_diff)
  add_test(NAME consed_diff_negative COMMAND consed_diff --negative)
endif()

# slots_consed_diff (CowKit 0.16.4): Consed's own AdSlotWidget, MusicSlotWidget, adAndMusic_qt and
# AdFetcher.cpp beside cowkit_originals/slots, given the same inputs. Only when the Consed tree is
# given (-DCOWKIT_CONSED_DIR=...) and the slots are built; Consed's files are copied into the build
# folder and are not part of CowKit. Linux only, as consed_diff (UiTheme's setting).
if(COWKIT_ORIGINALS AND COWKIT_ORIGINALS_SLOTS AND COWKIT_BUILD_TESTS AND COWKIT_CONSED_DIR AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
  set(_consed_slots ${CMAKE_BINARY_DIR}/consed_slots_copy)
  foreach(_f AdSlotWidget.h AdSlotWidget.cpp MusicSlotWidget.h MusicSlotWidget.cpp adAndMusic_qt.h
             adAndMusic_qt.cpp AdFetcher.cpp)
    configure_file(${COWKIT_CONSED_DIR}/${_f} ${_consed_slots}/${_f} COPYONLY)
  endforeach()
  add_executable(slots_consed_diff cowkit_originals/tests/consed_diff/slots_consed_diff.cpp
    ${_consed_slots}/AdSlotWidget.h ${_consed_slots}/AdSlotWidget.cpp ${_consed_slots}/MusicSlotWidget.h
    ${_consed_slots}/MusicSlotWidget.cpp ${_consed_slots}/adAndMusic_qt.cpp ${_consed_slots}/AdFetcher.cpp)
  set_target_properties(slots_consed_diff PROPERTIES AUTOMOC ON)
  target_include_directories(slots_consed_diff PRIVATE ${_consed_slots})
  target_link_libraries(slots_consed_diff PRIVATE cowkit_originals ${_ckQt}::Test)
  cowkit_warnings(slots_consed_diff)
  add_test(NAME slots_consed_diff COMMAND slots_consed_diff)
  add_test(NAME slots_consed_diff_negative COMMAND slots_consed_diff --negative)
  set_tests_properties(slots_consed_diff slots_consed_diff_negative PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

# motif_consed_diff (CowKit 0.16.3): Consed's own drawingArea_qt, form_qt, scrollBar_qt,
# scrolledWindow_qt and x11ColorNames_qt beside cowkit_motif, given the same inputs. Only when the
# Consed tree is given (-DCOWKIT_CONSED_DIR=...); its files are copied into the build folder and are
# not part of CowKit. Consed's drawingArea_qt.cpp is built without CONSED_RHI_QT (its GPU part stays
# in Consed); stubs/motifutils.h gives it the one function it takes from Consed's motifutils.h.
if(COWKIT_MOTIF AND COWKIT_BUILD_TESTS AND COWKIT_CONSED_DIR)
  set(_consed_motif ${CMAKE_BINARY_DIR}/consed_motif_copy)
  foreach(_f drawingArea_qt.h drawingArea_qt.cpp form_qt.h form_qt.cpp scrollBar_qt.h scrollBar_qt.cpp
             scrolledWindow_qt.h scrolledWindow_qt.cpp x11ColorNames_qt.h xtTypes_qt.h)
    configure_file(${COWKIT_CONSED_DIR}/${_f} ${_consed_motif}/${_f} COPYONLY)
  endforeach()
  configure_file(cowkit_motif/tests/consed_diff/stubs/motifutils.h ${_consed_motif}/motifutils.h COPYONLY)
  # 0.16.4: the helpers, taken out of Consed's files (extract_helpers.py; again when they change)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  set(_consed_helper_sources ${COWKIT_CONSED_DIR}/guiTopWindow.cpp ${COWKIT_CONSED_DIR}/guiEditResources.cpp
      ${COWKIT_CONSED_DIR}/handleWindowManagerDelete2.cpp ${COWKIT_CONSED_DIR}/assemblyView.cpp
      ${COWKIT_CONSED_DIR}/guiapp.cpp ${COWKIT_CONSED_DIR}/UiFontPreference_qt.cpp)
  add_custom_command(OUTPUT ${_consed_motif}/consed_helpers.h
    COMMAND Python3::Interpreter -I ${CMAKE_CURRENT_SOURCE_DIR}/cowkit_motif/tests/consed_diff/extract_helpers.py
            ${COWKIT_CONSED_DIR} ${_consed_motif}/consed_helpers.h
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/cowkit_motif/tests/consed_diff/extract_helpers.py ${_consed_helper_sources}
    COMMENT "consed_helpers.h from the Consed tree")
  add_executable(motif_consed_diff cowkit_motif/tests/consed_diff/motif_consed_diff.cpp
    ${_consed_motif}/drawingArea_qt.cpp ${_consed_motif}/form_qt.cpp ${_consed_motif}/scrollBar_qt.cpp
    ${_consed_motif}/scrolledWindow_qt.cpp ${_consed_motif}/consed_helpers.h)
  target_include_directories(motif_consed_diff PRIVATE ${_consed_motif})
  target_link_libraries(motif_consed_diff PRIVATE cowkit_motif ${_ckQt}::Test)
  cowkit_warnings(motif_consed_diff)   # 0.16.4
  # 0.16.5: Consed's two X fonts, from the Consed tree (CowKit has no fonts)
  target_compile_definitions(motif_consed_diff PRIVATE COWKIT_CONSED_FONTS="${COWKIT_CONSED_DIR}/fonts")
  add_test(NAME motif_consed_diff COMMAND motif_consed_diff)
  add_test(NAME motif_consed_diff_negative COMMAND motif_consed_diff --negative)
  set_tests_properties(motif_consed_diff motif_consed_diff_negative PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

# posix_consed_diff (CowKit 0.16.6): Consed's own textLine_qt.h beside cowkit_posix's textLine.h.
if(COWKIT_POSIX AND COWKIT_BUILD_TESTS AND COWKIT_CONSED_DIR)
  configure_file(${COWKIT_CONSED_DIR}/textLine_qt.h ${CMAKE_BINARY_DIR}/consed_posix_copy/textLine_qt.h COPYONLY)
  add_executable(posix_consed_diff cowkit_posix/tests/consed_diff/posix_consed_diff.cpp)
  target_include_directories(posix_consed_diff PRIVATE ${CMAKE_BINARY_DIR}/consed_posix_copy)
  target_link_libraries(posix_consed_diff PRIVATE cowkit_posix ${_ckQt}::Core)
  cowkit_warnings(posix_consed_diff)
  add_test(NAME posix_consed_diff COMMAND posix_consed_diff)
  add_test(NAME posix_consed_diff_negative COMMAND posix_consed_diff --negative)
endif()

# deploy_linux_test (CowKit 0.16.9): cowkit_originals/deploy/deploy_linux.sh with a program's settings
# that are not Consed's, on a real Qt 6 program; deploy_consed_diff with COWKIT_CONSED_DIR: Consed's
# own deploy_linux.sh beside it, with Consed's settings. Linux with dpkg-deb (Ubuntu / Debian) only.
# CowKit 0.16.13 (requested by Forrest Cowcat): the program packed is cowkit_motif_tests (no Qt
# Multimedia), so the tests do not depend on what this computer has: with the slots on (Qt 6
# Multimedia found), cowkit_originals_tests also needs Multimedia's libpulse.so.0, which the package
# table does not have (Consed's Linux build has no music player: its .deb never needs it), and 3 of
# the checks failed.  Without cowkit_motif_tests, cowkit_originals_tests is packed only when it has
# no slots.
set(_cowkit_deploy_program "")
if(TARGET cowkit_motif_tests)
  set(_cowkit_deploy_program cowkit_motif_tests)
elseif(TARGET cowkit_originals_tests AND NOT COWKIT_ORIGINALS_SLOTS)
  set(_cowkit_deploy_program cowkit_originals_tests)
endif()
# (0.16.15: the deploy scripts bundle Qt 6 -- with Qt 5 the test is not run)
if(COWKIT_ORIGINALS AND COWKIT_BUILD_TESTS AND CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT COWKIT_QT_MAJOR EQUAL 6)
  message(STATUS "deploy_linux_test: the deploy scripts are for Qt 6 -- not run with Qt 5")
elseif(COWKIT_ORIGINALS AND COWKIT_BUILD_TESTS AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
  find_program(COWKIT_DPKG_DEB dpkg-deb)
  set(_cowkit_qmake "")
  if(TARGET ${_ckQt}::qmake)
    get_target_property(_cowkit_qmake ${_ckQt}::qmake IMPORTED_LOCATION)
  endif()
  if(NOT _cowkit_deploy_program)
    message(STATUS "deploy_linux_test: needs cowkit_motif_tests (COWKIT_MOTIF), or cowkit_originals_tests without the slots -- not run")
  elseif(COWKIT_DPKG_DEB AND _cowkit_qmake)
    add_test(NAME deploy_linux_test COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/cowkit_originals/tests/deploy_linux_test.sh
             ${CMAKE_CURRENT_SOURCE_DIR} $<TARGET_FILE:${_cowkit_deploy_program}> ${_cowkit_qmake})
    if(COWKIT_CONSED_DIR)
      add_test(NAME deploy_consed_diff COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/cowkit_originals/tests/consed_diff/deploy_consed_diff.sh
               ${COWKIT_CONSED_DIR} ${CMAKE_CURRENT_SOURCE_DIR} $<TARGET_FILE:${_cowkit_deploy_program}> ${_cowkit_qmake})
      add_test(NAME deploy_consed_diff_negative COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/cowkit_originals/tests/consed_diff/deploy_consed_diff.sh
               ${COWKIT_CONSED_DIR} ${CMAKE_CURRENT_SOURCE_DIR} $<TARGET_FILE:${_cowkit_deploy_program}> ${_cowkit_qmake} --negative)
      set_tests_properties(deploy_consed_diff deploy_consed_diff_negative PROPERTIES TIMEOUT 1200)
    endif()
  else()
    message(STATUS "deploy_linux_test: needs dpkg-deb and Qt's qmake -- not run")
  endif()
endif()

# deploy_msvc_test (CowKit 0.16.9): the parts of cowkit_originals/deploy/deploy_msvc.ps1 and app.iss
# that run without Visual Studio, windeployqt and Inno Setup; with COWKIT_CONSED_DIR also Consed's
# own .bat beside CowKit's. Wherever PowerShell is (pwsh, or Windows' powershell).
if(COWKIT_ORIGINALS AND COWKIT_BUILD_TESTS)
  find_program(COWKIT_PWSH NAMES pwsh powershell)
  if(COWKIT_PWSH)
    set(_cowkit_msvc_test_args ${CMAKE_CURRENT_SOURCE_DIR})
    if(COWKIT_CONSED_DIR)
      list(APPEND _cowkit_msvc_test_args ${COWKIT_CONSED_DIR})
    endif()
    add_test(NAME deploy_msvc_test COMMAND ${COWKIT_PWSH} -NoProfile -ExecutionPolicy Bypass -File
             ${CMAKE_CURRENT_SOURCE_DIR}/cowkit_originals/tests/deploy_msvc_test.ps1 ${_cowkit_msvc_test_args})
  else()
    message(STATUS "deploy_msvc_test: needs PowerShell -- not run")
  endif()
endif()

# wsl_consed_diff (CowKit 0.16.8): Consed's own WslRunner beside cowkit_originals' WslRunner, with a
# stand-in wsl.exe (a shell script); Linux only.
if(COWKIT_ORIGINALS AND COWKIT_BUILD_TESTS AND COWKIT_CONSED_DIR AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
  set(_consed_wsl ${CMAKE_BINARY_DIR}/consed_wsl_copy)
  foreach(_f WslRunner.h WslRunner.cpp)
    configure_file(${COWKIT_CONSED_DIR}/${_f} ${_consed_wsl}/${_f} COPYONLY)
  endforeach()
  add_executable(wsl_consed_diff cowkit_originals/tests/consed_diff/wsl_consed_diff.cpp ${_consed_wsl}/WslRunner.cpp)
  target_include_directories(wsl_consed_diff PRIVATE ${_consed_wsl})
  target_link_libraries(wsl_consed_diff PRIVATE cowkit_originals ${_ckQt}::Core)
  cowkit_warnings(wsl_consed_diff)
  add_test(NAME wsl_consed_diff COMMAND wsl_consed_diff)
  add_test(NAME wsl_consed_diff_negative COMMAND wsl_consed_diff --negative)
endif()

# app_consed_diff (CowKit 0.16.6): Consed's own consedHomeAppData_qt (with its test hook) and
# UiFontPreference_qt (with its UiTheme_qt) beside cowkit_originals' appHomeAppData and
# UiFontPreference. Linux only, as consed_diff (Consed's QSettings in XDG_CONFIG_HOME).
if(COWKIT_ORIGINALS AND COWKIT_MOTIF AND COWKIT_BUILD_TESTS AND COWKIT_CONSED_DIR AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
  set(_consed_app ${CMAKE_BINARY_DIR}/consed_app_copy)
  foreach(_f consedHomeAppData_qt.h consedHomeAppData_qt.cpp UiFontPreference_qt.h UiFontPreference_qt.cpp
             UiTheme_qt.h UiTheme_qt.cpp)
    configure_file(${COWKIT_CONSED_DIR}/${_f} ${_consed_app}/${_f} COPYONLY)
  endforeach()
  add_executable(app_consed_diff cowkit_originals/tests/consed_diff/app_consed_diff.cpp
    ${_consed_app}/consedHomeAppData_qt.cpp ${_consed_app}/UiFontPreference_qt.cpp ${_consed_app}/UiTheme_qt.cpp
    ${_consed_app}/UiTheme_qt.h)
  set_target_properties(app_consed_diff PROPERTIES AUTOMOC ON)
  target_include_directories(app_consed_diff PRIVATE ${_consed_app})
  target_compile_definitions(app_consed_diff PRIVATE CONSED_HOME_APPDATA_TEST
                             COWKIT_CONSED_FONTS="${COWKIT_CONSED_DIR}/fonts")
  target_link_libraries(app_consed_diff PRIVATE cowkit_originals cowkit_motif)
  cowkit_warnings(app_consed_diff)
  add_test(NAME app_consed_diff COMMAND app_consed_diff)
  add_test(NAME app_consed_diff_negative COMMAND app_consed_diff --negative)
  set_tests_properties(app_consed_diff app_consed_diff_negative PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

# Opt-in only. The normal CowKit and Win32RHI targets never acquire Qt dependencies here.
option(COWKIT_WIN32RHI_QT "Build CowKit::Win32RHIQt for Qt 5 or 6 on Windows" OFF)
if(COWKIT_WIN32RHI_QT AND NOT TARGET CowKit::Win32RHIQt)
  add_subdirectory(win32rhi)
endif()

# 0.37.35.55.02 (requested by Forrest Cowcat: "Win32 + QRHI"), from Nestopia Qt 1.540.98. Opt-in:
# cowkit_qrhi_presenter, a non-Qt program's CPU image on its own window through Qt's QRhi
# (cowkit_originals/rhi/QrhiPresenter_qt; needs Qt 6 Gui and qsb, see QrhiPresenter_qt.cmake).
option(COWKIT_QRHI_PRESENTER "Build cowkit_qrhi_presenter (Qt's QRhi for a program that is not a Qt program)" OFF)
if(COWKIT_QRHI_PRESENTER AND NOT TARGET cowkit_qrhi_presenter)
  include(${CMAKE_CURRENT_SOURCE_DIR}/cowkit_originals/rhi/QrhiPresenter_qt.cmake)
  cowkit_qrhi_presenter(cowkit_qrhi_presenter)
  target_include_directories(cowkit_qrhi_presenter INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
endif()

# YOURS, requested by Forrest Cowcat. Source-level shim, never shadow native SDK headers by default.
option(COWKIT_WINAPI "Build YOURS for non-Windows targets" OFF)
if(COWKIT_WINAPI)
  include(cowkit_winapi/cowkit_winapi.cmake)
endif()
