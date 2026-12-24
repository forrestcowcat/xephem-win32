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

// zip_file_test.cpp -- CowKit 0.29.0: JUCE's ZipFile::Builder; 0.30.0: reading a zip (ZipFile_qt.h); 0.36.7: every
// single byte through a fixed block.

#include <cowkit_juce/juce_core/zip/ZipFile_qt.h>

#include <QBuffer>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QObject>
#include <QTemporaryDir>
#include <QTest>

#include <random>

namespace {
  quint32 readInt(const QByteArray& data, qsizetype at) {
    quint32 v = 0;
    for (int i = 3; i >= 0; --i)
      v = (v << 8) | static_cast<quint8>(data[at + i]);
    return v;
  }

  int readShort(const QByteArray& data, qsizetype at) {
    return static_cast<quint8>(data[at]) | (static_cast<quint8>(data[at + 1]) << 8);
  }

  quint32 adler32(const QByteArray& data) {
    quint32 a = 1, b = 0;
    for (char c : data) {
      a = (a + static_cast<quint8>(c)) % 65521;
      b = (b + a) % 65521;
    }
    return (b << 16) | a;
  }

  // a raw deflate stream inflated with Qt's qUncompress: zlib's header and Adler-32 put round it
  QByteArray inflateRaw(const QByteArray& raw, const QByteArray& expected) {
    QByteArray wrapped;
    quint32 size = static_cast<quint32>(expected.size());
    for (int i = 3; i >= 0; --i)
      wrapped.append(static_cast<char>((size >> (8 * i)) & 0xff));
    wrapped.append("\x78\xda", 2);
    wrapped.append(raw);
    quint32 adler = adler32(expected);
    for (int i = 3; i >= 0; --i)
      wrapped.append(static_cast<char>((adler >> (8 * i)) & 0xff));
    return expected.isEmpty() ? QByteArray() : qUncompress(wrapped);
  }

  void write(const QString& path, const QByteArray& bytes) {
    QFile file(path);
    if (file.open(QIODevice::WriteOnly))
      file.write(bytes);
  }

  struct Entry {
    int method = 0, time = 0, date = 0, flags = 0;
    quint32 crc = 0, compressed = 0, size = 0, offset = 0, external = 0;
    int made_by = 0;
    QString name;
    QByteArray data;
  };

  // the entries as the central directory gives them, with their local headers checked against it
  bool readZip(const QByteArray& zip, std::vector<Entry>& entries) {
    qsizetype end = zip.size() - 22;
    if (end < 0 || readInt(zip, end) != 0x06054b50u)
      return false;
    int count = readShort(zip, end + 10);
    if (readShort(zip, end + 8) != count)
      return false;
    qsizetype at = readInt(zip, end + 16);
    if (at + readInt(zip, end + 12) != end)
      return false;
    for (int i = 0; i < count; ++i) {
      if (readInt(zip, at) != 0x02014b50u)
        return false;
      Entry e;
      e.made_by = readShort(zip, at + 4);
      e.flags = readShort(zip, at + 8);
      e.method = readShort(zip, at + 10);
      e.time = readShort(zip, at + 12);
      e.date = readShort(zip, at + 14);
      e.crc = readInt(zip, at + 16);
      e.compressed = readInt(zip, at + 20);
      e.size = readInt(zip, at + 24);
      int name_length = readShort(zip, at + 28);
      e.external = readInt(zip, at + 38);
      e.offset = readInt(zip, at + 42);
      e.name = QString::fromUtf8(zip.mid(at + 46, name_length));
      if (readShort(zip, at + 6) != 10 || readShort(zip, at + 30) != 0 || readShort(zip, at + 32) != 0)
        return false;
      qsizetype local = e.offset;
      if (readInt(zip, local) != 0x04034b50u || zip.mid(local + 4, 26) != zip.mid(at + 6, 26))
        return false;
      e.data = zip.mid(local + 30 + name_length, e.compressed);
      entries.push_back(e);
      at += 46 + name_length;
    }
    return true;
  }
}

class ZipFileTest : public QObject {
  Q_OBJECT

