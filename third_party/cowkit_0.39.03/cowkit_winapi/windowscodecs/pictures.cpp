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
// PNG: the rows with the filter "Up" where it helps, deflate with fixed Huffman codes and matches from a hash table.
// JPEG: baseline, 4:4:4, the tables of the standard's annex K.
#include "pictures.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <utility>
namespace yours {
namespace {
using Bytes = std::vector<unsigned char>;
struct LowFirst { // deflate's bits
    Bytes &to;
    uint32_t held = 0;
    int n = 0;
    void put(unsigned v, int bits) {
        held |= v << n;
        for (n += bits; n >= 8; n -= 8, held >>= 8)
            to.push_back(static_cast<unsigned char>(held));
    }
    void code(unsigned v, int bits) { // Huffman codes begin with their highest bit
        unsigned r = 0;
        for (int i = 0; i < bits; ++i)
            r |= (v >> i & 1) << (bits - 1 - i);
        put(r, bits);
    }
    void letter(unsigned v) {
        if (v < 144) code(48 + v, 8);
        else if (v < 256) code(400 + v - 144, 9);
        else if (v < 280) code(v - 256, 7);
        else code(192 + v - 280, 8);
    }
};
void deflate(const Bytes &in, Bytes &out) {
    out.push_back(0x78);
    out.push_back(0x01);
    LowFirst b{out};
    b.put(1, 1);
    b.put(1, 2);
    std::vector<int64_t> last(1 << 15, -1);
    const size_t n = in.size();
    for (size_t i = 0; i < n;) {
        size_t len = 0, back = 0;
        if (i + 3 < n) {
            uint32_t v;
            std::memcpy(&v, &in[i], 4);
            auto &slot = last[(v * 2654435761u) >> 17];
            if (slot >= 0 && i - size_t(slot) <= 32768) {
                back = i - size_t(slot);
                const size_t most = std::min<size_t>(258, n - i);
                while (len < most && in[i + len] == in[i + len - back])
                    ++len;
            }
            slot = int64_t(i);
        }
        if (len < 4) {
            b.letter(in[i++]);
            continue;
        }
        // length and distance: a code for each power of two in four (two) parts, and the rest in plain bits
        if (len == 258)
            b.letter(285);
        else {
            const unsigned v = unsigned(len - 3);
            int e = 0;
            while (v >> (e + 3))
                ++e;
            b.letter(257 + unsigned(e) * 4 + (v >> e));
            b.put(v & ((1u << e) - 1), e);
        }
        const unsigned d = unsigned(back - 1);
        int e = 0;
        while (d >> (e + 2))
            ++e;
        b.code(unsigned(e) * 2 + (d >> e), 5);
        b.put(d & ((1u << e) - 1), e);
        i += len;
    }
    b.letter(256);
    b.put(0, 7);
    uint32_t p = 1, q = 0;
    for (auto c : in) {
        p = (p + c) % 65521;
        q = (q + p) % 65521;
    }
    for (auto v : {q >> 8, q, p >> 8, p})
        out.push_back(static_cast<unsigned char>(v));
}
void four(Bytes &to, uint32_t v) {
    for (int s = 24; s >= 0; s -= 8)
        to.push_back(static_cast<unsigned char>(v >> s));
}
void chunk(Bytes &to, const char *name, const Bytes &data) {
    four(to, uint32_t(data.size()));
    const size_t from = to.size();
    to.insert(to.end(), name, name + 4);
    to.insert(to.end(), data.begin(), data.end());
    uint32_t c = ~0u;
    for (size_t i = from; i < to.size(); ++i) {
        c ^= to[i];
        for (int k = 0; k < 8; ++k)
            c = c >> 1 ^ (c & 1 ? 0xedb88320u : 0);
    }
    four(to, ~c);
}
} // namespace
Bytes pngOf(const unsigned char *bgr, unsigned w, unsigned h, size_t stride) {
    Bytes out{0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n'}, head, raw, packed;
    four(head, w);
    four(head, h);
    for (int v : {8, 2, 0, 0, 0})
        head.push_back(static_cast<unsigned char>(v));
    raw.reserve((size_t(w) * 3 + 1) * h);
    for (unsigned y = 0; y < h; ++y) {
        const auto row = bgr + y * stride, above = y ? row - stride : nullptr;
        raw.push_back(above ? 2 : 0);
        for (unsigned x = 0; x < w; ++x)
            for (int k = 2; k >= 0; --k)
                raw.push_back(static_cast<unsigned char>(row[x * 3 + unsigned(k)] - (above ? above[x * 3 + unsigned(k)] : 0)));
    }
    deflate(raw, packed);
    chunk(out, "IHDR", head);
    chunk(out, "IDAT", packed);
    chunk(out, "IEND", {});
    return out;
}
namespace {
const unsigned char zigzag[64]{0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28,
                               35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63};
const unsigned char light[64]{16, 11, 10, 16, 24, 40, 51, 61, 12, 12, 14, 19, 26, 58, 60, 55, 14, 13, 16, 24, 40, 57, 69, 56, 14, 17, 22, 29, 51, 87, 80, 62,
                              18, 22, 37, 56, 68, 109, 103, 77, 24, 35, 55, 64, 81, 104, 113, 92, 49, 64, 78, 87, 103, 121, 120, 101, 72, 92, 95, 98, 112, 100, 103, 99};
const unsigned char colours[16]{17, 18, 24, 47, 18, 21, 26, 66, 24, 26, 56, 99, 47, 66, 99, 99}; // the corner, 99 elsewhere
struct Codes {
    unsigned char lengths[16];
    Bytes symbols;
    unsigned code[256]{};
    int bits[256]{};
    void make() {
        unsigned c = 0;
        size_t at = 0;
        for (int n = 1; n <= 16; ++n, c <<= 1)
            for (int i = 0; i < lengths[n - 1]; ++i, ++c)
                code[symbols[at]] = c, bits[symbols[at++]] = n;
    }
};
// One table for the steps of the mean and one for the rest, for light and colour alike: a few bytes more in the picture,
// 400 fewer numbers here
Codes meanCodes() {
    Codes c{{0, 1, 5, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0}, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}, {}, {}};
    c.make();
    return c;
}
Codes restCodes() {
    Codes c{{0, 2, 1, 3, 3, 2, 4, 3, 5, 5, 4, 4, 0, 0, 1, 0x7d},
            {0x01, 0x02, 0x03, 0x00, 0x04, 0x11, 0x05, 0x12, 0x21, 0x31, 0x41, 0x06, 0x13, 0x51, 0x61, 0x07, 0x22, 0x71, 0x14, 0x32, 0x81, 0x91, 0xa1, 0x08, 0x23, 0x42, 0xb1, 0xc1,
             0x15, 0x52, 0xd1, 0xf0, 0x24, 0x33, 0x62, 0x72, 0x82}, {}, {}};
    for (int run = 0; run < 16; ++run) // the long ones, in the order of their numbers
        for (int size = 1; size <= 10; ++size)
            if (const auto s = static_cast<unsigned char>(run << 4 | size); std::find(c.symbols.begin(), c.symbols.end(), s) == c.symbols.end())
                c.symbols.push_back(s);
    c.make();
    return c;
}
struct HighFirst {
    Bytes &to;
    uint32_t held = 0;
    int n = 0;
    void put(unsigned v, int bits) {
        held = held << bits | (v & ((1u << bits) - 1));
        for (n += bits; n >= 8; n -= 8) {
            to.push_back(static_cast<unsigned char>(held >> (n - 8)));
            if (to.back() == 0xff)
                to.push_back(0);
        }
    }
};
int sizeOf(int v) {
    int n = 0;
    for (v = std::abs(v); v; v >>= 1)
        ++n;
    return n;
}
} // namespace
Bytes jpegOf(const unsigned char *bgr, unsigned w, unsigned h, size_t stride, int quality) {
    const int scale = quality < 50 ? 5000 / std::max(1, quality) : 200 - 2 * std::min(100, quality);
    unsigned char q[2][64];
    for (int i = 0; i < 64; ++i) {
        const int c = i % 8 < 4 && i / 8 < 4 ? colours[i / 8 * 4 + i % 8] : 99;
        q[0][i] = static_cast<unsigned char>(std::clamp((light[i] * scale + 50) / 100, 1, 255));
        q[1][i] = static_cast<unsigned char>(std::clamp((c * scale + 50) / 100, 1, 255));
    }
    static const Codes mean = meanCodes(), rest = restCodes();
    Bytes out{0xff, 0xd8, 0xff, 0xe0, 0, 16, 'J', 'F', 'I', 'F', 0, 1, 1, 0, 0, 1, 0, 1, 0, 0};
    auto add = [&](std::initializer_list<int> v) {
        for (int x : v)
            out.push_back(static_cast<unsigned char>(x));
    };
    for (int t = 0; t < 2; ++t) {
        add({0xff, 0xdb, 0, 67, t});
        for (auto z : zigzag)
            out.push_back(q[t][z]);
    }
    add({0xff, 0xc0, 0, 17, 8, int(h >> 8), int(h), int(w >> 8), int(w), 3, 1, 0x11, 0, 2, 0x11, 1, 3, 0x11, 1});
    for (auto t : {&mean, &rest}) {
        const int n = 19 + int(t->symbols.size());
        add({0xff, 0xc4, n >> 8, n, t == &rest ? 0x10 : 0});
        out.insert(out.end(), t->lengths, t->lengths + 16);
        out.insert(out.end(), t->symbols.begin(), t->symbols.end());
    }
    add({0xff, 0xda, 0, 12, 3, 1, 0, 2, 0, 3, 0, 0, 63, 0});
    float wave[8][8];
    for (int u = 0; u < 8; ++u)
        for (int x = 0; x < 8; ++x)
            wave[u][x] = float((u ? 0.5 : 0.35355339) * std::cos((2 * x + 1) * u * 3.14159265358979 / 16));
    HighFirst b{out};
    int before[3]{};
    for (unsigned y = 0; y < h; y += 8)
        for (unsigned x = 0; x < w; x += 8)
            for (int k = 0; k < 3; ++k) {
                float in[8][8], half[8][8];
                for (unsigned j = 0; j < 8; ++j)
                    for (unsigned i = 0; i < 8; ++i) {
                        const auto p = bgr + std::min(y + j, h - 1) * stride + std::min(x + i, w - 1) * 3;
                        const float B = p[0], G = p[1], R = p[2];
                        in[j][i] = k == 0 ? 0.299f * R + 0.587f * G + 0.114f * B - 128 : k == 1 ? -0.168736f * R - 0.331264f * G + 0.5f * B : 0.5f * R - 0.418688f * G - 0.081312f * B;
                    }
                for (int j = 0; j < 8; ++j)
                    for (int u = 0; u < 8; ++u) {
                        float s = 0;
                        for (int i = 0; i < 8; ++i)
                            s += in[j][i] * wave[u][i];
                        half[j][u] = s;
                    }
                int c[64];
                for (int z = 0; z < 64; ++z) {
                    const int u = zigzag[z] % 8, v = zigzag[z] / 8;
                    float s = 0;
                    for (int j = 0; j < 8; ++j)
                        s += half[j][u] * wave[v][j];
                    c[z] = int(std::lround(s / q[k > 0][zigzag[z]]));
                }
                const int step = c[0] - std::exchange(before[k], c[0]);
                int n = sizeOf(step), run = 0;
                b.put(mean.code[n], mean.bits[n]);
                b.put(unsigned(step < 0 ? step - 1 : step), n);
                for (int z = 1; z < 64; ++z) {
                    if (!c[z]) {
                        ++run;
                        continue;
                    }
                    for (; run > 15; run -= 16)
                        b.put(rest.code[0xf0], rest.bits[0xf0]);
                    n = sizeOf(c[z]);
                    b.put(rest.code[run << 4 | n], rest.bits[run << 4 | n]);
                    b.put(unsigned(c[z] < 0 ? c[z] - 1 : c[z]), n);
                    run = 0;
                }
                if (run)
                    b.put(rest.code[0], rest.bits[0]);
            }
    b.put(127, 7);
    add({0xff, 0xd9});
    return out;
}
} // namespace yours
