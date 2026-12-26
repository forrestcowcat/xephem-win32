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
#include "../core/drawing.h"
#include <QApplication>
#include <QMainWindow>
#ifdef YOURS_DESKTOP
#include "../../cowkit_originals/android/androidDesktop_qt.h"
#endif
#include <QTimer>
#include <QWidget>
// Keep QApplication inside main's lifetime, including on Android's Qt thread.
extern int yoursMain(int, char **);
int main(int argc, char **argv) {
    struct Guard {
        ~Guard() { yours::platform::shutdown(); }
    } guard;
#ifdef YOURS_HELLO_TEST
    if (qEnvironmentVariableIsSet("YOURS_SMOKE")) {
        yours::platform::boot();
#ifdef YOURS_DESKTOP
        QTimer::singleShot(35, [] { cowkit::originals::pAndroidDesktop_qt()->activateWindow(); });
#endif
        QTimer::singleShot(150, [] {
#ifdef YOURS_DESKTOP
            auto file = qEnvironmentVariable("YOURS_SCREENSHOT");
            if (!file.isEmpty() && !cowkit::originals::pAndroidDesktop_qt()->grab().save(file))
                PostQuitMessage(9);
#endif
            int count = 0;
            for (auto w : QApplication::allWidgets())
                if (w->objectName() == "YOURS.client" && w->isVisible()) {
                    auto img = w->grab().toImage();
                    if (!w->updatesEnabled() || img.isNull() || img.pixelColor(4, 4) != QColor(212, 208, 200))
                        PostQuitMessage(7);
                    ++count;
                    w->close();
                }
            if (count != 2)
                PostQuitMessage(8);
        });
    }
#endif
    return yoursMain(argc, argv);
}
