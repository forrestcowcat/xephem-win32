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

// See KeyMessages_qt.h.

#include <QCoreApplication>
#include <QString>
#include "KeyMessages_qt.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace cowkit::originals
{
	KeyMessages::KeyMessages(unsigned char* const l,Observer* const o)
	: live(l), observer(o)
	{
		if (QCoreApplication* const app = QCoreApplication::instance())
			app->installNativeEventFilter( this );

#ifdef _WIN32
		// 1.540.80 (requested by Forrest Cowcat): the keyboard's raw input (usage page 1, usage 6), to the window
		// with the keyboard focus, while the program is in front (no RIDEV_INPUTSINK: as DISCL_FOREGROUND)
		RAWINPUTDEVICE device;
		device.usUsagePage = 0x01;
		device.usUsage = 0x06;
		device.dwFlags = 0;
		device.hwndTarget = NULL;
		raw = RegisterRawInputDevices( &device, 1, sizeof(device) ) != FALSE;

		if (observer)
			observer->Line( raw ? QStringLiteral("keys from raw input (WM_INPUT)") : QStringLiteral("raw input not registered: keys from the key messages") );
#endif
	}

	KeyMessages::~KeyMessages()
	{
#ifdef _WIN32
		if (raw)
		{
			RAWINPUTDEVICE device;
			device.usUsagePage = 0x01;
			device.usUsage = 0x06;
			device.dwFlags = RIDEV_REMOVE;
			device.hwndTarget = NULL;
			RegisterRawInputDevices( &device, 1, sizeof(device) );
		}
#endif
		if (QCoreApplication* const app = QCoreApplication::instance())
			app->removeNativeEventFilter( this );
	}

	unsigned int KeyMessages::RawCode(const unsigned int makeCode,const unsigned int flags,const unsigned int vKey)
	{
		enum
		{
			KEY_E0 = 0x2, // RI_KEY_E0
			KEY_E1 = 0x4  // RI_KEY_E1
		};

		if (vKey == 0x13) // VK_PAUSE (E1 1D 45)
			return 0xC5;   // DIK_PAUSE

		if (vKey == 0xFF) // a part of a key sent as two (Pause's second half): no key
			return 0;

		if (vKey == 0x90) // VK_NUMLOCK
			return 0x45;   // DIK_NUMLOCK

		if ((flags & KEY_E1) || !makeCode || makeCode > 0x7F)
			return 0;

		if ((flags & KEY_E0) && (makeCode == 0x2A || makeCode == 0x36))
			return 0; // the fake Shift around the arrows, Insert ... with Num Lock on

		return makeCode | ((flags & KEY_E0) ? 0x80U : 0x00U);
	}

	unsigned int KeyMessages::Code(const unsigned long long wParam,const long long lParam)
	{
		const unsigned int scan = static_cast<unsigned int>(lParam >> 16) & 0xFFU;
		const bool extended = (lParam & (1LL << 24)) != 0;

		if (wParam == 0x13) // VK_PAUSE: Windows gives it Num Lock's scan code
			return 0xC5;     // DIK_PAUSE

		if (wParam == 0x90) // VK_NUMLOCK (with the extended flag)
			return 0x45;     // DIK_NUMLOCK

		if (!scan)
			return 0;

		return (scan & 0x7FU) | (extended ? 0x80U : 0x00U);
	}

	bool KeyMessages::nativeEventFilter(const QByteArray& type,void* const message,qintptr*)
	{
#ifdef _WIN32
		if (type != "windows_generic_MSG" || !message)
			return false;

		const MSG& msg = *static_cast<const MSG*>(message);

		switch (msg.message)
		{
			case WM_INPUT: // 1.540.80, requested by Forrest Cowcat: the keyboard itself
			{
				if (!raw)
					break;

				RAWINPUT input;
				UINT size = sizeof(input);

				if (GetRawInputData( reinterpret_cast<HRAWINPUT>(msg.lParam), RID_INPUT, &input, &size, sizeof(RAWINPUTHEADER) ) == UINT(-1) || input.header.dwType != RIM_TYPEKEYBOARD)
					break;

				const RAWKEYBOARD& key = input.data.keyboard;
				const unsigned int code = RawCode( key.MakeCode, key.Flags, key.VKey );
				const bool down = !(key.Flags & RI_KEY_BREAK);

				if (code)
				{
					const unsigned int before = live[code];
					live[code] = down ? 0x80 : 0x00;

					if (observer)
						observer->Raw( key.VKey, key.MakeCode, key.Flags, down, code, before, live[code], live );
				}
				else if (observer)
				{
					observer->Raw( key.VKey, key.MakeCode, key.Flags, down, 0, 0, 0, live );
				}

				break; // (Windows' own handling of WM_INPUT still runs: false below)
			}

			case WM_KEYDOWN:
			case WM_SYSKEYDOWN:
			case WM_KEYUP:
			case WM_SYSKEYUP:

				// 1.540.80: with raw input the key messages only go to the key log (the input method may hold some back)
				if (raw)
				{
					if (observer)
						observer->Message( unsigned(msg.message), msg.wParam, msg.lParam, Code( msg.wParam, msg.lParam ), 0, 0, live, true );

					break;
				}

				if (const unsigned int code = Code( msg.wParam, msg.lParam ))
				{
					const unsigned int before = live[code];
					live[code] = (msg.message == WM_KEYDOWN || msg.message == WM_SYSKEYDOWN) ? 0x80 : 0x00;

					if (observer) // 1.540.78, requested by Forrest Cowcat: the key log (Nestopia's NESTOPIA_KEYLOG)
						observer->Message( unsigned(msg.message), msg.wParam, msg.lParam, code, before, live[code], live, false );
				}
				else if (observer)
				{
					observer->Message( unsigned(msg.message), msg.wParam, msg.lParam, 0, 0, 0, live, false );
				}

				break;

			default:
				break;
		}
#else
		Q_UNUSED( type );
		Q_UNUSED( message );
#endif
		return false; // (Qt still gets the message: the menus' keys, the dialogs)
	}
}
