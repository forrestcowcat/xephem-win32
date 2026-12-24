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

#include "ZipFile_qt.h"

#include <cowkit_juce/juce_core/files/FileFunctions_qt.h>
#include <cowkit_juce/juce_core/text/StringFunctions_qt.h>

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QIODevice>

#include <algorithm>
#include <array>
#include <cstring>
#include <ctime>
#include <limits>

#if defined(_WIN32)
  // (0.32.1: windows.h's min / max macros break std::min / std::max and numeric_limits<>::max; MSVC found it,
  // Vital 1.0.6.63 on Windows)
  #ifndef NOMINMAX
    #define NOMINMAX
  #endif
  #include <windows.h>
#else
  #include <fcntl.h>
  #include <sys/stat.h>
  #include <unistd.h>
  #include <utime.h>
#endif

namespace cowkit::juce {
  namespace {
    std::array<quint32, 256> makeCrcTable() {
      std::array<quint32, 256> table {};
      for (quint32 n = 0; n < 256; ++n) {
        quint32 c = n;
        for (int k = 0; k < 8; ++k)
          c = (c & 1) ? 0xedb88320u ^ (c >> 1) : c >> 1;
        table[n] = c;
      }
      return table;
    }

    void writeShort(QByteArray& out, int value) {
      quint16 v = static_cast<quint16>(value);
      out.append(static_cast<char>(v & 0xff));
      out.append(static_cast<char>(v >> 8));
    }

    void writeInt(QByteArray& out, quint32 value) {
      for (int i = 0; i < 4; ++i)
        out.append(static_cast<char>((value >> (8 * i)) & 0xff));
    }

    // GZIPCompressorOutputStream (level, windowBitsRaw): zlib's raw deflate. qCompress gives zlib's own
    // stream after a 4-byte length: its 2-byte header and 4-byte Adler-32 are taken off. (qCompress gives
    // only the length for no data; zlib's raw deflate of nothing at any level is the empty last block.)
    QByteArray rawDeflate(const QByteArray& data, int level) {
      if (data.isEmpty())
        return QByteArray("\x03\x00", 2);
      // (JUCE's GZIPCompressorHelper: a level above 9 is zlib's default, -1, which is 6)
      QByteArray zlib_data = qCompress(data, level > 9 ? -1 : level);
      return zlib_data.mid(4 + 2, zlib_data.size() - 4 - 2 - 4);
    }

    // JUCE's String::length: the number of characters (code points)
    qint64 characterCount(const QString& text) {
      return static_cast<qint64>(text.toStdU32String().size());
    }

    // File::getFileName: the last part of the full path
    QString fileName(const QFileInfo& file) {
      QString path = QDir::fromNativeSeparators(file.absoluteFilePath());
      return path.mid(path.lastIndexOf('/') + 1);
    }
  }

  quint32 ZipFile::crc32(quint32 crc, const char* data, qint64 size) {
    static const std::array<quint32, 256> kTable = makeCrcTable();
    crc = crc ^ 0xffffffffu;
    for (qint64 i = 0; i < size; ++i)
      crc = kTable[(crc ^ static_cast<quint8>(data[i])) & 0xff] ^ (crc >> 8);
    return crc ^ 0xffffffffu;
  }

  struct ZipFile::Builder::Item {
    Item(const QFileInfo& f, int compression, const QString& stored_path, const QDateTime& time) :
        file(f), stored_pathname(stored_path), file_time(time), compression_level(compression) {
      // (File::exists follows a link; isSymbolicLink: the path itself is one)
      symbolic_link = QFileInfo::exists(file.absoluteFilePath()) && QFileInfo(file.absoluteFilePath()).isSymbolicLink();
    }

    bool writeData(QIODevice& target, qint64 overall_start_position) {
      QByteArray compressed_data;

      if (symbolic_link) {
        QString relative_path = QFileInfo(file.absoluteFilePath()).readSymLink();
        relative_path.replace(QDir::separator(), QChar('/'));
        QByteArray utf8 = relative_path.toUtf8();

        uncompressed_size = characterCount(relative_path);
        checksum = ZipFile::crc32(0, utf8.constData(), std::min<qint64>(uncompressed_size, utf8.size()));
        compressed_data = utf8;
      }
      else {
        QByteArray source;
        if (!readSource(source))
          return false;
        if (compression_level > 0)
          compressed_data = rawDeflate(source, compression_level);
        else
          compressed_data = source;
      }

      compressed_size = compressed_data.size();
      header_start = target.pos() - overall_start_position;

      QByteArray header;
      writeInt(header, 0x04034b50u);
      writeFlagsAndSizes(header);
      header.append(stored_pathname.toUtf8());
      target.write(header);
      target.write(compressed_data);
      return true;
    }

    bool writeDirectoryEntry(QIODevice& target) {
      QByteArray entry;
      writeInt(entry, 0x02014b50u);
      writeShort(entry, symbolic_link ? 0x0314 : 0x0014);
      writeFlagsAndSizes(entry);
      writeShort(entry, 0);   // comment length
      writeShort(entry, 0);   // start disk number
      writeShort(entry, 0);   // internal attributes
      writeInt(entry, symbolic_link ? 0xA1ED0000u : 0u);   // external attributes
      writeInt(entry, static_cast<quint32>(header_start));
      entry.append(stored_pathname.toUtf8());
      target.write(entry);
      return true;
    }