  private slots:
    void entriesAsJuce() {
      QTemporaryDir dir;
      QString t = dir.path() + "/";
      QByteArray text;
      for (int i = 0; i < 2000; ++i)
        text += "preset " + QByteArray::number(i % 37) + "\n";
      QByteArray binary;
      for (int i = 0; i < 5000; ++i)
        binary.append(static_cast<char>((i * 7919) % 251));
      write(t + "text.vital", text);
      write(t + "binary.wav", binary);
      write(t + "empty.vitallfo", QByteArray());
      // (the time packed as JUCE packs it: the seconds not halved)
      QDateTime when(QDate(2026, 12, 3), QTime(21, 45, 37));
      for (const char* name : { "text.vital", "binary.wav", "empty.vitallfo" }) {
        QFile file(t + name);
        QVERIFY(file.open(QIODevice::ReadWrite));
        QVERIFY(file.setFileTime(when, QFileDevice::FileModificationTime));
      }

      cowkit::juce::ZipFile::Builder builder;
      builder.addFile(QFileInfo(t + "text.vital"), 9, QString::fromUtf8("Bank/Presets/Ünïcode/text.vital"));
      builder.addFile(QFileInfo(t + "binary.wav"), 0, "Bank/Samples/binary.wav");
      builder.addFile(QFileInfo(t + "empty.vitallfo"), 9);
      QBuffer buffer;
      QVERIFY(buffer.open(QIODevice::WriteOnly));
      buffer.write("prefix");   // (offsets from where the writing began)
      double progress = -1.0;
      QVERIFY(builder.writeToStream(buffer, &progress));
      QCOMPARE(progress, 1.0);
      QByteArray zip = buffer.data().mid(6);

      std::vector<Entry> entries;
      QVERIFY(readZip(zip, entries));
      QCOMPARE(static_cast<int>(entries.size()), 3);
      int time = 37 + (45 << 5) + (21 << 11);
      int date = 3 + (12 << 5) + ((2026 - 1980) << 9);
      for (const Entry& e : entries) {
        QCOMPARE(e.made_by, 0x0014);
        QCOMPARE(e.flags, 0x0800);
        QCOMPARE(e.external, 0u);
        QCOMPARE(e.time, time & 0xffff);
        QCOMPARE(e.date, date);
      }
      QCOMPARE(entries[0].name, QString::fromUtf8("Bank/Presets/Ünïcode/text.vital"));
      QCOMPARE(entries[0].method, 8);
      QCOMPARE(entries[0].size, static_cast<quint32>(text.size()));
      QVERIFY(entries[0].compressed < entries[0].size / 4);
      QCOMPARE(inflateRaw(entries[0].data, text), text);
      QCOMPARE(entries[0].crc, cowkit::juce::ZipFile::crc32(0, text.constData(), text.size()));
      QCOMPARE(entries[1].method, 0);
      QCOMPARE(entries[1].data, binary);
      QCOMPARE(entries[1].offset, static_cast<quint32>(30 + entries[0].name.toUtf8().size() + entries[0].compressed));
      QCOMPARE(entries[2].name, QString("empty.vitallfo"));
      QCOMPARE(entries[2].method, 8);
      QCOMPARE(entries[2].data, QByteArray("\x03\x00", 2));
      QCOMPARE(entries[2].crc, 0u);
      QCOMPARE(entries[2].size, 0u);
    }

    void crcAsZlib() {
      QCOMPARE(cowkit::juce::ZipFile::crc32(0, "123456789", 9), 0xcbf43926u);
      QCOMPARE(cowkit::juce::ZipFile::crc32(0, "", 0), 0u);
      QCOMPARE(cowkit::juce::ZipFile::crc32(cowkit::juce::ZipFile::crc32(0, "1234", 4), "56789", 5), 0xcbf43926u);
    }

