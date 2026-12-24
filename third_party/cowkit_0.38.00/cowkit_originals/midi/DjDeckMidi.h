/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own parts. This one was first written for his Qt port of
 * Nestopia (nestopia-qt), where it was the port's own code (Nestopia has nothing of it); no
 * Nestopia code is used.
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

// DjDeckMidi.h -- CowKit 0.37.35.55.03 (requested by Forrest Cowcat), from Nestopia Qt 1.540.87's DJ controller
// (QtPort::MidiDeck::Translator), where it was the port's own code. One deck of a DJ controller, its MIDI messages
// to actions: the tempo fader (14 bits), BEAT SYNC, SHIFT + BEAT SYNC, PLAY/PAUSE, CUE, SHIFT + CUE, the eight HOT
// CUE pads and SHIFT + them, the jog wheel's top. The program decides what each action does. Plain C++11, no Qt:
// the bytes come from anywhere (CowKit's MidiInput, RtMidi, a test).
//
// The message numbers are a Pioneer DDJ-FLX4's (as in Mixxx's mapping of it, res/controllers/Pioneer-DDJ-FLX4):
// deck 1 on MIDI channel 1, deck 2 on channel 2; the pads on channels 8 (deck 1) and 10 (deck 2), 9 and 11 with
// SHIFT. The left deck, the right one or both are taken.
//
// A program's class can derive from DjDeckMidi to have its names (Deck, Kind, Action, Translator) as its own.
#ifndef COWKIT_ORIGINALS_MIDI_DJ_DECK_MIDI_H
#define COWKIT_ORIGINALS_MIDI_DJ_DECK_MIDI_H

namespace cowkit { namespace originals {

struct DjDeckMidi {
   enum Deck
   {
      DECK_LEFT,
      DECK_RIGHT,
      DECK_BOTH
   };

   enum Kind
   {
      ACTION_NONE,
      ACTION_TEMPO,        // position: -1 (the slow end) .. 0 (the middle) .. 1 (the fast end)
      ACTION_RANGE,        // SHIFT + BEAT SYNC
      ACTION_TEMPO_RESET,  // BEAT SYNC
      ACTION_MASTER_TEMPO, // SHIFT + CUE
      ACTION_PLAY,
      ACTION_CUE,
      ACTION_LOAD_SLOT,    // a HOT CUE pad: value 1 to 8
      ACTION_SAVE_SLOT,    // SHIFT + a HOT CUE pad: value 1 to 8
      ACTION_JOG,          // the jog's top turned while touched: value < 0 back, > 0 forward
      ACTION_JOG_RELEASE   // the jog's top let go
   };

   struct Action
   {
      Kind kind;
      int value;
      double position;
   };

   // the messages to actions, on its own
   class Translator
   {
   public:
      Translator();

      void SetDeck( Deck d );
      Deck GetDeck() const;
      void SetInverted( bool bOn );   // the tempo fader's direction turned round
      bool IsInverted() const;

      Action Translate( const unsigned char* pData, int nLength );

   private:
      bool Takes( unsigned nDeck ) const;   // deck 0 (left) or 1 (right)

      Deck deck_;
      bool bInverted_;
      unsigned char aMsb_[2];   // the tempo fader's high 7 bits, a deck each (its low 7 bits come after them)
   };
};

} }  // namespace cowkit::originals

#endif