    // (File::createInputStream, read to its end; the CRC-32 and size of what was read)
    bool readSource(QByteArray& source) {
      QFile input(file.absoluteFilePath());
      if (!input.open(QIODevice::ReadOnly))
        return false;
      source = input.readAll();
      checksum = ZipFile::crc32(0, source.constData(), source.size());
      uncompressed_size = source.size();
      return true;
    }

    void writeFlagsAndSizes(QByteArray& out) const {
      writeShort(out, 10);   // version needed
      writeShort(out, 1 << 11);   // the name in UTF-8
      writeShort(out, (!symbolic_link && compression_level > 0) ? 8 : 0);
      // (JUCE's Time in local time; month 1-12, as getMonth () + 1)
      QDateTime local = file_time.toLocalTime();
      QTime t = local.time();
      QDate d = local.date();
      writeShort(out, t.second() + (t.minute() << 5) + (t.hour() << 11));
      writeShort(out, d.day() + (d.month() << 5) + ((d.year() - 1980) << 9));
      writeInt(out, checksum);
      writeInt(out, static_cast<quint32>(compressed_size));
      writeInt(out, static_cast<quint32>(uncompressed_size));
      writeShort(out, static_cast<int>(stored_pathname.toUtf8().size()));
      writeShort(out, 0);   // extra field length
    }

    QFileInfo file;
    QString stored_pathname;
    QDateTime file_time;
    qint64 compressed_size = 0, uncompressed_size = 0, header_start = 0;
    int compression_level = 0;
    quint32 checksum = 0;
    bool symbolic_link = false;
  };

  ZipFile::Builder::Builder() = default;
  ZipFile::Builder::~Builder() = default;

  void ZipFile::Builder::addFile(const QFileInfo& file_to_add, int compression_level, const QString& stored_path_name) {
    // (File::getLastModificationTime: the file's own, a link followed)
    QDateTime time = QFileInfo(file_to_add.absoluteFilePath()).lastModified();
    items_.push_back(std::make_unique<Item>(file_to_add, compression_level,
                                            stored_path_name.isEmpty() ? fileName(file_to_add) : stored_path_name,
                                            time));
  }

  bool ZipFile::Builder::writeToStream(QIODevice& target, double* progress) const {
    qint64 file_start = target.pos();
    int num_items = static_cast<int>(items_.size());

    for (int i = 0; i < num_items; ++i) {
      if (progress != nullptr)
        *progress = (i + 0.5) / num_items;

      if (!items_[static_cast<size_t>(i)]->writeData(target, file_start))
        return false;
    }

    qint64 directory_start = target.pos();

    for (const auto& item : items_) {
      if (!item->writeDirectoryEntry(target))
        return false;
    }

    qint64 directory_end = target.pos();

    QByteArray end;
    writeInt(end, 0x06054b50u);
    writeShort(end, 0);
    writeShort(end, 0);
    writeShort(end, num_items);
    writeShort(end, num_items);
    writeInt(end, static_cast<quint32>(directory_end - directory_start));
    writeInt(end, static_cast<quint32>(directory_start - file_start));
    writeShort(end, 0);
    target.write(end);

    if (progress != nullptr)
      *progress = 1.0;

    return true;
  }
  // ---- reading (0.30.0) ----

  namespace {
    // RFC 1951, with zlib's rules for what it refuses (zlib 1.2.3's inftrees.c / inflate.c, the one JUCE
    // 6.0.5 builds): a code-length code must be complete; a literal / length or distance code may be
    // incomplete only when its longest code is 1 bit; a code with no lengths at all reads 1 bit and is then
    // a fault (the code-length code's: length 0, as zlib's table gives).
    class BitReader {
      public:
        BitReader(const QByteArray& data) : data_(reinterpret_cast<const quint8*>(data.constData())),
                                            size_(data.size()) { }

        // false at the end of the data
        bool bits(int count, quint32& value) {
          while (bit_count_ < count) {
            if (position_ >= size_)
              return false;
            bit_buffer_ |= static_cast<quint64>(data_[position_++]) << bit_count_;
            bit_count_ += 8;
          }
          value = static_cast<quint32>(bit_buffer_ & ((1ull << count) - 1));
          bit_buffer_ >>= count;
          bit_count_ -= count;
          return true;
        }

        // a peek of one bit (for decoding), then drop
        bool bit(quint32& value) { return bits(1, value); }

        void toByteBoundary() {
          int drop = bit_count_ % 8;
          bit_buffer_ >>= drop;
          bit_count_ -= drop;
        }

        // whole bytes, after toByteBoundary (bits still held first)
        bool byte(quint8& value) {
          quint32 v = 0;
          if (!bits(8, v))
            return false;
          value = static_cast<quint8>(v);
          return true;
        }

        qint64 bytesLeft() const { return size_ - position_ + bit_count_ / 8; }

      private:
        const quint8* data_;
        qint64 size_;
        qint64 position_ = 0;
        quint64 bit_buffer_ = 0;
        int bit_count_ = 0;
    };

