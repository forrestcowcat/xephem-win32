/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_juce: things JUCE has and Qt does not, written from scratch. Class and function names
 * follow JUCE (Raw Material Software) so that ported code keeps its call sites; no JUCE code is used.
 * This file (_qt) needs Qt's own types: Qt 6 (Core, Widgets).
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

#include "cowkit_juce/juce_gui_basics/keyboard/KeyPress_qt.h"

#include <QCoreApplication>
#include <QGuiApplication>
#include <QKeyEvent>

#include <mutex>
#include <set>

#if defined(_WIN32)
#  define NOMINMAX
#  include <windows.h>
#endif

namespace cowkit::juce {

  const int KeyPress::spaceKey = ' ';

#if defined(_WIN32)

  bool KeyPress::isKeyCurrentlyDown(int key_code) {
    SHORT key = static_cast<SHORT>(key_code);
    if (key >= 'a' && key <= 'z')
      key = static_cast<SHORT>(key + 'A' - 'a');
    const SHORT translated[] = { ',', VK_OEM_COMMA, '+', VK_OEM_PLUS, '-', VK_OEM_MINUS, '.', VK_OEM_PERIOD,
                                 ';', VK_OEM_1, ':', VK_OEM_1, '/', VK_OEM_2, '?', VK_OEM_2, '[', VK_OEM_4,
                                 ']', VK_OEM_6 };
    for (size_t i = 0; i < sizeof(translated) / sizeof(translated[0]); i += 2) {
      if (key == translated[i])
        key = translated[i + 1];
    }
    return (GetAsyncKeyState(key) & 0x8000) != 0;
  }

#else

  namespace {
    // the Qt keys down now, from every key event the application gets
    class KeyTracker : public QObject {
      public:
        bool isDown(int qt_key) {
          std::lock_guard<std::mutex> lock(lock_);
          return keys_.count(qt_key) != 0;
        }

      protected:
        bool eventFilter(QObject* watched, QEvent* event) override {
          if (event->type() == QEvent::KeyPress || event->type() == QEvent::KeyRelease) {
            QKeyEvent* key = static_cast<QKeyEvent*>(event);
            if (event->spontaneous() || watched->isWindowType()) {
              std::lock_guard<std::mutex> lock(lock_);
              if (event->type() == QEvent::KeyPress)
                keys_.insert(key->key());
              else if (!key->isAutoRepeat())
                keys_.erase(key->key());
            }
          }
          else if (event->type() == QEvent::ApplicationDeactivate) {
            std::lock_guard<std::mutex> lock(lock_);
            keys_.clear();
          }
          return false;
        }

      private:
        std::mutex lock_;
        std::set<int> keys_;
    };

    KeyTracker* tracker() {
      static KeyTracker* the_tracker = nullptr;
      if (the_tracker == nullptr && QCoreApplication::instance() != nullptr) {
        the_tracker = new KeyTracker();
        the_tracker->setParent(QCoreApplication::instance());
        QCoreApplication::instance()->installEventFilter(the_tracker);
      }
      return the_tracker;
    }

    // (installed with the application, so the first key is seen too)
    void startTracking() { tracker(); }
    Q_COREAPP_STARTUP_FUNCTION(startTracking)

    // the Qt key of a JUCE key code (a character)
    int qtKey(int key_code) {
      if (key_code >= 'a' && key_code <= 'z')
        return Qt::Key_A + (key_code - 'a');
      if (key_code >= 'A' && key_code <= 'Z')
        return Qt::Key_A + (key_code - 'A');
      return key_code;   // (Qt's keys for the other printable ASCII characters are their codes)
    }
  } // namespace

  bool KeyPress::isKeyCurrentlyDown(int key_code) {
    KeyTracker* keys = tracker();
    return keys != nullptr && keys->isDown(qtKey(key_code));
  }

#endif

} // namespace cowkit::juce
