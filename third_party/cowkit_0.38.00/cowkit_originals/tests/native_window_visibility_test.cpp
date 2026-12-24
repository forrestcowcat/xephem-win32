/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own Qt interface parts. isNativeWindowVisibleQt was first written
 * for his Qt port of Vital (1.0.6.19, RhiWindow) as the port's own code (the original has nothing
 * of it); no Vital or JUCE code is used.
 * Needs Qt 6 Gui; on Linux libxcb (Qt's X11 connection), on Windows user32.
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

// native_window_visibility_test.cpp -- CowKit 0.11.0: isNativeWindowVisibleQt.
//  - Windows: windows made with the Win32 API itself (not Qt's, so it does not matter which Qt
//    platform the test runs on): a top-level window with a child. The child is visible while both
//    are shown; not when the top level is hidden or minimized; not when another top-level window
//    covers it all, or a sibling inside the same top level does (a host's own window over the
//    plug-in's); still visible when another window covers only a part, or when the window over it is
//    a layered one (it may be see-through); not when the window is off every screen.
//  - X11 (only on the xcb platform: QT_QPA_PLATFORM=xcb): a QWindow inside another one, not visible
//    with the outer one hidden.
//  - everywhere: 0 is not visible.

#include <cowkit_originals/window/NativeWindowVisibility_qt.h>

#include <QGuiApplication>
#include <QObject>
#include <QTest>
#include <QWindow>

#if defined(_WIN32)
  #ifndef NOMINMAX
    #define NOMINMAX
  #endif
  #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
  #endif
  #include <windows.h>
#endif

class NativeWindowVisibilityTest : public QObject {
  Q_OBJECT

#if defined(_WIN32)
  HINSTANCE instance_ = nullptr;
  const wchar_t* class_name_ = L"CowKitVisibilityTest";

  HWND makeTop(int x, int y, int w, int h, DWORD extended = 0) {
    HWND window = CreateWindowExW(extended, class_name_, L"CowKit visibility test", WS_POPUP | WS_BORDER,
                                  x, y, w, h, nullptr, nullptr, instance_, nullptr);
    if (window) {
      if (extended & WS_EX_LAYERED)
        SetLayeredWindowAttributes(window, 0, 128, LWA_ALPHA);
      SetWindowPos(window, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
    }
    return window;
  }
#endif

  private slots:
    // (0.14.1: these two are always declared, the Windows part inside them. 0.11.0 had them inside
    // "#if defined(_WIN32)": moc does not get the compiler's own _WIN32, so it did not make them slots,
    // QtTest never called them, the window class was never registered and the two Windows tests could
    // not make their windows -- Windows, Vital 1.0.6.22)
    void initTestCase() {
#if defined(_WIN32)
      instance_ = GetModuleHandleW(nullptr);
      WNDCLASSW window_class = {};
      window_class.lpfnWndProc = DefWindowProcW;
      window_class.hInstance = instance_;
      window_class.lpszClassName = class_name_;
      window_class.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
      QVERIFY(RegisterClassW(&window_class) != 0);
#endif
    }
    void cleanupTestCase() {
#if defined(_WIN32)
      UnregisterClassW(class_name_, instance_);
#endif
    }

    void noWindow() {
      QVERIFY(!cowkit::originals::isNativeWindowVisibleQt(0));
    }

    void win32HiddenAndMinimized() {
#if defined(_WIN32)
      HWND top = CreateWindowExW(0, class_name_, L"CowKit visibility test", WS_OVERLAPPEDWINDOW,
                                 100, 100, 240, 160, nullptr, nullptr, instance_, nullptr);
      QVERIFY(top != nullptr);
      HWND child = CreateWindowExW(0, class_name_, L"", WS_CHILD | WS_VISIBLE, 10, 10, 100, 60, top, nullptr,
                                   instance_, nullptr);
      QVERIFY(child != nullptr);
      WId child_id = reinterpret_cast<WId>(child);

      ShowWindow(top, SW_SHOWNOACTIVATE);
      SetWindowPos(top, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
      QVERIFY(cowkit::originals::isNativeWindowVisibleQt(child_id));
      ShowWindow(top, SW_HIDE);
      QVERIFY(!cowkit::originals::isNativeWindowVisibleQt(child_id));
      ShowWindow(top, SW_SHOWNOACTIVATE);
      QVERIFY(cowkit::originals::isNativeWindowVisibleQt(child_id));
      ShowWindow(top, SW_SHOWMINNOACTIVE);
      QVERIFY(!cowkit::originals::isNativeWindowVisibleQt(child_id));
      ShowWindow(top, SW_SHOWNOACTIVATE);
      QVERIFY(cowkit::originals::isNativeWindowVisibleQt(child_id));
      ShowWindow(child, SW_HIDE);
      QVERIFY(!cowkit::originals::isNativeWindowVisibleQt(child_id));

      DestroyWindow(top);
      QVERIFY(!cowkit::originals::isNativeWindowVisibleQt(child_id));   // (gone)
#else
      QSKIP("Windows only");
#endif
    }

    void win32Covered() {
#if defined(_WIN32)
      HWND host = makeTop(100, 100, 300, 200);
      QVERIFY(host != nullptr);
      HWND plugin = CreateWindowExW(0, class_name_, L"", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, 20, 20, 150, 100,
                                    host, nullptr, instance_, nullptr);
      QVERIFY(plugin != nullptr);
      WId plugin_id = reinterpret_cast<WId>(plugin);
      QVERIFY(cowkit::originals::isNativeWindowVisibleQt(plugin_id));

      // another program's window over all of the host
      HWND cover = makeTop(50, 50, 400, 300);
      QVERIFY(!cowkit::originals::isNativeWindowVisibleQt(plugin_id));
      // moved so that it covers only a part of the plug-in's window
      SetWindowPos(cover, HWND_TOP, 200, 50, 400, 300, SWP_NOACTIVATE);
      QVERIFY(cowkit::originals::isNativeWindowVisibleQt(plugin_id));
      // moved away
      SetWindowPos(cover, HWND_TOP, 600, 50, 400, 300, SWP_NOACTIVATE);
      QVERIFY(cowkit::originals::isNativeWindowVisibleQt(plugin_id));
      DestroyWindow(cover);

      // a layered (perhaps see-through) window over all of it does not count
      HWND overlay = makeTop(50, 50, 400, 300, WS_EX_LAYERED);
      QVERIFY(overlay != nullptr);
      QVERIFY(cowkit::originals::isNativeWindowVisibleQt(plugin_id));
      DestroyWindow(overlay);

      // a sibling inside the host over all of the plug-in's window (the host's playlist over it)
      HWND playlist = CreateWindowExW(0, class_name_, L"", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, 0, 0, 300, 200,
                                      host, nullptr, instance_, nullptr);
      QVERIFY(playlist != nullptr);
      SetWindowPos(playlist, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
      QVERIFY(!cowkit::originals::isNativeWindowVisibleQt(plugin_id));
      // the plug-in's window brought to the front again
      SetWindowPos(plugin, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
      QVERIFY(cowkit::originals::isNativeWindowVisibleQt(plugin_id));

      // the host off every screen
      int off_screen_x = GetSystemMetrics(SM_XVIRTUALSCREEN) + GetSystemMetrics(SM_CXVIRTUALSCREEN) + 100;
      SetWindowPos(host, HWND_TOP, off_screen_x, 100, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE);
      QVERIFY(!cowkit::originals::isNativeWindowVisibleQt(plugin_id));

      DestroyWindow(host);
#else
      QSKIP("Windows only");
#endif
    }

    void x11HiddenParent() {
      if (QGuiApplication::platformName() != QLatin1String("xcb"))
        QSKIP("only on the xcb platform (QT_QPA_PLATFORM=xcb)");
      QWindow outer;
      outer.resize(240, 160);
      QWindow inner(&outer);
      inner.setGeometry(10, 10, 100, 60);
      inner.show();
      outer.show();
      QVERIFY(QTest::qWaitForWindowExposed(&outer));
      QTRY_VERIFY(cowkit::originals::isNativeWindowVisibleQt(inner.winId()));
      outer.hide();
      QTRY_VERIFY(!cowkit::originals::isNativeWindowVisibleQt(inner.winId()));
      outer.show();
      QTRY_VERIFY(cowkit::originals::isNativeWindowVisibleQt(inner.winId()));
    }
};

int runNativeWindowVisibilityTest(int argc, char** argv) {
  NativeWindowVisibilityTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "native_window_visibility_test.moc"