    enum class CodeType { kCodes, kLengths, kDistances };

    struct Huffman {
      std::array<int, 16> count {};
      std::vector<int> symbol;
      int max_length = 0;
      bool code_lengths = false;   // (zlib's table for an empty code-length code gives length 0)
    };

    // false: zlib's "over-subscribed" or "incomplete" set
    bool build(Huffman& h, const quint8* lengths, int n, CodeType type) {
      h.count.fill(0);
      h.symbol.assign(static_cast<size_t>(n), 0);
      h.max_length = 0;
      h.code_lengths = type == CodeType::kCodes;
      for (int i = 0; i < n; ++i)
        h.count[lengths[i]]++;
      for (int len = 15; len >= 1; --len) {
        if (h.count[len]) {
          h.max_length = len;
          break;
        }
      }
      if (h.max_length == 0)
        return true;   // (no symbols: decoding reports the fault)

      int left = 1;
      for (int len = 1; len <= 15; ++len) {
        left <<= 1;
        left -= h.count[len];
        if (left < 0)
          return false;
      }
      if (left > 0 && (type == CodeType::kCodes || h.max_length != 1))
        return false;

      std::array<int, 16> offsets {};
      for (int len = 1; len < 15; ++len)
        offsets[len + 1] = offsets[len] + h.count[len];
      for (int i = 0; i < n; ++i) {
        if (lengths[i])
          h.symbol[static_cast<size_t>(offsets[lengths[i]]++)] = i;
      }
      return true;
    }

    enum class Decoded { kSymbol, kEnd, kInvalid };

    // a symbol of a canonical code, bit by bit: the end of the data (kEnd), a code no symbol has, found
    // after the longest code's bits (kInvalid, as zlib's table marks it), or the symbol
    Decoded decode(BitReader& in, const Huffman& h, int& symbol) {
      if (h.max_length == 0) {
        quint32 b = 0;
        if (!in.bit(b))
          return Decoded::kEnd;
        if (h.code_lengths) {
          symbol = 0;
          return Decoded::kSymbol;
        }
        return Decoded::kInvalid;
      }
      int code = 0, first = 0, index = 0;
      for (int len = 1; len <= h.max_length; ++len) {
        quint32 b = 0;
        if (!in.bit(b))
          return Decoded::kEnd;
        code |= static_cast<int>(b);
        int count = h.count[len];
        if (code - count < first) {
          symbol = h.symbol[static_cast<size_t>(index + (code - first))];
          return Decoded::kSymbol;
        }
        index += count;
        first += count;
        first <<= 1;
        code <<= 1;
      }
      return Decoded::kInvalid;
    }

