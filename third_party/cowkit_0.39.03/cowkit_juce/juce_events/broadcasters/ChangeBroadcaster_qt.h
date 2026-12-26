/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_juce: things JUCE has and Qt does not, written from scratch. Class and function names
 * follow JUCE (Raw Material Software) so that ported code keeps its call sites; no JUCE code is used.
 * This file (_qt) needs Qt's own types: Qt 6 Core. Its audio and MIDI callbacks use no Qt (they run on the
 * device threads).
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

#pragma once

#include "cowkit_juce/juce_core/containers/ListenerList.h"

#include <QAtomicInt>
#include <QObject>

#include <atomic>
#include <memory>

namespace cowkit::juce {

  class ChangeBroadcaster;

  // 0.35.0: JUCE's ChangeListener.
  class ChangeListener {
    public:
      virtual ~ChangeListener() = default;
      virtual void changeListenerCallback(ChangeBroadcaster* source) = 0;
  };

  // 0.35.0 (the audio device manager): JUCE's ChangeBroadcaster. sendChangeMessage from any thread (and only
  // while there are listeners, as JUCE's) asks for one
  // call of every listener on the Qt application's thread, later (JUCE's message thread, through its
  // AsyncUpdater: any number of sends before then make one round); sendSynchronousChangeMessage calls them now
  // (and drops the one asked for); dispatchPendingMessages calls them now if one was asked for. Listeners are
  // called through CowKit's ListenerList (0.12.0, JUCE's order and rules). The asked-for round goes with the
  // broadcaster. With no Qt application the request is kept until dispatchPendingMessages.
  class ChangeBroadcaster {
    public:
      ChangeBroadcaster();
      virtual ~ChangeBroadcaster();

      void addChangeListener(ChangeListener* listener);
      void removeChangeListener(ChangeListener* listener);
      void removeAllChangeListeners();

      void sendChangeMessage();
      void sendSynchronousChangeMessage();
      void dispatchPendingMessages();

      ChangeBroadcaster(const ChangeBroadcaster&) = delete;
      ChangeBroadcaster& operator=(const ChangeBroadcaster&) = delete;

    private:
      void callListeners();

      ListenerList<ChangeListener> listeners_;
      QObject* receiver_;   // (lives on the application's thread; the queued round is called through it)
      QAtomicInt pending_;
      QAtomicInt any_listeners_;
      std::shared_ptr<std::atomic<bool>> alive_;
  };

} // namespace cowkit::juce
