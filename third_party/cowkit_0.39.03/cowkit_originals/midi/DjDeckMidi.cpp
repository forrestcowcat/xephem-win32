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

// DjDeckMidi.cpp -- see DjDeckMidi.h. CowKit 0.37.35.55.03, requested by Forrest Cowcat; the code as it was in
// Nestopia Qt 1.540.87's NstQtMidiDeck.cpp (the tabs kept)

#include <cowkit_originals/midi/DjDeckMidi.h>
#include <algorithm>
#include <cstdlib>

namespace cowkit { namespace originals {

	namespace
	{
		// the DDJ-FLX4's messages (Mixxx's Pioneer-DDJ-FLX4.midi.xml)
		enum
		{
			CC_TEMPO_MSB   = 0x00, // the tempo fader: 14 bits, the high 7 first
			CC_TEMPO_LSB   = 0x20, // then the low 7: the value is set with these
			CC_JOG_TOP     = 0x22, // the jog wheel turned while touched on top: 64 still, < 64 back, > 64 forward
			NOTE_PLAY      = 0x0B,
			NOTE_CUE       = 0x0C,
			NOTE_SHIFT_CUE = 0x48,
			NOTE_SYNC      = 0x58,
			NOTE_SHIFT_SYNC= 0x60,
			NOTE_JOG_TOUCH = 0x36, // the jog's top touched (velocity 127) and let go (0)
			NOTE_SHIFT_JOG_TOUCH = 0x67,
			PADS_LEFT      = 7,    // the pads' MIDI channel (0-based): deck 1's, deck 1's with SHIFT, deck 2's, deck 2's with SHIFT
			PADS_LEFT_SHIFT  = 8,
			PADS_RIGHT     = 9,
			PADS_RIGHT_SHIFT = 10,
			FADER_MIDDLE   = 0x2000,
			FADER_DETENT   = 64    // around the middle: 0 (the fader's centre click is not exact)
		};
	}

	DjDeckMidi::Translator::Translator()
	: deck_(DECK_LEFT), bInverted_(false)
	{
		aMsb_[0] = aMsb_[1] = FADER_MIDDLE >> 7;
	}

	void DjDeckMidi::Translator::SetDeck(const Deck d)
	{
		deck_ = d;
	}

	DjDeckMidi::Deck DjDeckMidi::Translator::GetDeck() const
	{
		return deck_;
	}

	void DjDeckMidi::Translator::SetInverted(const bool bOn)
	{
		bInverted_ = bOn;
	}

	bool DjDeckMidi::Translator::IsInverted() const
	{
		return bInverted_;
	}

	bool DjDeckMidi::Translator::Takes(const unsigned d) const
	{
		return deck_ == DECK_BOTH || (d == 0 && deck_ == DECK_LEFT) || (d == 1 && deck_ == DECK_RIGHT);
	}

	DjDeckMidi::Action DjDeckMidi::Translator::Translate(const unsigned char* const data,const int length)
	{
		Action action = { ACTION_NONE, 0, 0.0 };

		if (!data || length < 3)
			return action;

		const unsigned type = data[0] & 0xF0U;
		const unsigned channel = data[0] & 0x0FU;
		const unsigned d1 = data[1] & 0x7FU;
		const unsigned d2 = data[2] & 0x7FU;

		if (type == 0xB0 && channel < 2 && Takes( channel ))
		{
			if (d1 == CC_TEMPO_MSB)
			{
				aMsb_[channel] = static_cast<unsigned char>(d2);
			}
			else if (d1 == CC_TEMPO_LSB)
			{
				// 0 .. 16383, the middle 8192; the fader's far end (the higher value) is the fast end, as a
				// CDJ's lower end (bInverted_: the other way round)
				const int full = int(aMsb_[channel]) << 7 | int(d2);
				const int offset = full - FADER_MIDDLE;
				double position = (std::abs( offset ) <= FADER_DETENT) ? 0.0 : double(offset) / (FADER_MIDDLE - 1);
				position = std::max( -1.0, std::min( 1.0, position ) );

				action.kind = ACTION_TEMPO;
				action.position = bInverted_ ? -position : position;
			}
			else if (d1 == CC_JOG_TOP && d2 != 64)
			{
				action.kind = ACTION_JOG;
				action.value = int(d2) - 64;
			}
		}
		else if ((type == 0x90 || type == 0x80) && channel < 2 && Takes( channel ))
		{
			const bool pressed = (type == 0x90 && d2 > 0);

			if (!pressed)
			{
				if (d1 == NOTE_JOG_TOUCH || d1 == NOTE_SHIFT_JOG_TOUCH)
					action.kind = ACTION_JOG_RELEASE;
			}
			else switch (d1)
			{
				case NOTE_PLAY:       action.kind = ACTION_PLAY;         break;
				case NOTE_CUE:        action.kind = ACTION_CUE;          break;
				case NOTE_SYNC:       action.kind = ACTION_TEMPO_RESET;  break;
				case NOTE_SHIFT_SYNC: action.kind = ACTION_RANGE;        break;
				case NOTE_SHIFT_CUE:  action.kind = ACTION_MASTER_TEMPO; break;
			}
		}
		else if (type == 0x90 && d2 > 0 && d1 < 8 && channel >= PADS_LEFT && channel <= PADS_RIGHT_SHIFT)
		{
			// the HOT CUE pads: 1 to 8
			const unsigned padsDeck = (channel == PADS_LEFT || channel == PADS_LEFT_SHIFT) ? 0 : 1;

			if (Takes( padsDeck ))
			{
				const bool shift = (channel == PADS_LEFT_SHIFT || channel == PADS_RIGHT_SHIFT);
				action.kind = shift ? ACTION_SAVE_SLOT : ACTION_LOAD_SLOT;
				action.value = int(d1) + 1;
			}
		}

		return action;
	}

} }  // namespace cowkit::originals
