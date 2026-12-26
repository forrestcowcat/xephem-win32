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
#pragma once
#include <cstdint>
#include <string>
#include <utility>
#include <vector>
#include <windows.h>
namespace yours::platform {
// The UI thread owns the queue. Negative timeout means wait indefinitely.
void pump(int timeoutMs);
void sync(HWND);
POINT origin(HWND, POINT fallback);
void dispose(HWND);
void capture(HWND, bool);
void focus(HWND);
void cursor(HWND,int);
HDC paint(HWND, RECT);
void finish(HWND, HDC);
void raise(HWND);
void beep();
int windowState(HWND); // 1: minimized, 2: maximized, 0: neither
void setWindowState(HWND, int); // the same numbers
void setIcon(HWND, int w, int h, const uint32_t *argb);
RECT screenArea();   // all of the first screen
int refreshRate();   // of it, Hz
RECT workArea(HWND); // of the screen the window is on, in the windows' own coordinates
// The system's clipboard, W6: text with \n line ends
// From any thread: pump() returns soon
void wake();
struct FileAsk {
    HWND owner;
    std::wstring title, folder, name, extension;
    std::vector<std::pair<std::wstring, std::wstring>> filters; // "FITS files", "*.fits;*.fit"
    int filter;                                                 // the first one shown; the one chosen comes back
    bool save, overwrite;
    bool directory{}; // a folder is wanted: SHBrowseForFolderW
};
enum class Answer { Chosen, Cancelled, Impossible };
// The system's own dialog; Impossible: there is none, and then ours comes (comdlg32/chooser.cpp).  Blocks as GetOpenFileName does; other windows go on being painted
Answer chooseFile(FileAsk &, std::wstring &path);
bool openWith(const std::wstring &what); // a page, a file: by the system's program for it
// One bit a pixel, rows of whole bytes, the leftmost in the highest: seen (else the picture below shows), white (else black)
void makeCursor(int id, int hotX, int hotY, int w, int h, const std::vector<unsigned char> &seen, const std::vector<unsigned char> &white);
void copyText(const std::wstring &);
std::wstring pasteText();
} // namespace yours::platform
namespace yours {
platform::Answer chooseHere(platform::FileAsk &, std::wstring &path); // comdlg32/chooser.cpp: where the system has none
}
