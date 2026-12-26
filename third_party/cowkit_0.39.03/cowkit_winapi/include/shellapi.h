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
#include "windows.h"
// CowKit 0.38.08
#define SE_ERR_FNF 2
#define SE_ERR_NOASSOC 31
HINSTANCE ShellExecuteW(HWND, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, INT);
// ---- CowKit 0.38.09
UINT DragQueryFileW(HDROP, UINT, LPWSTR, UINT);
BOOL DragQueryPoint(HDROP, POINT *);
void DragFinish(HDROP);
void DragAcceptFiles(HWND, BOOL);
#ifdef UNICODE
#define DragQueryFile DragQueryFileW
#ifndef ShellExecute
#define ShellExecute ShellExecuteW
#endif
#endif