    const int kLengthBase[] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31,
                                35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
    const int kLengthExtra[] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2,
                                 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
    const int kDistanceBase[] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193,
                                  257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145,
                                  8193, 12289, 16385, 24577 };
    const int kDistanceExtra[] = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6,
                                   7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };
    const int kCodeLengthOrder[] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };

    enum class Ended { kFinished, kEndOfData, kFault };

    // a block's symbols until its end; literal / length symbols 286, 287 and distance symbols 30, 31
    // (only in the fixed code) are faults
    Ended codes(BitReader& in, QByteArray& out, const Huffman& lengths, const Huffman& distances, bool& block_end,
                QByteArray* trace) {
      block_end = false;
      int traced = 0;
      while (true) {
        int symbol = 0;
        Decoded d = decode(in, lengths, symbol);
        if (trace && traced < 24) {
          ++traced;
          *trace += " [" + QByteArray(d == Decoded::kSymbol ? "s" : (d == Decoded::kEnd ? "end-of-data" : "invalid")) +
                    (d == Decoded::kSymbol ? QByteArray::number(symbol) : QByteArray()) + "]";
        }
        if (d == Decoded::kEnd)
          return Ended::kEndOfData;
        if (d == Decoded::kInvalid || symbol > 285)
          return Ended::kFault;
        if (symbol < 256) {
          out.append(static_cast<char>(symbol));
          continue;
        }
        if (symbol == 256) {
          block_end = true;
          return Ended::kFinished;
        }
        symbol -= 257;
        quint32 extra = 0;
        if (!in.bits(kLengthExtra[symbol], extra))
          return Ended::kEndOfData;
        int length = kLengthBase[symbol] + static_cast<int>(extra);

        int distance_symbol = 0;
        d = decode(in, distances, distance_symbol);
        if (d == Decoded::kEnd)
          return Ended::kEndOfData;
        if (d == Decoded::kInvalid || distance_symbol > 29)
          return Ended::kFault;
        if (!in.bits(kDistanceExtra[distance_symbol], extra))
          return Ended::kEndOfData;
        int distance = kDistanceBase[distance_symbol] + static_cast<int>(extra);
        if (distance > out.size())
          return Ended::kFault;   // ("invalid distance too far back")

        qsizetype from = out.size() - distance;
        for (int i = 0; i < length; ++i)
          out.append(out[from + i]);
      }
    }

    // a stored block (type 0): to the byte boundary, the length and its complement, the bytes
    Ended storedBlock(BitReader& in, QByteArray& out, QByteArray* trace) {
      if (trace)
        *trace += " stored;";
      in.toByteBoundary();
      quint8 b[4];
      bool got = true;
      for (quint8& v : b)
        got = got && in.byte(v);
      if (!got)
        return Ended::kEndOfData;
      quint32 length = b[0] | (b[1] << 8);
      quint32 complement = b[2] | (b[3] << 8);
      if (length != (~complement & 0xffff))
        return Ended::kFault;   // ("invalid stored block lengths")
      quint32 copied = 0;
      quint8 v = 0;
      while (copied < length && in.byte(v)) {
        out.append(static_cast<char>(v));
        ++copied;
      }
      if (copied < length)
        return Ended::kEndOfData;
      return Ended::kFinished;
    }

    // a block with dynamic codes (type 2): the code-length code, the two codes' lengths, the symbols
    Ended dynamicBlock(BitReader& in, QByteArray& out, bool& block_end, QByteArray* trace) {
      if (trace)
        *trace += " dynamic;";
      quint32 v = 0;
      if (!in.bits(5, v))
        return Ended::kEndOfData;
      int num_lengths = static_cast<int>(v) + 257;
      if (!in.bits(5, v))
        return Ended::kEndOfData;
      int num_distances = static_cast<int>(v) + 1;
      if (!in.bits(4, v))
        return Ended::kEndOfData;
      int num_code_lengths = static_cast<int>(v) + 4;
      if (num_lengths > 286 || num_distances > 30)
        return Ended::kFault;   // ("too many length or distance symbols")

      quint8 code_lengths[19] = {};
      bool got = true;
      for (int i = 0; i < num_code_lengths && got; ++i) {
        got = in.bits(3, v);
        code_lengths[kCodeLengthOrder[i]] = static_cast<quint8>(v);
      }
      if (!got)
        return Ended::kEndOfData;
      Huffman code_length_code;
      if (!build(code_length_code, code_lengths, 19, CodeType::kCodes))
        return Ended::kFault;   // ("invalid code lengths set")

      std::vector<quint8> lengths(static_cast<size_t>(num_lengths + num_distances), 0);
      int have = 0;
      while (have < num_lengths + num_distances) {
        int symbol = 0;
        Decoded d = decode(in, code_length_code, symbol);
        if (d == Decoded::kEnd)
          return Ended::kEndOfData;
        if (symbol < 16) {
          lengths[static_cast<size_t>(have++)] = static_cast<quint8>(symbol);
          continue;
        }
        int repeat_length = 0, copy = 0;
        if (symbol == 16) {
          if (!in.bits(2, v))
            return Ended::kEndOfData;
          if (have == 0)
            return Ended::kFault;   // ("invalid bit length repeat")
          repeat_length = lengths[static_cast<size_t>(have - 1)];
          copy = 3 + static_cast<int>(v);
        }
        else if (symbol == 17) {
          if (!in.bits(3, v))
            return Ended::kEndOfData;
          copy = 3 + static_cast<int>(v);
        }
        else {
          if (!in.bits(7, v))
            return Ended::kEndOfData;
          copy = 11 + static_cast<int>(v);
        }
        if (have + copy > num_lengths + num_distances)
          return Ended::kFault;   // (the same)
        while (copy--)
          lengths[static_cast<size_t>(have++)] = static_cast<quint8>(repeat_length);
      }

      Huffman length_code, distance_code;
      if (!build(length_code, lengths.data(), num_lengths, CodeType::kLengths) ||
          !build(distance_code, lengths.data() + num_lengths, num_distances, CodeType::kDistances))
        return Ended::kFault;   // ("invalid literal/lengths set", "invalid distances set")
      return codes(in, out, length_code, distance_code, block_end, trace);
    }
  }

  QByteArray ZipFile::describeFixedCodes() {
    quint8 lengths[288];
    std::fill(lengths, lengths + 144, static_cast<quint8>(8));
    std::fill(lengths + 144, lengths + 256, static_cast<quint8>(9));
    std::fill(lengths + 256, lengths + 280, static_cast<quint8>(7));
    std::fill(lengths + 280, lengths + 288, static_cast<quint8>(8));
    Huffman h;
    bool built = build(h, lengths, 288, CodeType::kLengths);
    QByteArray text = "built " + QByteArray::number(built ? 1 : 0) + ", longest " + QByteArray::number(h.max_length) +
                      ", lengths 256..279 " + QByteArray::number(lengths[256]) + "/" + QByteArray::number(lengths[279]) +
                      ", counts";
    for (int len = 1; len <= 15; ++len)
      text += " " + QByteArray::number(h.count[static_cast<size_t>(len)]);
    text += ", symbols";
    for (int i = 0; i < 4 && i < static_cast<int>(h.symbol.size()); ++i)
      text += " " + QByteArray::number(h.symbol[static_cast<size_t>(i)]);
    QByteArray zeros(1, '\0');
    BitReader in(zeros);
    int symbol = -1;
    Decoded d = decode(in, h, symbol);
    text += ", seven 0 bits: " + QByteArray(d == Decoded::kSymbol ? "symbol " : (d == Decoded::kEnd ? "end of data " : "invalid ")) +
            QByteArray::number(symbol);
    return text;
  }

  QByteArray ZipFile::inflateRaw(const QByteArray& data, bool* finished, bool* error) {
    return inflateRawTraced(data, finished, error, nullptr);
  }

  QByteArray ZipFile::inflateRawTraced(const QByteArray& data, bool* finished, bool* error, QByteArray* trace) {
    if (trace)
      *trace += QByteArray::number(data.size()) + " bytes;";
    BitReader in(data);
    QByteArray out;
    Ended ended = Ended::kEndOfData;
    bool last = false;

    // (0.36.3: the fixed codes are made for each call -- 288 + 32 lengths, little work. 0.30.0 made them once
    // into function statics. On Windows (MSVC 19.52, /O2) every fixed block came out empty -- even "0300", a
    // fixed block with only its end -- while stored blocks and dynamic codes read right: the fixed lengths
    // looked wrong there. 0.36.4: the lengths set range by range with std::fill, not by one loop of nested
    // conditions -- the one step only the fixed codes have; not proven to be the cause until Windows says so.)
    Huffman fixed_lengths, fixed_distances;
    {
      quint8 lengths[288];
      std::fill(lengths, lengths + 144, static_cast<quint8>(8));
      std::fill(lengths + 144, lengths + 256, static_cast<quint8>(9));
      std::fill(lengths + 256, lengths + 280, static_cast<quint8>(7));
      std::fill(lengths + 280, lengths + 288, static_cast<quint8>(8));
      bool built_lengths = build(fixed_lengths, lengths, 288, CodeType::kLengths);
      quint8 distances[32];
      std::fill(std::begin(distances), std::end(distances), static_cast<quint8>(5));
      bool built_distances = build(fixed_distances, distances, 32, CodeType::kDistances);
      if (trace)
        *trace += " fixed codes built " + QByteArray::number(built_lengths ? 1 : 0) + "/" +
                  QByteArray::number(built_distances ? 1 : 0) + ", longest " +
                  QByteArray::number(fixed_lengths.max_length) + "/" + QByteArray::number(fixed_distances.max_length) + ";";
    }

    // (0.36.7, requested by Forrest Cowcat: each block type is read by its own function, chosen by a switch.
    // 0.36.6 on Windows (MSVC 19.52, /O2, Release only): a fixed block ("4b0200", "b") was read as if it were
    // a dynamic one -- the trace said "type 1", but no symbol was decoded and it ended at the end of the data
    // just where the dynamic block's 5 + 5 + 4 header bits run out; Debug and Linux (GCC -O0 / -O2) read it
    // right. Whether the switch is what puts it right, Windows says; the trace now names the branch taken.)
    while (!last) {
      quint32 header = 0;
      if (!in.bits(3, header)) {
        ended = Ended::kEndOfData;
        break;
      }
      last = (header & 1) != 0;
      quint32 type = header >> 1;
      bool block_end = false;
      if (trace)
        *trace += " block: header " + QByteArray::number(header) + ", last " + QByteArray::number(last ? 1 : 0) +
                  ", type " + QByteArray::number(type) + ";";

      switch (type) {
        case 0:
          ended = storedBlock(in, out, trace);
          break;
        case 1:
          if (trace)
            *trace += " fixed;";
          ended = codes(in, out, fixed_lengths, fixed_distances, block_end, trace);
          break;
        case 2:
          ended = dynamicBlock(in, out, block_end, trace);
          break;
        default:
          ended = Ended::kFault;   // ("invalid block type")
          break;
      }
      if (ended != Ended::kFinished)
        break;
    }

    if (finished != nullptr)
      *finished = ended == Ended::kFinished && last;
    if (error != nullptr)
      *error = ended == Ended::kFault;
    if (trace)
      *trace += " ended " + QByteArray(ended == Ended::kFinished ? "finished" : (ended == Ended::kFault ? "fault" : "end of data")) +
                ", last " + QByteArray::number(last ? 1 : 0) + ", " + QByteArray::number(out.size()) + " bytes out";
    return out;
  }

  namespace {
    quint16 littleEndianShort(const char* p) {
      return static_cast<quint16>(static_cast<quint8>(p[0]) | (static_cast<quint8>(p[1]) << 8));
    }

    quint32 littleEndianInt(const char* p) {
      auto byte = [p](int i) { return static_cast<quint32>(static_cast<quint8>(p[i])); };
      return byte(0) | (byte(1) << 8) | (byte(2) << 16) | (byte(3) << 24);
    }

    // JUCE's InputStream positions on a QIODevice: a position below 0 is 0; a read past the end gives
    // what is there
    qint64 readAt(QIODevice& in, qint64 position, char* buffer, qint64 count) {
      position = std::max<qint64>(0, position);
      if (position >= in.size() || !in.seek(position))
        return 0;
      qint64 got = in.read(buffer, count);
      return std::max<qint64>(0, got);
    }

    // JUCE's findCentralDirectoryFileHeader: the end record's signature looked for 22 bytes at a time from
    // the end (each window keeps the first 4 bytes of the one after it), in the last MB
    qint64 findCentralDirectoryFileHeader(QIODevice& in, int& num_entries) {
      qint64 total = in.size();
      qint64 position = total;
      qint64 lowest_position = std::max<qint64>(0, position - 1048576);
      char buffer[32] = {};

      while (position > lowest_position) {
        position = std::max<qint64>(0, position - 22);
        std::memcpy(buffer + 22, buffer, 4);

        if (readAt(in, position, buffer, 22) != 22)
          return 0;

        for (int i = 0; i < 22; ++i) {
          if (littleEndianInt(buffer + i) == 0x06054b50u) {
            readAt(in, position + i, buffer, 22);
            num_entries = littleEndianShort(buffer + 10);
            qint64 offset = static_cast<qint64>(littleEndianInt(buffer + 16));

            if (offset >= 4) {
              // (some zips give the offset just after the directory's first signature)
              char signature[4];
              if (readAt(in, offset, signature, 4) != 4 || littleEndianInt(signature) != 0x02014b50u) {
                if (readAt(in, offset - 4, signature, 4) == 4 && littleEndianInt(signature) == 0x02014b50u)
                  offset -= 4;
              }
            }
            return offset;
          }
        }
      }
      return 0;
    }

    // JUCE's Time (year, month, day, hours, minutes, seconds) in local time: mktime, which normalises
    qint64 localTimeMilliseconds(int year, int month, int day, int hours, int minutes, int seconds) {
      std::tm t {};
      t.tm_year = year - 1900;
      t.tm_mon = month;
      t.tm_mday = day;
      t.tm_hour = hours;
      t.tm_min = minutes;
      t.tm_sec = seconds;
      t.tm_isdst = -1;
      return 1000 * static_cast<qint64>(std::mktime(&t));
    }

    // what JUCE's BufferedInputStream (blocks of buffer_size, 128 kept at the end) gives through
    // OutputStream::writeFromInputStream (8192 at a time) from a GZIPDecompressorInputStream that inflates
    // fault_at bytes and then meets a fault: a read of the decompressor gives all it was asked for, or
    // nothing when the fault comes in it -- also when the read ends just at the fault, because zlib goes
    // on to decode the next symbol after it has filled the read. limit: at most that many asked for in all (MemoryOutputStream's
    // writeFromInputStream, for a link entry), or -1
    qint64 bytesBeforeFault(qint64 fault_at, qint64 buffer_size, qint64 limit) {
      const qint64 overlap = 128;
      qint64 position = 0, buffer_start = 0, last_read_position = 0;
      auto sourceRead = [fault_at](qint64 at, qint64 count) { return at + count < fault_at ? count : 0; };
      auto ensureBuffered = [&]() {
        qint64 buffer_end_overlap = last_read_position - overlap;
        if (position < buffer_start || position >= buffer_end_overlap) {
          if (position < last_read_position && position >= buffer_end_overlap && position >= buffer_start) {
            qint64 keep = last_read_position - position;
            buffer_start = position;
            last_read_position += sourceRead(last_read_position, buffer_size - keep);
          }
          else {
            buffer_start = position;
            last_read_position = buffer_start + sourceRead(buffer_start, buffer_size);
          }
        }
      };
      auto read = [&](qint64 max_bytes) {
        if (position >= buffer_start && position + max_bytes <= last_read_position) {
          position += max_bytes;
          return max_bytes;
        }
        if (position < buffer_start || position >= last_read_position)
          ensureBuffered();
        qint64 bytes_read = 0;
        while (max_bytes > 0) {
          qint64 num_to_read = std::min(max_bytes, last_read_position - position);
          if (num_to_read > 0) {
            max_bytes -= num_to_read;
            bytes_read += num_to_read;
            position += num_to_read;
          }
          qint64 old_last_read_position = last_read_position;
          ensureBuffered();
          // (isExhausted: the read position at the end and the decompressor stopped -- it has, when a
          // block gave nothing)
          if (old_last_read_position == last_read_position)
            break;
        }
        return bytes_read;
      };

      qint64 written = 0;
      qint64 left = limit < 0 ? std::numeric_limits<qint64>::max() : limit;
      while (left > 0) {
        qint64 got = read(std::min<qint64>(left, 8192));
        if (got <= 0)
          break;
        written += got;
        left -= got;
      }
      return written;
    }

#if !defined(_WIN32)
    // JUCE's setFileTimesInternal on Linux: utime, the time not given kept from stat (through a link)
    void setFileTimes(const QString& path, qint64 modification, qint64 access) {
      QByteArray native = QFile::encodeName(path);
      struct stat info;
      if ((modification != 0 || access != 0) && stat(native.constData(), &info) == 0) {
        struct utimbuf times;
        times.actime = access != 0 ? static_cast<time_t>(access / 1000) : info.st_atime;
        times.modtime = modification != 0 ? static_cast<time_t>(modification / 1000) : info.st_mtime;
        utime(native.constData(), &times);
      }
    }
#else
    // JUCE's setFileTimesInternal on Windows: SetFileTime with the times given
    void setFileTimes(const QString& path, qint64 modification, qint64 access, qint64 creation) {
      std::wstring native = QDir::toNativeSeparators(path).toStdWString();
      HANDLE handle = CreateFileW(native.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, OPEN_ALWAYS,
                                  FILE_ATTRIBUTE_NORMAL, nullptr);
      if (handle == INVALID_HANDLE_VALUE)
        return;
      auto fileTime = [](qint64 milliseconds) {
        quint64 ticks = static_cast<quint64>((milliseconds + 11644473600000LL) * 10000);
        FILETIME t;
        t.dwLowDateTime = static_cast<DWORD>(ticks);
        t.dwHighDateTime = static_cast<DWORD>(ticks >> 32);
        return t;
      };
      FILETIME m = fileTime(modification), a = fileTime(access), c = fileTime(creation);
      SetFileTime(handle, creation > 0 ? &c : nullptr, access > 0 ? &a : nullptr, modification > 0 ? &m : nullptr);
      CloseHandle(handle);
    }
#endif

    // File::createSymbolicLink (link, native_target, true)
    bool createSymbolicLink(const QFileInfo& link, const QString& native_target) {
      QString link_path = getFullPathName(link);
      if (QFileInfo::exists(link_path)) {
        if (!QFileInfo(link_path).isSymbolicLink())
          return false;
        deleteFile(QFileInfo(link_path));
      }
#if defined(_WIN32)
      QFileInfo target = getChildFile(getParentDirectory(link), native_target);
      std::wstring native_link = link_path.toStdWString();
      std::wstring native_destination = native_target.toStdWString();
      DWORD flags = QFileInfo(target.absoluteFilePath()).isDir() ? SYMBOLIC_LINK_FLAG_DIRECTORY : 0;
      return CreateSymbolicLinkW(native_link.c_str(), native_destination.c_str(), flags) != FALSE;
#else
      return symlink(QFile::encodeName(native_target).constData(), QFile::encodeName(link_path).constData()) == 0;
#endif
    }

    // JUCE 6.1.6's hasSymbolicPart: a symbolic link from the folder f up to (not including) root
    bool hasSymbolicPart(const QFileInfo& root, const QFileInfo& f) {
      QFileInfo p = f;
      while (!isSameFile(p, root)) {
        if (QFileInfo(getFullPathName(p)).isSymbolicLink())
          return true;
        QFileInfo parent = getParentDirectory(p);
        if (isSameFile(parent, p))
          break;
        p = parent;
      }
      return false;
    }

    // FileOutputStream on a new file (Linux / macOS opened 0644 before the umask, as JUCE), the bytes in
    bool writeNewFile(const QString& path, const QByteArray& bytes) {
#if defined(_WIN32)
      QFile file(path);
      if (!file.open(QIODevice::WriteOnly | QIODevice::Append))
        return false;
      file.write(bytes);
      return true;
#else
      int handle = open(QFile::encodeName(path).constData(), O_RDWR | O_CREAT, 00644);
      if (handle == -1)
        return false;
      lseek(handle, 0, SEEK_END);
      qint64 done = 0;
      while (done < bytes.size()) {
        ssize_t n = write(handle, bytes.constData() + done, static_cast<size_t>(bytes.size() - done));
        if (n <= 0)
          break;
        done += n;
      }
      close(handle);
      return true;
#endif
    }
  }

  struct ZipFile::ZipEntryHolder {
    ZipEntryHolder(const char* buffer, int file_name_length) {
      is_compressed = littleEndianShort(buffer + 10) != 0;
      file_time_milliseconds = parseFileTime(littleEndianShort(buffer + 12), littleEndianShort(buffer + 14));
      entry.fileTime = QDateTime::fromMSecsSinceEpoch(file_time_milliseconds);
      compressed_size = static_cast<qint64>(littleEndianInt(buffer + 20));
      entry.uncompressedSize = static_cast<qint64>(littleEndianInt(buffer + 24));
      stream_offset = static_cast<qint64>(littleEndianInt(buffer + 42));

      entry.externalFileAttributes = littleEndianInt(buffer + 38);
      quint32 file_type = (entry.externalFileAttributes >> 28) & 0xf;
      entry.isSymbolicLink = file_type == 0xA;

      entry.filename = fromUTF8(QByteArray(buffer + 46, file_name_length));
    }

    static qint64 parseFileTime(quint32 time, quint32 date) {
      int year = static_cast<int>(1980 + (date >> 9));
      int month = static_cast<int>(((date >> 5) & 15) - 1);
      int day = static_cast<int>(date & 31);
      int hours = static_cast<int>(time) >> 11;
      int minutes = static_cast<int>((time >> 5) & 63);
      int seconds = static_cast<int>((time & 31) << 1);
      return localTimeMilliseconds(year, month, day, hours, minutes, seconds);
    }

    ZipEntry entry;
    qint64 file_time_milliseconds = 0;
    qint64 stream_offset = 0, compressed_size = 0;
    bool is_compressed = false;
  };

  ZipFile::ZipFile(QIODevice& stream) : input_stream_(&stream) {
    int num_entries = 0;
    qint64 central_directory_position = findCentralDirectoryFileHeader(stream, num_entries);
    qint64 total = stream.size();

    if (central_directory_position >= 0 && central_directory_position < total) {
      qint64 size = total - central_directory_position;
      QByteArray header_data(size, '\0');
      if (readAt(stream, central_directory_position, header_data.data(), size) == size) {
        qint64 position = 0;
        for (int i = 0; i < num_entries; ++i) {
          if (position + 46 > size)
            break;

          const char* buffer = header_data.constData() + position;
          int file_name_length = littleEndianShort(buffer + 28);

          if (position + 46 + file_name_length > size)
            break;

          entries_.push_back(std::make_unique<ZipEntryHolder>(buffer, file_name_length));

          position += 46 + file_name_length + littleEndianShort(buffer + 30) + littleEndianShort(buffer + 32);
        }
      }
    }
  }

  ZipFile::~ZipFile() = default;

  int ZipFile::getNumEntries() const noexcept {
    return static_cast<int>(entries_.size());
  }

  const ZipFile::ZipEntry* ZipFile::getEntry(int index) const noexcept {
    if (index < 0 || index >= getNumEntries())
      return nullptr;
    return &entries_[static_cast<size_t>(index)]->entry;
  }

  // (createStreamForEntry, read to its end: the local header found, the stored or deflated data)
  QByteArray ZipFile::readEntryData(const ZipEntryHolder& holder, bool as_text) {
    char buffer[30];
    qint64 header_size = 0;
    if (readAt(*input_stream_, holder.stream_offset, buffer, 30) == 30 && littleEndianInt(buffer) == 0x04034b50u)
      header_size = 30 + littleEndianShort(buffer + 26) + littleEndianShort(buffer + 28);
    if (header_size <= 0)
      return QByteArray();

    QByteArray data(holder.compressed_size, '\0');
    qint64 got = readAt(*input_stream_, holder.stream_offset + header_size, data.data(), holder.compressed_size);
    data.truncate(got);
    if (!holder.is_compressed)
      return data;

    bool finished = false, error = false;
    QByteArray inflated = inflateRaw(data, &finished, &error);
    // (read as text -- a link's target, JUCE's readEntireStreamAsString -- no more than the stream's stated
    // length is read: MemoryOutputStream's writeFromInputStream; a file's FileOutputStream reads to the end)
    qint64 stated = holder.entry.uncompressedSize;
    qint64 limit = as_text && stated > 0 ? stated : -1;
    if (error) {
      // (JUCE's BufferedInputStream of 32 KB, or of the stated size when smaller -- at least 32 bytes)
      qint64 buffer_size = stated < 32768 ? std::max<qint64>(32, stated) : 32768;
      inflated.truncate(bytesBeforeFault(inflated.size(), buffer_size, limit));
    }
    else if (limit >= 0 && inflated.size() > limit) {
      inflated.truncate(limit);
    }
    return inflated;
  }

  Result ZipFile::uncompressTo(const QFileInfo& target_directory, bool should_overwrite_files) {
    for (int i = 0; i < getNumEntries(); ++i) {
      Result result = uncompressEntry(i, target_directory, should_overwrite_files);
      if (result.failed())
        return result;
    }
    return Result::ok();
  }

  Result ZipFile::uncompressEntry(int index, const QFileInfo& target_directory, bool should_overwrite_files) {
    const ZipEntryHolder& holder = *entries_[static_cast<size_t>(index)];

    QString entry_path = holder.entry.filename;
#if !defined(_WIN32)
    entry_path.replace(QLatin1Char('\\'), QLatin1Char('/'));
#endif
    if (entry_path.isEmpty())
      return Result::ok();

    QFileInfo target_file = getChildFile(target_directory, entry_path);

    // (JUCE 6.1.6, CVE-2021-23520: not outside the folder)
    if (!isAChildOf(target_file, target_directory))
      return Result::fail("Entry " + entry_path + " is outside the target directory");

    if (entry_path.endsWith(QLatin1Char('/')) || entry_path.endsWith(QLatin1Char('\\')))
      return createDirectory(target_file);   // (the entry is a folder, not a file)

    QByteArray data = readEntryData(holder, holder.entry.isSymbolicLink);
    QString target_path = getFullPathName(target_file);

    if (QFileInfo::exists(target_path)) {
      if (!should_overwrite_files)
        return Result::ok();

      if (!deleteFile(target_file))
        return Result::fail("Failed to write to target file: " + target_path);
    }

    QFileInfo parent = getParentDirectory(target_file);
    // (JUCE 6.1.6: not through a symbolic link below the folder)
    if (hasSymbolicPart(target_directory, parent))
      return Result::fail("Parent directory leads through symlink for target file: " + target_path);

    if (!createDirectory(parent).wasOk())
      return Result::fail("Failed to create target folder: " + getFullPathName(parent));

    if (holder.entry.isSymbolicLink) {
      // (readEntireStreamAsString: the bytes as JUCE's createStringFromData; '/' made the separator)
      QString original_file_path = createStringFromData(data);
      original_file_path.replace(QLatin1Char('/'), QDir::separator());

      if (!createSymbolicLink(target_file, original_file_path))
        return Result::fail("Failed to create symbolic link: " + original_file_path);
    }
    else {
      if (!writeNewFile(target_path, data))
        return Result::fail("Failed to write to target file: " + target_path);
    }

    qint64 time = holder.file_time_milliseconds;
#if defined(_WIN32)
    setFileTimes(target_path, 0, 0, time);
    setFileTimes(target_path, time, 0, 0);
    setFileTimes(target_path, 0, time, 0);
#else
    setFileTimes(target_path, time, 0);
    setFileTimes(target_path, 0, time);
#endif

    return Result::ok();
  }
}
