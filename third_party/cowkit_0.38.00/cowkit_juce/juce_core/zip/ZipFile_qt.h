/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_juce: things JUCE has and Qt does not, written from scratch. Class and function names
 * follow JUCE (Raw Material Software) so that ported code keeps its call sites; no JUCE code is used.
 * This file (_qt) needs Qt's own types (QPainterPath, QWidget): Qt 6 (Gui, Widgets).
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

// JUCE's ZipFile (CowKit 0.29.0: the Builder; 0.30.0: reading, requested by Forrest Cowcat: the Vital
// port's bank exporter writes a .vitalbank, a zip of the chosen presets, wavetables, LFOs and samples, and
// its preset menu's Import Bank unpacks one into the data folder). Qt reads and writes no zip files in its
// public API. Only what Vital uses.
//
// ---- Reading (0.30.0) ----
//   ZipFile zip(stream);                       // any open QIODevice that can seek; read, not owned
//   zip.getNumEntries(); zip.getEntry(i);      // the central directory's entries
//   Result r = zip.uncompressTo(folder);       // every entry written below the folder
//
// As JUCE 6.0.5:
// - The end record is looked for from the end, 22 bytes at a time, in the last MB; its entry count and
//   the central directory's offset are read (an offset 4 bytes too far, as some zips have, is taken back).
//   No end record: no entries. Each entry: its name (UTF-8, read as JUCE's String::fromUTF8), compressed
//   or not (any method but 0 is read as deflate), sizes, local header offset, external attributes (a link
//   when the top 4 bits are 0xA) and time (the zip's DOS time in local time; JUCE's Time, normalised as
//   mktime does).
// - An entry's data starts after its local header (its own name and extra lengths); a missing local
//   header gives no data. A link entry's target is read as JUCE reads text from a stream: no more than the
//   stated size, when one is stated, of deflated data. Stored data is copied; deflated data is inflated
//   (raw deflate, written here from RFC 1951 with zlib's rules for what it refuses -- JUCE uses zlib
//   1.2.3). Otherwise the sizes in the directory bound what is read, not what is written: inflating a
//   file goes to the stream's end. Corrupt deflate data: JUCE's stream gives nothing more from the read in
//   which zlib finds the fault, and JUCE reads it in blocks of 32 KB (or of the entry's stated size, at
//   least 32 bytes, when that is smaller), so the file written is what was inflated before the fault, cut
//   to a whole number of those blocks -- done the same here. Truncated data gives what could be inflated.
// - uncompressTo: each entry in order, stopping at the first failure. An empty name is skipped; on
//   Linux / macOS '\' in a name becomes '/'. The file is the folder's getChildFile (name); a name ending
//   in a separator is a folder, made. A file there is deleted first (or the entry skipped when not
//   overwriting); the parent folders are made; a link entry becomes a symbolic link to the path it holds
//   (createSymbolicLink: not over a file that is not a link), any other a new file (Linux / macOS 0644
//   before the umask) with the data. Then the file's creation (Windows only), modification and access
//   times are set to the entry's (Linux / macOS through the link to its target, as utime does).
// - The messages are JUCE's: "Failed to write to target file: <path>", "Failed to create target folder:
//   <path>", "Failed to create symbolic link: <target>", a folder's own failure from createDirectory.
// - **One difference, a security fix**: JUCE 6.0.5 writes an entry wherever its name points --
//   "../../x" or "/etc/x" land outside the folder (CVE-2021-23520, "Zip Slip"). JUCE 6.1.6 added two
//   checks, done here too: an entry whose file is not inside the folder fails with "Entry <name> is
//   outside the target directory"; one whose parent folders go through a symbolic link below the folder
//   fails with "Parent directory leads through symlink for target file: <path>".
//
// ---- Writing (0.29.0) ----
//   ZipFile::Builder builder;
//   builder.addFile(file, compression_level, stored_path_name);   // the stored name "" -> the file's name
//   builder.writeToStream(target, &progress);                     // any open QIODevice; progress may be null
//
// As JUCE 6.0.5 writes it, byte for byte:
// - Each entry: a local header (signature 0x04034b50; version needed 10; flags 0x0800, the name in UTF-8;
//   method 8 when the level is above 0, else 0; the time and date; the CRC-32; the sizes; the name's
//   UTF-8 length; no extra field), the name, the data. Then the central directory (signature 0x02014b50;
//   version made by 0x0014, 0x0314 for a link; the same fields; no comment; external attributes 0, or
//   0xA1ED0000 for a link; the local header's offset from where writing began) and the end record (the
//   number of entries twice, the directory's size and offset). Little-endian.
// - The data: a level above 0 is raw deflate at that level (above 9 zlib's default, 6, as JUCE's
//   GZIPCompressorOutputStream); 0 or below is stored. The
//   deflating is zlib's (Qt's qCompress, its zlib wrapping taken off), JUCE's GZIPCompressorOutputStream
//   with windowBitsRaw.
// - The time and date are the file's last modification time in local time, packed as JUCE packs them:
//   seconds + minutes << 5 + hours << 11 (JUCE does not halve the seconds, as the zip format has it -- so
//   seconds above 31 run into the minutes; kept, so the bytes are JUCE's) and day + month << 5 +
//   (year - 1980) << 9, each cut to 16 bits.
// - A file that is a symbolic link (one that exists: its target is there) is stored as the link's own
//   target path (QFileInfo::readSymLink, the separators made '/'), not compressed; JUCE's sizes and
//   CRC-32 count the path's characters, not its UTF-8 bytes, which is the same for an ASCII path -- kept.
// - The whole entry is made in memory before it is written, as JUCE's MemoryOutputStream; a file that
//   cannot be opened stops the writing (false), with what was written before it left in the target.
//   Writes to the target are not checked (JUCE does not check them).

