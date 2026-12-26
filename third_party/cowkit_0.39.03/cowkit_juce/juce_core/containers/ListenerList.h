/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_juce: things JUCE has and Qt does not, written from scratch. Class and function names
 * follow JUCE (Raw Material Software) so that ported code keeps its call sites; no JUCE code is used.
 * This file uses only the C++ standard library.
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

// JUCE's ListenerList (CowKit 0.12.0): the listeners of something, called in JUCE's order -- the
// last one added first -- and in JUCE's way: the list may change while it is being called (a
// listener removing itself or others, adding new ones), and with a bail-out checker the calling
// stops as soon as the checker says so (the thing that sends has been deleted). Names as JUCE's.
// No lock (JUCE's default Array has a dummy lock as well).

#include <algorithm>
#include <vector>

namespace cowkit::juce {

  template <class ListenerClass>
  class ListenerList {
    public:
      struct DummyBailOutChecker {
        bool shouldBailOut() const noexcept { return false; }
      };

      // A listener is added once; null is not added.
      void add(ListenerClass* listener) {
        if (listener != nullptr && !contains(listener))
          listeners_.push_back(listener);
      }

      void remove(ListenerClass* listener) {
        auto found = std::find(listeners_.begin(), listeners_.end(), listener);
        if (found != listeners_.end())
          listeners_.erase(found);
      }

      int size() const noexcept { return static_cast<int>(listeners_.size()); }
      bool isEmpty() const noexcept { return listeners_.empty(); }
      void clear() { listeners_.clear(); }
      bool contains(ListenerClass* listener) const noexcept {
        return std::find(listeners_.begin(), listeners_.end(), listener) != listeners_.end();
      }
      // As JUCE's: a reference to the list itself. Do not walk it with iterators while a listener may
      // add or remove (use call() for that); a change may move the elements and the walk breaks.
      // (note requested by Forrest Cowcat)
      const std::vector<ListenerClass*>& getListeners() const noexcept { return listeners_; }

      template <typename Callback>
      void call(Callback&& callback) {
        callChecked(DummyBailOutChecker(), callback);
      }

      template <typename Callback>
      void callExcluding(ListenerClass* listener_to_exclude, Callback&& callback) {
        callCheckedExcluding(listener_to_exclude, DummyBailOutChecker(), callback);
      }

      // The checker is asked before each listener, and before the list is looked at again (the
      // list may have gone with the thing that sends).
      template <typename Callback, typename BailOutCheckerType>
      void callChecked(const BailOutCheckerType& checker, Callback&& callback) {
        callCheckedExcluding(nullptr, checker, callback);
      }

      template <typename Callback, typename BailOutCheckerType>
      void callCheckedExcluding(ListenerClass* listener_to_exclude, const BailOutCheckerType& checker,
                                Callback&& callback) {
        // From the end. When listeners went away while one was called, go on from the new end if
        // that comes first -- exactly as JUCE's iterator: then a listener not called yet may be
        // passed over, or the one at the new end called a second time.
        int index = size();
        while (!checker.shouldBailOut() && index > 0) {
          int list_size = size();
          if (--index >= list_size)
            index = list_size - 1;
          if (index < 0)
            break;
          ListenerClass* listener = listeners_[static_cast<size_t>(index)];
          if (listener != listener_to_exclude)
            callback(*listener);
        }
      }

    private:
      std::vector<ListenerClass*> listeners_;
  };

} // namespace cowkit::juce
