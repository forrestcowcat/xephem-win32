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

// CowKit 0.37.35.02 (requested by Forrest Cowcat: "原版 win32 有 qt 没有的东西 你也要收进猫包"): from Nestopia Qt
// 1.540.93 (NstQtKeyMessages, 1.540.51), where it was the port's own code: what the original's Win32 had and Qt has not.
// The notes below are that file's; "the original" is Nestopia 1.40.

// Qt port: NEW FILE (1.540.51), no original counterpart: the keyboard on Windows, read from the keyboard's
// messages themselves (WM_KEYDOWN / WM_KEYUP, WM_SYSKEYDOWN / WM_SYSKEYUP) by a native event filter, as
// DirectInput read them: each key's state (0x80 down) at its DirectInput code, the scan code with 0x80
// added for the extended keys (lParam bit 24). Qt 6.12's key events on Windows lost that flag: the arrow
// keys read as the keypad's 4 / 8 / 6 / 2 (found by Forrest Cowcat on Windows 10: "Set" mapped the arrows
// to Num 4 ..., and the original's default arrow keys did not work in the game). A file of its own:
// <windows.h> defines names (VK_xxx, MapVirtualKey) that NstDirectInput.cpp has itself.
// Used by Nestopia's DirectInput::Keyboard::Filter (NstDirectInput.cpp) on Windows only.
// The codes: KeyCodes.h (DIK_xxx).
// 1.540.80 (requested by Forrest Cowcat): the keys from raw input (WM_INPUT, RegisterRawInputDevices), as the
// original's DirectInput read them: from the keyboard itself, before the input method. On a Windows 10 computer, with
// Microsoft Pinyin on, holding Right and pressing X sent no WM_KEYDOWN for the X at all (nestopia-keys.txt,
// 1.540.78), while Notepad got the x: the key messages had been the wrong source. The key messages are still
// read when raw input cannot be registered, and are still written to the key log.

#pragma once

#include <QAbstractNativeEventFilter>

QT_BEGIN_NAMESPACE   // (0.39.00: a Qt built with -qtnamespace, Vital's VST3)
class QString;
QT_END_NAMESPACE

namespace cowkit::originals
{
	class KeyMessages : public QAbstractNativeEventFilter
	{
	public:

		// 0.37.35.02: what the filter sees, for a key log (Nestopia's NESTOPIA_KEYLOG, nestopia-keys.txt). Was Nestopia's
		// KeyLog called from here; now the program gives one of these (or none) and the filter calls it.
		struct Observer
		{
			virtual ~Observer() = default;

			// a line as it is
			virtual void Line(const QString&) = 0;

			// a key message: msg (WM_KEYDOWN ...), wParam / lParam, the DirectInput code (0: none), the key's state before
			// and after, the 256 states; logOnly: the keys come from raw input, the message is only seen, not used
			virtual void Message(unsigned msg,unsigned long long wParam,long long lParam,unsigned code,unsigned before,unsigned after,const unsigned char* live,bool logOnly) = 0;

			// a raw input keyboard report (RAWKEYBOARD's VKey, MakeCode, Flags), down or up, the DirectInput code (0: none),
			// the key's state before and after, the 256 states
			virtual void Raw(unsigned vKey,unsigned makeCode,unsigned flags,bool down,unsigned code,unsigned before,unsigned after,const unsigned char* live) = 0;
		};

		// live: 256 key states, written on each key message (installed on the application while this lives);
		// observer: told of each key message and raw report (none: nothing is told; it must outlive this)
		explicit KeyMessages(unsigned char* live,Observer* observer = nullptr);
		~KeyMessages() override;

		// the DirectInput code of a key message's wParam / lParam (0: none); the tests
		static unsigned int Code(unsigned long long wParam,long long lParam);

		// 1.540.80: the DirectInput code of a raw input keyboard report (RAWKEYBOARD's MakeCode, Flags, VKey; 0: none,
		// as the fake Shift the keyboard sends around the arrows with Num Lock on); the tests
		static unsigned int RawCode(unsigned int makeCode,unsigned int flags,unsigned int vKey);

		// 1.540.80: whether the keys come from raw input (registered; else from the key messages, as 1.540.51-79)
		bool Raw() const { return raw; }

		bool nativeEventFilter(const QByteArray& type,void* message,qintptr* result) override;

	private:

		[[maybe_unused]] unsigned char* const live;   // [patched] 0.37.42.00: [[maybe_unused]] (only used on Windows; Clang said so elsewhere)
		[[maybe_unused]] Observer* const observer;
		bool raw = false;
	};
}

