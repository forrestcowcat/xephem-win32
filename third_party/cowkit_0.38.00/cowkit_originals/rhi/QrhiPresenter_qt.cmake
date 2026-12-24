# CowKit 0.37.35.55.02 (requested by Forrest Cowcat): include() this, then
#   cowkit_qrhi_presenter(<library name>)
# makes a static library of QrhiPresenter_qt.cpp (C++17, Qt6::Gui) with its shaders compiled by qsb at build time.
# Its header is plain C++11, so a program in an older C++ links it without taking C++17 from it: link it with
# $<LINK_ONLY:...> (Nestopia's Win32 build does).
#
#   COWKIT_QSB  qsb.exe: the Qt kit's own, else the x64 kit's of the same version (a static x86 Qt built without
#               qtshadertools has none): C:/Qt/<version>/msvc2022_64/bin, or give it.
#   COWKIT_FXC  fxc.exe (the Windows SDK's): looked for on the PATH and in the Windows Kits. With it the shaders are
#               compiled to bytecode (qsb -c), HLSL 30 included: Direct3D 9 (SM3) needs that. Without it there is no
#               Direct3D 9, and Direct3D 11 / 12 compile the HLSL source when the program starts.
#   Direct3D 9: only when Qt's rhi/qrhi_platform.h has QRhiD3D9InitParams (not_cowkit's QRhi D3D9 backend applied).
set(_ck_qrhi_dir "${CMAKE_CURRENT_LIST_DIR}")

function(cowkit_qrhi_presenter name)
    find_package(Qt6 REQUIRED COMPONENTS Core Gui)
    get_target_property(_qtinc Qt6::Gui INTERFACE_INCLUDE_DIRECTORIES)
    set(_qrhi_h "")
    foreach(_d ${_qtinc} "${QT6_INSTALL_PREFIX}/include/QtGui")
        if(EXISTS "${_d}/rhi/qrhi_platform.h")
            set(_qrhi_h "${_d}/rhi/qrhi_platform.h")
        endif()
    endforeach()
    set(_d3d9 OFF)
    if(WIN32 AND _qrhi_h)
        file(STRINGS "${_qrhi_h}" _hit REGEX "QRhiD3D9InitParams")
        if(_hit)
            set(_d3d9 ON)
        endif()
    endif()

    find_program(COWKIT_QSB qsb HINTS "${QT6_INSTALL_PREFIX}/${QT6_INSTALL_BINS}" "${QT6_INSTALL_PREFIX}/bin"
                 "C:/Qt/${Qt6_VERSION}/msvc2022_64/bin" "${QT_HOST_PATH}/bin")
    if(NOT COWKIT_QSB)
        message(FATAL_ERROR "cowkit_qrhi_presenter: qsb (Qt Shader Tools) not found. Give -DCOWKIT_QSB=<qsb.exe> "
            "(an x64 kit of Qt ${Qt6_VERSION} has one: C:/Qt/${Qt6_VERSION}/msvc2022_64/bin/qsb.exe)")
    endif()
    set(_fxc "")
    if(WIN32)
        file(GLOB _kits LIST_DIRECTORIES true "$ENV{ProgramFiles\(x86\)}/Windows Kits/10/bin/10.*")
        list(SORT _kits ORDER DESCENDING)
        set(_hints "")
        foreach(_k ${_kits})
            list(APPEND _hints "${_k}/x64" "${_k}/x86")
        endforeach()
        find_program(COWKIT_FXC fxc HINTS ${_hints})
        set(_fxc "${COWKIT_FXC}")
    endif()

    set(_out "${CMAKE_CURRENT_BINARY_DIR}/${name}_shaders")
    file(MAKE_DIRECTORY "${_out}")
    set(_args --glsl "100 es,120,150")
    set(_sm3 OFF)
    set(_env "")
    if(_fxc)
        get_filename_component(_fxcdir "${_fxc}" DIRECTORY)
        if(_d3d9)
            list(APPEND _args --hlsl "30,50" -c)
            set(_sm3 ON)
        else()
            list(APPEND _args --hlsl 50 -c)
        endif()
        set(_env ${CMAKE_COMMAND} -E env "PATH=${_fxcdir};$ENV{PATH}")   # qsb -c runs fxc from the PATH
    else()
        list(APPEND _args --hlsl 50)
    endif()
    foreach(_s vert frag)
        add_custom_command(
            OUTPUT "${_out}/QrhiPresenter_qt.${_s}.qsb"
            COMMAND ${_env} "${COWKIT_QSB}" ${_args} -o "${_out}/QrhiPresenter_qt.${_s}.qsb" "${_ck_qrhi_dir}/QrhiPresenter_qt.${_s}"
            DEPENDS "${_ck_qrhi_dir}/QrhiPresenter_qt.${_s}"
            COMMENT "qsb ${_args} QrhiPresenter_qt.${_s}"
            VERBATIM)
    endforeach()
    add_custom_command(
        OUTPUT "${_out}/QrhiPresenter_qt_shaders.inc"
        COMMAND ${CMAKE_COMMAND} "-DVERT=${_out}/QrhiPresenter_qt.vert.qsb" "-DFRAG=${_out}/QrhiPresenter_qt.frag.qsb"
                "-DOUT=${_out}/QrhiPresenter_qt_shaders.inc" "-DSM3=${_sm3}" -P "${_ck_qrhi_dir}/QrhiPresenter_qt_embed.cmake"
        DEPENDS "${_out}/QrhiPresenter_qt.vert.qsb" "${_out}/QrhiPresenter_qt.frag.qsb" "${_ck_qrhi_dir}/QrhiPresenter_qt_embed.cmake"
        COMMENT "QrhiPresenter_qt_shaders.inc"
        VERBATIM)

    add_library(${name} STATIC
        "${_ck_qrhi_dir}/QrhiPresenter_qt.cpp"
        "${_ck_qrhi_dir}/QrhiPresenter_qt.h"
        "${_out}/QrhiPresenter_qt_shaders.inc")
    target_include_directories(${name} PRIVATE "${_out}")
    target_compile_features(${name} PRIVATE cxx_std_17)
    # Qt6::GuiPrivate: before Qt 6.6 QRhi was private (only to check the file on Linux); from 6.6 Gui is enough
    if(Qt6_VERSION VERSION_LESS 6.6)
        target_link_libraries(${name} PUBLIC Qt6::Gui PRIVATE Qt6::GuiPrivate)
    else()
        target_link_libraries(${name} PUBLIC Qt6::Gui)
    endif()
    if(_d3d9)
        target_compile_definitions(${name} PRIVATE COWKIT_QRHI_D3D9=1)
    endif()
    if(MSVC)
        target_compile_options(${name} PRIVATE /W4 /utf-8)
    else()
        target_compile_options(${name} PRIVATE -Wall -Wextra)
    endif()
    message(STATUS "cowkit_qrhi_presenter(${name}): Qt ${Qt6_VERSION}, qsb ${COWKIT_QSB}, fxc '${_fxc}', "
        "Direct3D 9 backend in Qt: ${_d3d9}, SM3 shaders: ${_sm3}")
    if(_d3d9 AND NOT _sm3)
        message(WARNING "cowkit_qrhi_presenter: Qt has the Direct3D 9 backend, but fxc was not found, so there are no SM3 "
            "shaders and no Direct3D 9. Use the Visual Studio Native Tools prompt, or give -DCOWKIT_FXC=<fxc.exe>.")
    endif()
endfunction()
