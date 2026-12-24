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

#include "cowkit_juce/juce_events/broadcasters/ChangeBroadcaster_qt.h"

#include <QCoreApplication>
#include <QMetaObject>
#include <QThread>


namespace cowkit::juce {

  ChangeBroadcaster::ChangeBroadcaster() : receiver_(new QObject()), pending_(0), any_listeners_(0),
                                         alive_(std::make_shared<std::atomic<bool>>(true)) {
    if (QCoreApplication* application = QCoreApplication::instance())
      receiver_->moveToThread(application->thread());
  }

  ChangeBroadcaster::~ChangeBroadcaster() {
    // (a queued round goes with it: deleting the receiver on its own thread drops its queued calls; from another
    // thread it is deleted later, and the round sees the broadcaster gone)
    alive_->store(false);
    if (receiver_->thread() == QThread::currentThread())
      delete receiver_;
    else
      receiver_->deleteLater();
  }

  void ChangeBroadcaster::addChangeListener(ChangeListener* listener) {
    listeners_.add(listener);
    any_listeners_.storeRelease(1);
  }

  void ChangeBroadcaster::removeChangeListener(ChangeListener* listener) {
    listeners_.remove(listener);
    any_listeners_.storeRelease(listeners_.size() > 0 ? 1 : 0);
  }

  void ChangeBroadcaster::removeAllChangeListeners() {
    listeners_.clear();
    any_listeners_.storeRelease(0);
  }

  void ChangeBroadcaster::sendChangeMessage() {
    // (JUCE: nothing is asked for while there are no listeners)
    if (any_listeners_.loadAcquire() == 0)
      return;
    if (!pending_.testAndSetOrdered(0, 1))
      return;
    if (QCoreApplication::instance() == nullptr)
      return;
    std::shared_ptr<std::atomic<bool>> alive = alive_;
    QMetaObject::invokeMethod(receiver_, [this, alive]() {
      if (alive->load())
        dispatchPendingMessages();
    }, Qt::QueuedConnection);
  }

  void ChangeBroadcaster::sendSynchronousChangeMessage() {
    pending_.storeRelease(0);
    callListeners();
  }

  void ChangeBroadcaster::dispatchPendingMessages() {
    if (pending_.testAndSetOrdered(1, 0))
      callListeners();
  }

  void ChangeBroadcaster::callListeners() {
    listeners_.call([this](ChangeListener& listener) { listener.changeListenerCallback(this); });
  }

} // namespace cowkit::juce