    void linksAndFailures() {
      QTemporaryDir dir;
      QString t = dir.path() + "/";
      write(t + "target.vital", "abc");
#if !defined(_WIN32)
      QVERIFY(QFile::link("target.vital", t + "link.vital"));
      QVERIFY(QFile::link("gone.vital", t + "broken.vital"));
      {
        cowkit::juce::ZipFile::Builder builder;
        builder.addFile(QFileInfo(t + "link.vital"), 9);
        QBuffer buffer;
        QVERIFY(buffer.open(QIODevice::WriteOnly));
        QVERIFY(builder.writeToStream(buffer, nullptr));
        std::vector<Entry> entries;
        QVERIFY(readZip(buffer.data(), entries));
        QCOMPARE(entries[0].made_by, 0x0314);
        QCOMPARE(entries[0].external, 0xA1ED0000u);
        QCOMPARE(entries[0].method, 0);
        QCOMPARE(entries[0].data, QByteArray("target.vital"));
        QCOMPARE(entries[0].size, 12u);
      }
      {
        // (a broken link: JUCE's File::exists is false, it is read as a file, which cannot be opened)
        cowkit::juce::ZipFile::Builder builder;
        builder.addFile(QFileInfo(t + "target.vital"), 9);
        builder.addFile(QFileInfo(t + "broken.vital"), 9);
        QBuffer buffer;
        QVERIFY(buffer.open(QIODevice::WriteOnly));
        QVERIFY(!builder.writeToStream(buffer, nullptr));
        QVERIFY(buffer.data().size() > 30);   // (the first entry was written)
      }
#endif
      cowkit::juce::ZipFile::Builder builder;
      builder.addFile(QFileInfo(t + "missing.vital"), 9);
      QBuffer buffer;
      QVERIFY(buffer.open(QIODevice::WriteOnly));
      double progress = -1.0;
      QVERIFY(!builder.writeToStream(buffer, &progress));
      QCOMPARE(progress, 0.5);
      QVERIFY(buffer.data().isEmpty());

      cowkit::juce::ZipFile::Builder nothing;
      QBuffer empty;
      QVERIFY(empty.open(QIODevice::WriteOnly));
      QVERIFY(nothing.writeToStream(empty, nullptr));
      QCOMPARE(empty.data(), QByteArray("PK\x05\x06\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0", 22));
    }
    void inflateAsZlib() {
      // (0.30.0) the reader's inflate against Qt's zlib deflate at every level, fixed and dynamic blocks,
      // long and short inputs; a stored block; faults and truncation
      std::mt19937 rng(57);
      for (int round = 0; round < 300; ++round) {
        QByteArray input;
        int size = round < 10 ? round + 1 : static_cast<int>(rng() % 70000) + 1;   // (qCompress gives no deflate data for nothing)
        int kind = static_cast<int>(rng() % 3);
        for (int i = 0; i < size; ++i) {
          if (kind == 0)
            input.append(static_cast<char>(rng()));
          else if (kind == 1)
            input.append("abcab"[rng() % 5]);
          else
            input.append(static_cast<char>('a' + (i / 13) % 26));
        }
        int level = static_cast<int>(rng() % 10);
        QByteArray z = qCompress(input, level);
        QByteArray raw = z.mid(6, z.size() - 10);
        bool finished = false, error = true;
        // (0.36.2: on Windows the first round ("b") came out empty; this says what Qt's zlib gave there, and
        // whether Qt's own reader takes it, before the comparison stops the test)
        QByteArray inflated = cowkit::juce::ZipFile::inflateRaw(raw, &finished, &error);
        if (inflated != input) {
          // (0.36.3: and four hand-made streams, to see which step goes wrong: a stored block, a fixed block
          // with only its end, "a", "b")
          const char* const streams[] = { "010100feff62", "0300", "4b0400", "4b0200" };
          for (const char* hex : streams) {
            bool f = false, e = true;
            QByteArray o = cowkit::juce::ZipFile::inflateRaw(QByteArray::fromHex(hex), &f, &e);
            qWarning("inflate: %s -> \"%s\" finished %d error %d", hex, o.constData(), f, e);
          }
          qWarning("inflate: fixed codes: %s", cowkit::juce::ZipFile::describeFixedCodes().constData());
          for (const char* hex : { "0300", "4b0400", "4b0200" }) {
            QByteArray trace;
            bool f = false, e = false;
            cowkit::juce::ZipFile::inflateRawTraced(QByteArray::fromHex(hex), &f, &e, &trace);
            qWarning("inflate: trace %s: %s", hex, trace.constData());
          }
        }
        if (inflated != input)
          qWarning("inflate: round %d, level %d, %d bytes in, %d out, finished %d, error %d, qUncompress %s; data %s",
                   round, level, static_cast<int>(input.size()), static_cast<int>(inflated.size()), finished, error,
                   qUncompress(z) == input ? "reads it" : "does not read it", raw.left(64).toHex().constData());
        QCOMPARE(inflated, input);
        QVERIFY(finished);
        QVERIFY(!error);
        if (size > 100) {
          QByteArray cut = cowkit::juce::ZipFile::inflateRaw(raw.left(raw.size() / 2), &finished, &error);
          QVERIFY(!finished);
          QVERIFY(!error);
          QVERIFY(input.startsWith(cut));
        }
      }
      bool finished = false, error = false;
      QCOMPARE(cowkit::juce::ZipFile::inflateRaw(QByteArray("\x01\x03\x00\xfc\xff" "abc", 8), &finished, &error),
               QByteArray("abc"));
      QVERIFY(finished && !error);
      QCOMPARE(cowkit::juce::ZipFile::inflateRaw(QByteArray("\x01\x03\x00\xfd\xff" "abc", 8), &finished, &error),
               QByteArray());
      QVERIFY(!finished && error);   // (stored lengths that do not match)
      cowkit::juce::ZipFile::inflateRaw(QByteArray("\x07", 1), &finished, &error);
      QVERIFY(!finished && error);   // (block type 3)
      // a fixed block: 'a', then a distance before the start
      QByteArray fixed = qCompress(QByteArray("aaaaaaaaaaaaaaaaaaaa"), 9);
      QByteArray raw = fixed.mid(6, fixed.size() - 10);
      QCOMPARE(cowkit::juce::ZipFile::inflateRaw(raw, &finished, &error), QByteArray("aaaaaaaaaaaaaaaaaaaa"));
      QVERIFY(finished && !error);
      // (the same block with the first literal taken out: its back-reference has nothing to copy)
      QByteArray bad;
      bad.append(static_cast<char>(0x03));   // BFINAL, fixed; then length 3 (257 = 0000001, 7 bits) ...
      bad.append(static_cast<char>(0x02));   // ... distance 1 (00000, 5 bits): too far back
      bad.append(static_cast<char>(0x00));
      cowkit::juce::ZipFile::inflateRaw(bad, &finished, &error);
      QVERIFY(error);
    }

