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
// RIFF files (CowKit 0.38.09): the whole file is in memory while it is open, and goes to the disk when it is closed
#include "../core/state.h"
#include <cstring>
#include <fstream>
#include <iterator>
#include <mmsystem.h>
using namespace yours;
namespace {
struct Riff {
    std::string path; // empty: memory of the program's
    std::vector<char> data;
    size_t at{};
    bool writes{}, dirty{}, bad{};
    std::vector<char> window;
    size_t windowAt{};
};
std::map<HMMIO, std::shared_ptr<Riff>> open_;
std::shared_ptr<Riff> of(HMMIO h) {
    auto i = open_.find(h);
    return i == open_.end() ? nullptr : i->second;
}
void put(Riff &f, const void *p, size_t n) {
    if (f.at + n > f.data.size())
        f.data.resize(f.at + n);
    std::memcpy(f.data.data() + f.at, p, n);
    f.at += n;
    f.dirty = true;
}
MMRESULT store(Riff &f) {
    if (f.path.empty() || !f.dirty)
        return MMSYSERR_NOERROR;
    std::ofstream o(f.path, std::ios::binary | std::ios::trunc);
    o.write(f.data.data(), std::streamsize(f.data.size()));
    f.dirty = false;
    return o.good() ? MMSYSERR_NOERROR : MMIOERR_CANNOTWRITE;
}
} // namespace
HMMIO mmioOpenW(LPWSTR name, MMIOINFO *info, DWORD how) {
    auto f = std::make_shared<Riff>();
    f->writes = how & (MMIO_WRITE | MMIO_READWRITE);
    if (!name) {
        if (!info || !info->pchBuffer || info->cchBuffer <= 0) {
            missing("mmioOpenW without a file or memory");
            return nullptr;
        }
        f->data.assign(info->pchBuffer, info->pchBuffer + info->cchBuffer);
    } else {
        f->path = systemPath(name);
        if (how & MMIO_CREATE) {
            f->dirty = true;
            if (!std::ofstream(f->path, std::ios::binary | std::ios::trunc))
                return nullptr;
        } else {
            std::ifstream i(f->path, std::ios::binary);
            if (!i)
                return nullptr;
            f->data.assign(std::istreambuf_iterator<char>(i), {});
        }
    }
    static uintptr_t serial = 0x700000;
    auto h = HMMIO(++serial);
    open_[h] = f;
    return h;
}
MMRESULT mmioClose(HMMIO h, UINT) {
    auto f = of(h);
    if (!f)
        return 5; // MMSYSERR_INVALHANDLE
    auto r = store(*f);
    open_.erase(h);
    return r;
}
MMRESULT mmioFlush(HMMIO h, UINT) {
    auto f = of(h);
    return f ? store(*f) : 5;
}
LONG mmioRead(HMMIO h, HPSTR to, LONG n) {
    auto f = of(h);
    if (!f || n < 0)
        return -1;
    const auto some = std::min(size_t(n), f->data.size() - std::min(f->at, f->data.size()));
    if (some)
        std::memcpy(to, f->data.data() + f->at, some);
    f->at += some;
    return LONG(some);
}
LONG mmioWrite(HMMIO h, const char *from, LONG n) {
    auto f = of(h);
    if (!f || !f->writes || n < 0)
        return -1;
    put(*f, from, size_t(n));
    return n;
}
LONG mmioSeek(HMMIO h, LONG to, int from) {
    auto f = of(h);
    if (!f)
        return -1;
    const auto at = int64_t(to) + (from == SEEK_SET ? 0 : from == SEEK_CUR ? int64_t(f->at) : int64_t(f->data.size()));
    if (at < 0 || (!f->writes && at > int64_t(f->data.size())))
        return -1;
    f->at = size_t(at);
    return LONG(at);
}
MMRESULT mmioDescend(HMMIO h, MMCKINFO *c, const MMCKINFO *parent, UINT how) {
    auto f = of(h);
    if (!f || !c)
        return 5;
    const size_t end = parent ? size_t(parent->dwDataOffset) + parent->cksize : f->data.size();
    const auto want = c->ckid, form = c->fccType;
    for (;;) {
        DWORD head[3]{};
        if (f->at + 8 > std::min(end, f->data.size()))
            return 265; // MMIOERR_CHUNKNOTFOUND
        std::memcpy(head, f->data.data() + f->at, 8);
        const bool list = head[0] == FOURCC_RIFF || head[0] == FOURCC_LIST;
        if (list && f->at + 12 <= f->data.size())
            std::memcpy(head + 2, f->data.data() + f->at + 8, 4);
        const bool good = how & MMIO_FINDCHUNK ? head[0] == want : how & MMIO_FINDRIFF ? head[0] == FOURCC_RIFF && head[2] == form :
                          how & MMIO_FINDLIST ? head[0] == FOURCC_LIST && head[2] == form : true;
        if (good) {
            *c = {head[0], head[1], list ? head[2] : 0, DWORD(f->at + 8), 0};
            f->at += list ? 12 : 8;
            return MMSYSERR_NOERROR;
        }
        f->at += 8 + size_t(head[1]) + (head[1] & 1);
    }
}
MMRESULT mmioAscend(HMMIO h, MMCKINFO *c, UINT) {
    auto f = of(h);
    if (!f || !c)
        return 5;
    if (c->dwFlags & MMIO_DIRTY) { // just written: its size, and an even end
        const auto size = DWORD(f->at - c->dwDataOffset);
        if (size & 1) {
            char zero = 0;
            put(*f, &zero, 1);
        }
        const auto after = f->at;
        c->cksize = size;
        f->at = c->dwDataOffset - 4;
        put(*f, &size, 4);
        f->at = after;
        c->dwFlags = 0;
        return MMSYSERR_NOERROR;
    }
    f->at = size_t(c->dwDataOffset) + c->cksize + (c->cksize & 1);
    return MMSYSERR_NOERROR;
}
MMRESULT mmioCreateChunk(HMMIO h, MMCKINFO *c, UINT how) {
    auto f = of(h);
    if (!f || !c || !f->writes)
        return MMIOERR_CANNOTWRITE;
    const bool riff = how & MMIO_CREATERIFF, list = how & MMIO_CREATELIST;
    if (riff || list)
        c->ckid = riff ? FOURCC_RIFF : FOURCC_LIST;
    put(*f, &c->ckid, 4);
    put(*f, &c->cksize, 4);
    c->dwDataOffset = DWORD(f->at);
    c->dwFlags = MMIO_DIRTY;
    if (riff || list)
        put(*f, &c->fccType, 4);
    return MMSYSERR_NOERROR;
}
// The buffer a program writes to by itself: 8 KB at a time
static void openWindow(Riff &f, MMIOINFO *i) {
    f.windowAt = f.at;
    f.window.assign(8192, 0);
    const auto there = std::min(f.window.size(), f.data.size() - std::min(f.at, f.data.size()));
    if (there)
        std::memcpy(f.window.data(), f.data.data() + f.at, there);
    i->pchBuffer = i->pchNext = f.window.data();
    i->cchBuffer = LONG(f.window.size());
    i->pchEndRead = i->pchBuffer + there;
    i->pchEndWrite = i->pchBuffer + f.window.size();
    i->lBufOffset = LONG(f.at);
}
static void closeWindow(Riff &f, const MMIOINFO *i) {
    const auto n = size_t(i->pchNext - f.window.data());
    f.at = f.windowAt;
    if (i->dwFlags & MMIO_DIRTY)
        put(f, f.window.data(), n);
    else
        f.at += n;
}
MMRESULT mmioGetInfo(HMMIO h, MMIOINFO *i, UINT) {
    auto f = of(h);
    if (!f || !i)
        return 5;
    *i = {};
    i->hmmio = h;
    openWindow(*f, i);
    return MMSYSERR_NOERROR;
}
MMRESULT mmioAdvance(HMMIO h, MMIOINFO *i, UINT) {
    auto f = of(h);
    if (!f || !i || f->window.empty())
        return 5;
    closeWindow(*f, i);
    i->dwFlags &= ~DWORD(MMIO_DIRTY);
    openWindow(*f, i);
    return MMSYSERR_NOERROR;
}
MMRESULT mmioSetInfo(HMMIO h, const MMIOINFO *i, UINT) {
    auto f = of(h);
    if (!f || !i || f->window.empty())
        return 5;
    closeWindow(*f, i);
    f->window.clear();
    return MMSYSERR_NOERROR;
}
