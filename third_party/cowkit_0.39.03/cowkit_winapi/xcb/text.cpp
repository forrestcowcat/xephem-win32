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
// Text: fontconfig finds the file, FreeType draws.  One font a run: a character the font has not got is its box
// (Chinese and other fallbacks: NOT PORTED YET, put off by Forrest Cowcat).
#include "platform.h"
#include <cmath>
#include <fontconfig/fontconfig.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_OUTLINE_H
#include FT_SYNTHESIS_H
#include FT_TRUETYPE_TABLES_H
namespace yours::platform {
std::string utf8(const std::wstring &s) {
    std::string o;
    for (auto w : s) {
        auto c = uint32_t(w);
        if (c < 0x80)
            o += char(c);
        else if (c < 0x800)
            (o += char(0xc0 | c >> 6)) += char(0x80 | (c & 63));
        else if (c < 0x10000)
            ((o += char(0xe0 | c >> 12)) += char(0x80 | (c >> 6 & 63))) += char(0x80 | (c & 63));
        else
            (((o += char(0xf0 | c >> 18)) += char(0x80 | (c >> 12 & 63))) += char(0x80 | (c >> 6 & 63))) +=
                char(0x80 | (c & 63));
    }
    return o;
}
namespace {
FT_Library lib{};
struct Glyph {
    std::vector<unsigned char> bits; // 0..255 of the ink
    int w{}, h{}, left{}, top{}, advance{};
};
struct Face {
    FT_Face ft{};
    int ascent{}, descent{}, average{}, widest{};
    bool plain{}, slant{}, heavy{};
    std::map<wchar_t, Glyph> glyphs;
};
struct Loaded {
    std::vector<unsigned char> data;
    std::vector<std::pair<std::string, int>> families;
};
std::map<intptr_t, std::shared_ptr<Loaded>> loaded;
std::map<std::string, std::unique_ptr<Face>> faces;
int scaled(FT_Face f, int units, bool up = true) {
    double v = double(units) * f->size->metrics.y_ppem / f->units_per_EM;
    return int(up ? std::ceil(v - .01) : v + .5);
}
// GDI's cell: the OS/2 table's Win ascent and descent
void cell(FT_Face f, int &up, int &down) {
    auto os2 = static_cast<TT_OS2 *>(FT_Get_Sfnt_Table(f, FT_SFNT_OS2));
    bool win = os2 && os2->version != 0xffff && os2->usWinAscent + os2->usWinDescent > 0;
    up = win ? os2->usWinAscent : f->ascender;
    down = win ? os2->usWinDescent : -f->descender;
}
bool openFile(const std::string &name, const LOGFONTW &f, FT_Face &out, bool &heavy, bool &slant) {
    auto p = FcPatternCreate();
    if (!name.empty())
        FcPatternAddString(p, FC_FAMILY, reinterpret_cast<const FcChar8 *>(name.c_str()));
    // Windows' dialog fonts and an empty name: the system's sans serif
    FcPatternAddString(p, FC_FAMILY, reinterpret_cast<const FcChar8 *>("sans-serif"));
    FcPatternAddInteger(p, FC_WEIGHT, f.lfWeight >= FW_BOLD ? FC_WEIGHT_BOLD : FC_WEIGHT_REGULAR);
    FcPatternAddInteger(p, FC_SLANT, f.lfItalic ? FC_SLANT_ITALIC : FC_SLANT_ROMAN);
    FcPatternAddBool(p, FC_OUTLINE, FcTrue);
    FcConfigSubstitute(nullptr, p, FcMatchPattern);
    FcDefaultSubstitute(p);
    FcResult why{};
    auto m = FcFontMatch(nullptr, p, &why);
    FcPatternDestroy(p);
    if (!m)
        return false;
    FcChar8 *file{};
    int index = 0, weight = FC_WEIGHT_REGULAR, lean = FC_SLANT_ROMAN;
    bool ok = FcPatternGetString(m, FC_FILE, 0, &file) == FcResultMatch;
    FcPatternGetInteger(m, FC_INDEX, 0, &index);
    FcPatternGetInteger(m, FC_WEIGHT, 0, &weight);
    FcPatternGetInteger(m, FC_SLANT, 0, &lean);
    ok = ok && !FT_New_Face(lib, reinterpret_cast<const char *>(file), index, &out);
    FcPatternDestroy(m);
    heavy = f.lfWeight >= FW_BOLD && weight < FC_WEIGHT_DEMIBOLD;
    slant = f.lfItalic && lean == FC_SLANT_ROMAN;
    return ok;
}
Face *face(const LOGFONTW &f) {
    if (!lib && FT_Init_FreeType(&lib))
        return nullptr;
    auto name = utf8(f.lfFaceName);
    auto id = name + '|' + std::to_string(f.lfHeight) + '|' + std::to_string(f.lfWeight >= FW_BOLD) +
              std::to_string(!!f.lfItalic) + std::to_string(f.lfQuality == NONANTIALIASED_QUALITY);
    auto &slot = faces[id];
    if (slot)
        return slot->ft ? slot.get() : nullptr;
    slot = std::make_unique<Face>();
    auto &o = *slot;
    for (auto &own : loaded)
        for (auto &family : own.second->families)
            if (!o.ft && family.first == name &&
                !FT_New_Memory_Face(lib, own.second->data.data(), FT_Long(own.second->data.size()), family.second,
                                    &o.ft)) {
                o.heavy = f.lfWeight >= FW_BOLD && !(o.ft->style_flags & FT_STYLE_FLAG_BOLD);
                o.slant = f.lfItalic && !(o.ft->style_flags & FT_STYLE_FLAG_ITALIC);
            }
    if (!o.ft && !openFile(name, f, o.ft, o.heavy, o.slant)) {
        std::fprintf(stderr, "YOURS: no font for \"%s\"\n", name.c_str());
        return nullptr;
    }
    int up, down, em = std::abs(f.lfHeight);
    cell(o.ft, up, down);
    if (f.lfHeight > 0 && up + down > 0) // a positive height is the cell's, a negative one the letters' (em)
        em = int(double(em) * o.ft->units_per_EM / (up + down) + .5);
    if (!em)
        em = 13;
    if (FT_Set_Pixel_Sizes(o.ft, 0, FT_UInt(std::max(1, em)))) {
        FT_Done_Face(o.ft);
        o.ft = nullptr;
        return nullptr;
    }
    o.plain = f.lfQuality == NONANTIALIASED_QUALITY;
    o.ascent = scaled(o.ft, up);
    o.descent = scaled(o.ft, down);
    auto os2 = static_cast<TT_OS2 *>(FT_Get_Sfnt_Table(o.ft, FT_SFNT_OS2));
    o.average = scaled(o.ft, os2 && os2->xAvgCharWidth > 0 ? os2->xAvgCharWidth : o.ft->max_advance_width / 2, false);
    o.widest = scaled(o.ft, o.ft->max_advance_width);
    return &o;
}
const Glyph &glyph(Face &f, wchar_t c) {
    auto found = f.glyphs.find(c);
    if (found != f.glyphs.end())
        return found->second;
    auto &g = f.glyphs[c];
    if (FT_Load_Char(f.ft, FT_ULong(c), f.plain ? FT_LOAD_TARGET_MONO : FT_LOAD_TARGET_LIGHT))
        return g;
    auto s = f.ft->glyph;
    if (f.heavy)
        FT_GlyphSlot_Embolden(s);
    if (f.slant)
        FT_GlyphSlot_Oblique(s);
    g.advance = int((s->advance.x + 32) >> 6);
    if (FT_Render_Glyph(s, f.plain ? FT_RENDER_MODE_MONO : FT_RENDER_MODE_NORMAL))
        return g;
    auto &b = s->bitmap;
    g.w = int(b.width);
    g.h = int(b.rows);
    g.left = s->bitmap_left;
    g.top = s->bitmap_top;
    g.bits.resize(size_t(g.w) * g.h);
    for (int y = 0; y < g.h; ++y)
        for (int x = 0; x < g.w; ++x) {
            auto row = b.buffer + y * b.pitch;
            g.bits[size_t(y) * g.w + x] = f.plain ? (row[x >> 3] >> (7 - (x & 7)) & 1) * 255 : row[x];
        }
    return g;
}
int width(Face &f, const std::wstring &s) {
    int n = 0;
    for (auto c : s)
        n += glyph(f, c).advance;
    return n;
}
} // namespace
bool metrics(const LOGFONTW &f, const std::wstring &s, SIZE *sz, TEXTMETRICW *m) {
    auto o = face(f);
    if (!o)
        return false;
    if (sz)
        *sz = {width(*o, s), o->ascent + o->descent};
    if (m) {
        *m = {};
        m->tmAscent = o->ascent;
        m->tmDescent = o->descent;
        m->tmHeight = o->ascent + o->descent;
        m->tmInternalLeading = m->tmHeight - o->ft->size->metrics.y_ppem;
        m->tmAveCharWidth = o->average;
        m->tmMaxCharWidth = o->widest;
        m->tmWeight = f.lfWeight;
        m->tmItalic = f.lfItalic;
        m->tmUnderlined = f.lfUnderline;
        m->tmStruckOut = f.lfStrikeOut;
        m->tmCharSet = f.lfCharSet;
    }
    return true;
}
void text(const Draw &d, POINT at, const std::wstring &s) {
    auto f = face(d.font);
    if (!f)
        return;
    Rows rows(d);
    int w = width(*f, s), h = f->ascent + f->descent;
    if ((d.align & 6) == TA_CENTER)
        at.x -= w / 2;
    else if (d.align & TA_RIGHT)
        at.x -= w;
    if ((d.align & 24) == TA_BASELINE)
        at.y -= f->ascent;
    else if (d.align & TA_BOTTOM)
        at.y -= h;
    if (d.mode == OPAQUE)
        for (int y = 0; y < h; ++y)
            rows.fill(at.x, at.x + w, at.y + y, pixel(d.bg));
    auto ink = pixel(d.text);
    int x = at.x, base = at.y + f->ascent;
    for (auto c : s) {
        auto &g = glyph(*f, c);
        for (int y = 0; y < g.h; ++y) {
            auto line = g.bits.data() + size_t(y) * g.w;
            int first = x + g.left;
            rows.span(first, first + g.w, base - g.top + y, [&](uint32_t *p, int from, int n) {
                auto a = line + (from - first);
                for (int i = 0; i < n; ++i)
                    if (int k = a[i]) {
                        auto mix = [&](int shift) {
                            int under = p[i] >> shift & 255, over = ink >> shift & 255;
                            return uint32_t(under + ((over - under) * k + (over > under ? 127 : -127)) / 255) << shift;
                        };
                        p[i] = mix(16) | mix(8) | mix(0);
                    }
            });
        }
        x += g.advance;
    }
    int thick = std::max(1, int(f->ft->size->metrics.y_ppem / 14));
    for (int i = 0; i < thick; ++i) {
        if (d.font.lfUnderline)
            rows.fill(at.x, at.x + w, base + 1 + i, ink);
        if (d.font.lfStrikeOut)
            rows.fill(at.x, at.x + w, base - f->ascent / 3 + i, ink);
    }
}
HANDLE font(const void *data, DWORD len, DWORD *count) {
    *count = 0;
    if (!lib && FT_Init_FreeType(&lib))
        return nullptr;
    auto o = std::make_shared<Loaded>();
    auto from = static_cast<const unsigned char *>(data);
    o->data.assign(from, from + len);
    for (FT_Long i = 0, n = 1; i < n; ++i) {
        FT_Face f{};
        if (FT_New_Memory_Face(lib, o->data.data(), FT_Long(len), i, &f))
            break;
        n = f->num_faces;
        if (f->family_name)
            o->families.push_back({f->family_name, int(i)});
        FT_Done_Face(f);
    }
    if (o->families.empty())
        return nullptr;
    static intptr_t next = 0;
    loaded[++next] = o;
    *count = DWORD(o->families.size());
    for (auto &f : faces) // a name asked for before its font came
        if (f.second && f.second->ft)
            FT_Done_Face(f.second->ft);
    faces.clear();
    return HANDLE(next);
}
bool removeFont(HANDLE h) {
    if (!loaded.count(intptr_t(h)))
        return false;
    for (auto &f : faces)
        if (f.second && f.second->ft)
            FT_Done_Face(f.second->ft);
    faces.clear();
    return loaded.erase(intptr_t(h)) != 0;
}
void closeFonts() {
    for (auto &f : faces)
        if (f.second && f.second->ft)
            FT_Done_Face(f.second->ft);
    faces.clear();
    loaded.clear();
    if (lib)
        FT_Done_FreeType(lib);
    lib = nullptr;
}
} // namespace yours::platform