    void everySingleByteFixed() {
      // (0.36.7, requested by Forrest Cowcat) every byte 0-255 alone, at every level: zlib gives a fixed
      // block for one byte, the case that came out empty in 0.36.6's Windows Release
      for (int c = 0; c < 256; ++c) {
        for (int level = 0; level <= 9; ++level) {
          QByteArray input(1, static_cast<char>(c));
          QByteArray z = qCompress(input, level);
          QByteArray raw = z.mid(6, z.size() - 10);
          bool finished = false, error = true;
          QByteArray inflated = cowkit::juce::ZipFile::inflateRaw(raw, &finished, &error);
          if (inflated != input || !finished || error) {
            QByteArray trace;
            bool f = false, e = false;
            cowkit::juce::ZipFile::inflateRawTraced(raw, &f, &e, &trace);
            qWarning("inflate: byte %d, level %d, data %s: %s", c, level, raw.toHex().constData(), trace.constData());
          }
          QCOMPARE(inflated, input);
          QVERIFY(finished);
          QVERIFY(!error);
        }
      }
    }

    void readsWhatTheBuilderWrote() {
      // (0.30.0) a zip written with the Builder read back: entries, sizes, times, the files unpacked; a
      // link entry made a link; overwriting or not
      QTemporaryDir dir;
      QString t = dir.path() + "/";
      QDir().mkpath(t + "in");
      QByteArray text;
      for (int i = 0; i < 9000; ++i)
        text += "preset " + QByteArray::number(i % 41) + "\n";
      write(t + "in/text.vital", text);
      write(t + "in/stored.wav", "RIFF stored");
      write(t + "in/empty.vitallfo", QByteArray());
      QDateTime when(QDate(2025, 6, 7), QTime(8, 9, 10));
      for (const char* name : { "in/text.vital", "in/stored.wav", "in/empty.vitallfo" }) {
        QFile file(t + name);
        QVERIFY(file.open(QIODevice::ReadWrite));
        QVERIFY(file.setFileTime(when, QFileDevice::FileModificationTime));
      }
#if !defined(_WIN32)
      QVERIFY(QFile::link("text.vital", t + "in/link.vital"));
#endif
      cowkit::juce::ZipFile::Builder builder;
      builder.addFile(QFileInfo(t + "in/text.vital"), 9, QString::fromUtf8("Bänk/Presets/text.vital"));
      builder.addFile(QFileInfo(t + "in/stored.wav"), 0, "Bänk/Samples/stored.wav");
      builder.addFile(QFileInfo(t + "in/empty.vitallfo"), 9, "Bänk/LFOs/empty.vitallfo");
#if !defined(_WIN32)
      builder.addFile(QFileInfo(t + "in/link.vital"), 9, "Bänk/Presets/link.vital");
#endif
      {
        QFile out(t + "bank.vitalbank");
        QVERIFY(out.open(QIODevice::WriteOnly));
        QVERIFY(builder.writeToStream(out, nullptr));
      }

      QFile in(t + "bank.vitalbank");
      QVERIFY(in.open(QIODevice::ReadOnly));
      cowkit::juce::ZipFile zip(in);
#if !defined(_WIN32)
      QCOMPARE(zip.getNumEntries(), 4);
      QVERIFY(zip.getEntry(3)->isSymbolicLink);
#else
      QCOMPARE(zip.getNumEntries(), 3);
#endif
      QCOMPARE(zip.getEntry(0)->filename, QString::fromUtf8("Bänk/Presets/text.vital"));
      QCOMPARE(zip.getEntry(0)->uncompressedSize, static_cast<qint64>(text.size()));
      // (the zip keeps even seconds: JUCE packs the seconds unhalved, and reading doubles them)
      QCOMPARE(zip.getEntry(0)->fileTime, when.addSecs(10));
      QVERIFY(!zip.getEntry(0)->isSymbolicLink);
      QVERIFY(zip.getEntry(-1) == nullptr && zip.getEntry(9) == nullptr);

      QString out = t + "out";
      cowkit::juce::Result result = zip.uncompressTo(QFileInfo(out));
      QVERIFY2(result.wasOk(), qPrintable(result.getErrorMessage()));
      auto read = [](const QString& path) {
        QFile f(path);
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("<missing>");
      };
      QCOMPARE(read(out + QString::fromUtf8("/Bänk/Presets/text.vital")), text);
      QCOMPARE(read(out + QString::fromUtf8("/Bänk/Samples/stored.wav")), QByteArray("RIFF stored"));
      QCOMPARE(read(out + QString::fromUtf8("/Bänk/LFOs/empty.vitallfo")), QByteArray());
      QCOMPARE(QFileInfo(out + QString::fromUtf8("/Bänk/Samples/stored.wav")).lastModified(), when.addSecs(10));
#if !defined(_WIN32)
      QFileInfo link(out + QString::fromUtf8("/Bänk/Presets/link.vital"));
      QVERIFY(link.isSymLink());
      QCOMPARE(link.symLinkTarget(), out + QString::fromUtf8("/Bänk/Presets/text.vital"));
#endif
      write(out + QString::fromUtf8("/Bänk/Samples/stored.wav"), "changed");
      QVERIFY(zip.uncompressTo(QFileInfo(out), false).wasOk());
      QCOMPARE(read(out + QString::fromUtf8("/Bänk/Samples/stored.wav")), QByteArray("changed"));
      QVERIFY(zip.uncompressTo(QFileInfo(out), true).wasOk());
      QCOMPARE(read(out + QString::fromUtf8("/Bänk/Samples/stored.wav")), QByteArray("RIFF stored"));

      QBuffer junk;
      junk.setData("not a zip at all, nothing in here");
      QVERIFY(junk.open(QIODevice::ReadOnly));
      cowkit::juce::ZipFile none(junk);
      QCOMPARE(none.getNumEntries(), 0);
      QVERIFY(none.uncompressTo(QFileInfo(t + "none")).wasOk());
    }