#include <cowkit_juce/juce_core/misc/Result_qt.h>

#include <QByteArray>
#include <QDateTime>
#include <QFileInfo>
#include <QString>
#include <QtGlobal>

#include <cstdint>
#include <memory>
#include <vector>

QT_FORWARD_DECLARE_CLASS(QIODevice)

namespace cowkit::juce {
  class ZipFile {
    public:
      // ZipFile (InputStream&): the stream is read now (the directory) and when entries are unpacked
      explicit ZipFile(QIODevice& stream);
      ~ZipFile();

      struct ZipEntry {
        QString filename;
        qint64 uncompressedSize = 0;
        QDateTime fileTime;
        bool isSymbolicLink = false;
        quint32 externalFileAttributes = 0;
      };

      int getNumEntries() const noexcept;
      const ZipEntry* getEntry(int index) const noexcept;
      Result uncompressTo(const QFileInfo& target_directory, bool should_overwrite_files = true);
      Result uncompressEntry(int index, const QFileInfo& target_directory, bool should_overwrite_files = true);

      ZipFile(const ZipFile&) = delete;
      ZipFile& operator=(const ZipFile&) = delete;

      class Builder {
        public:
          Builder();
          ~Builder();

          void addFile(const QFileInfo& file_to_add, int compression_level,
                       const QString& stored_path_name = QString());
          bool writeToStream(QIODevice& target, double* progress) const;

          Builder(const Builder&) = delete;
          Builder& operator=(const Builder&) = delete;

        private:
          struct Item;
          std::vector<std::unique_ptr<Item>> items_;
      };

      // zlib's CRC-32 (the zip format's): crc32 (crc, data, size)
      static quint32 crc32(quint32 crc, const char* data, qint64 size);

      // Raw deflate inflated (0.30.0), as zlib inflates it: everything up to the end of the last block,
      // the end of the data, or the first fault. Gives the bytes; finished is true at the last block's
      // end, error true at a fault (then the bytes are those before it).
      static QByteArray inflateRaw(const QByteArray& data, bool* finished, bool* error);

      // (0.36.5, for finding out what goes wrong on Windows: inflateRaw's fixed codes as it makes them --
      // whether making them held, the longest code, how many codes of each length 1..15, the first symbol of
      // each length, and what the fixed literal / length code reads from seven 0 bits (the end, 256). JUCE has
      // nothing of this.)
      static QByteArray describeFixedCodes();

      // (0.36.6, for the same: inflateRaw itself, writing what it does step by step into trace -- each block's
      // header bits and type, each symbol decoded (the first 24) and how each block ended. inflateRaw is this with
      // no trace; the same code runs either way. JUCE has nothing of this.)
      static QByteArray inflateRawTraced(const QByteArray& data, bool* finished, bool* error, QByteArray* trace);

    private:
      struct ZipEntryHolder;
      QByteArray readEntryData(const ZipEntryHolder& holder, bool as_text);

      QIODevice* input_stream_;
      std::vector<std::unique_ptr<ZipEntryHolder>> entries_;
  };
}
