/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * YOURS (cowkit_winapi), requested by Forrest Cowcat. Source-level Win32 subset.
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat | Spotify: ... | ASOT 1251: ...
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software
 * and associated documentation files, to deal in the software without restriction, subject to
 * the conditions in LICENSE. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND.
 */
#include "../settings/UiSettings_qt.h"
#include "androidConfig_qt.h"
#include "androidDesktop_qt.h"
#include "androidInput_qt.h"
#include "androidMiddleButton_qt.h"
#include "androidUiScale_qt.h"
#include "androidWallpaper_qt.h"
#include "androidZoom_qt.h"
#include <QApplication>
#include <QMainWindow>
#include <QMenuBar>
namespace yours::platform {
using namespace cowkit::originals;
void prepareDesktop() {
    UiSettings::Config c{};
    c.soProductName = c.soApplication = QStringLiteral("YOURS");
    c.soOrganization = QStringLiteral("Cowcat");
    c.abLogPrefix = "yours";
    UiSettings::setConfig(c);
    AndroidConfig a{};
    a.bAllFilesAccess = false;
    setAndroidConfig_qt(a);
    QCoreApplication::setAttribute(Qt::AA_DontUseNativeMenuBar);
    androidApplyUiScale_qt();
}
void attachDesktop() {
    androidDesktopStart_qt();
    auto bar = pAndroidDesktop_qt()->menuBar();
    androidInputStart_qt(bar);
    androidUiScaleMenu_qt(bar);
    androidZoomStart_qt(bar);
    androidWallpaperStart_qt();
    androidMiddleButtonStart_qt();
}
} // namespace yours::platform