    void zipSlipRefused() {
      // (0.30.0) JUCE 6.1.6's fix for CVE-2021-23520: entries outside the folder, or through a link in it
      QTemporaryDir dir;
      QString t = dir.path() + "/";
      write(t + "payload", "evil");
      auto zipOf = [&](const QStringList& names) {
        cowkit::juce::ZipFile::Builder builder;
        for (const QString& name : names)
          builder.addFile(QFileInfo(t + "payload"), 0, name);
        QBuffer buffer;
        buffer.open(QIODevice::WriteOnly);
        builder.writeToStream(buffer, nullptr);
        return buffer.data();
      };
      QString out = t + "out";
      QDir().mkpath(out);
      auto unpack = [&](const QByteArray& bytes) {
        QBuffer buffer;
        buffer.setData(bytes);
        buffer.open(QIODevice::ReadOnly);
        cowkit::juce::ZipFile zip(buffer);
        return zip.uncompressTo(QFileInfo(out)).getErrorMessage();
      };
      QCOMPARE(unpack(zipOf({ "ok.vital", "../escaped.vital" })),
               QString("Entry ../escaped.vital is outside the target directory"));
      QVERIFY(QFile::exists(out + "/ok.vital"));
      QVERIFY(!QFile::exists(t + "escaped.vital"));
#if !defined(_WIN32)
      QCOMPARE(unpack(zipOf({ t + "abs.vital" })), "Entry " + t + "abs.vital is outside the target directory");
      QVERIFY(!QFile::exists(t + "abs.vital"));
      QCOMPARE(unpack(zipOf({ "..\\back.vital" })), QString("Entry ../back.vital is outside the target directory"));
      QDir().mkpath(t + "elsewhere");
      QVERIFY(QFile::link(t + "elsewhere", out + "/linked"));
      QCOMPARE(unpack(zipOf({ "linked/x.vital" })),
               "Parent directory leads through symlink for target file: " + out + "/linked/x.vital");
      QVERIFY(!QFile::exists(t + "elsewhere/x.vital"));
#endif
    }
};

int runZipFileTest(int argc, char** argv) {
  ZipFileTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "zip_file_test.moc"
