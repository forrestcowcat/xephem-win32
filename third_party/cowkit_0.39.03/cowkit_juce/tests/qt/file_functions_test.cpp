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

// file_functions_test.cpp -- CowKit 0.17.0: JUCE File's functions on QFileInfo (FileFunctions_qt.h).

#include <cowkit_juce/juce_core/files/FileFunctions_qt.h>

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QObject>
#include <QSet>
#include <QTemporaryDir>
#include <QTest>

#if defined(_WIN32)
  // (0.32.1: windows.h's min / max macros break std::min / std::max and numeric_limits<>::max; MSVC found it,
  // Vital 1.0.6.63 on Windows)
  #ifndef NOMINMAX
    #define NOMINMAX
  #endif
  #include <windows.h>
#else
  #include <sys/stat.h>
  #include <unistd.h>
#endif

namespace {
  void touch(const QString& path) {
    QFile file(path);
    if (file.open(QIODevice::WriteOnly))
      file.write("x");
  }

  // the paths below root, '/'-separated, so the expected sets read the same on every system
  QSet<QString> relative(const QString& root, const QList<QFileInfo>& files) {
    QSet<QString> result;
    QDir dir(root);
    for (const QFileInfo& file : files)
      result.insert(dir.relativeFilePath(file.absoluteFilePath()));
    return result;
  }

  int indexOf(const QString& root, const QList<QFileInfo>& files, const QString& name) {
    QDir dir(root);
    for (int i = 0; i < files.size(); ++i) {
      if (dir.relativeFilePath(files[i].absoluteFilePath()) == name)
        return i;
    }
    return -1;
  }

  void makeHidden(const QString& path) {
#if defined(_WIN32)
    // (on Windows a hidden file has the attribute; a name starting with a dot is not hidden)
    std::wstring native = QDir::toNativeSeparators(path).toStdWString();
    SetFileAttributesW(native.c_str(), GetFileAttributesW(native.c_str()) | FILE_ATTRIBUTE_HIDDEN);
#else
    (void)path;
#endif
  }
}

class FileFunctionsTest : public QObject {
  Q_OBJECT

  private:
    QTemporaryDir temp_;
    QString root_;

  private slots:
    void initTestCase() {
      QVERIFY(temp_.isValid());
      root_ = QDir::cleanPath(temp_.path());
      QDir dir(root_);
      QVERIFY(dir.mkpath("sub/deeper"));
      QVERIFY(dir.mkpath(".hiddendir"));
      QVERIFY(dir.mkpath("Folder.vital"));
      touch(root_ + "/b.vital");
      touch(root_ + "/A.VITAL");
      touch(root_ + "/c.txt");
      touch(root_ + "/.hidden.vital");
      touch(root_ + "/sub/x.vital");
      touch(root_ + "/sub/deeper/y.vital");
      touch(root_ + "/.hiddendir/z.vital");
      makeHidden(root_ + "/.hidden.vital");
      makeHidden(root_ + "/.hiddendir");
    }

    void fullPathName() {
      QString native_b = QDir::toNativeSeparators(root_ + "/b.vital");
      QCOMPARE(cowkit::juce::getFullPathName(QFileInfo(root_ + "/sub/../b.vital")), native_b);
      QCOMPARE(cowkit::juce::getFullPathName(QFileInfo(root_ + "//b.vital")), native_b);
      QCOMPARE(cowkit::juce::getFullPathName(QFileInfo(root_ + "/sub/")), QDir::toNativeSeparators(root_ + "/sub"));
      QCOMPARE(cowkit::juce::getFullPathName(QFileInfo()), QString());
    }

    void sameFile() {
      QVERIFY(cowkit::juce::isSameFile(QFileInfo(root_ + "/sub/../b.vital"), QFileInfo(root_ + "/b.vital")));
      QVERIFY(!cowkit::juce::isSameFile(QFileInfo(root_ + "/b.vital"), QFileInfo(root_ + "/c.txt")));
      QVERIFY(cowkit::juce::isSameFile(QFileInfo(), QFileInfo()));
      // JUCE: the paths compared, ignoring A-Z case on Windows and macOS only
      bool upper_same = cowkit::juce::isSameFile(QFileInfo(root_ + "/b.vital"), QFileInfo(root_ + "/B.VITAL"));
      QCOMPARE(upper_same, !cowkit::juce::areFileNamesCaseSensitive());
#if defined(__linux__)
      QVERIFY(cowkit::juce::areFileNamesCaseSensitive());
#endif
    }

    void nameWithoutExtension() {
      QCOMPARE(cowkit::juce::getFileNameWithoutExtension(QFileInfo("/a/b/name.tar.gz")), QString("name.tar"));
      QCOMPARE(cowkit::juce::getFileNameWithoutExtension(QFileInfo("/a/b/.hidden")), QString(".hidden"));
      QCOMPARE(cowkit::juce::getFileNameWithoutExtension(QFileInfo("/a/x.y/noext")), QString("noext"));
      QCOMPARE(cowkit::juce::getFileNameWithoutExtension(QFileInfo("/a/b/trailing.")), QString("trailing"));
    }

    // (0.20.0) File::withFileExtension, compared as full path names (Windows puts the drive in front)
    void withExtension() {
      auto full = [](const QString& path) { return cowkit::juce::getFullPathName(QFileInfo(path)); };
      auto with = [](const QString& path, const QString& extension) {
        return cowkit::juce::getFullPathName(cowkit::juce::withFileExtension(QFileInfo(path), extension));
      };
      QCOMPARE(with("/a/b/name.tar.gz", "vitallfo"), full("/a/b/name.tar.vitallfo"));
      QCOMPARE(with("/a/b/name", "vitallfo"), full("/a/b/name.vitallfo"));
      QCOMPARE(with("/a/b/name.txt", ".wav"), full("/a/b/name.wav"));          // (already a dot: not doubled)
      QCOMPARE(with("/a/b/name.txt", ""), full("/a/b/name"));                  // (empty: the dot goes too)
      QCOMPARE(with("/a/b/.hidden", "vitallfo"), full("/a/b/.vitallfo"));      // (JUCE's getFileName's last dot)
      QCOMPARE(with("/a/b/trailing.", "x"), full("/a/b/trailing.x"));
      QCOMPARE(with("/a/x.y/noext", "z"), full("/a/x.y/noext.z"));             // (a dot in the folder only)
      QCOMPARE(with("/a/b/../c/name.q", "r"), full("/a/c/name.r"));
      QCOMPARE(with("/name.q", "r"), full("/name.r"));                         // (in the root)
      QCOMPARE(with("/a/b/name.q", "./r"), full("/a/b/name./r"));            // (as JUCE: the name is "name./r")
      QCOMPARE(with("/a/b/.hidden", "./x"), full("/a/b/x"));                   // (getChildFile takes "./" off)
      QCOMPARE(with("/a/b/.hidden", "../x"), full("/a/x"));                    // (and "../" takes a folder off)
      QVERIFY(cowkit::juce::withFileExtension(QFileInfo(), "x").filePath().isEmpty());
      QCOMPARE(cowkit::juce::getFileNameWithoutExtension(cowkit::juce::withFileExtension(QFileInfo("/a/b/n.old"), "vitallfo")),
               QString("n"));
    }

    void wildcards() {
      QVERIFY(cowkit::juce::matchesWildcard("abc", "a*c", false));
      QVERIFY(!cowkit::juce::matchesWildcard("ac", "a?c", false));
      QVERIFY(cowkit::juce::matchesWildcard("abc", "*", false));
      QVERIFY(cowkit::juce::matchesWildcard("", "*", false));
      QVERIFY(!cowkit::juce::matchesWildcard("", "**", false));   // (JUCE's matcher: as JUCE)
      QVERIFY(cowkit::juce::matchesWildcard("ABC.Vital", "abc.vital", true));
      QVERIFY(!cowkit::juce::matchesWildcard("ABC.Vital", "abc.vital", false));
      QVERIFY(!cowkit::juce::matchesWildcard(QString::fromUtf8("\xc3\x84" "b"), QString::fromUtf8("\xc3\xa4" "b"), true));
      QVERIFY(cowkit::juce::matchesWildcard("a.b.vital", "*.vital", false));
      QVERIFY(!cowkit::juce::matchesWildcard("a.vitalx", "*.vital", false));
    }

    void recursiveFiles() {
      QList<QFileInfo> found = cowkit::juce::findChildFiles(QFileInfo(root_), cowkit::juce::findFiles, true, "*.vital");
      QSet<QString> expected = { "b.vital", ".hidden.vital", "sub/x.vital", "sub/deeper/y.vital", ".hiddendir/z.vital" };
      // (recursive: JUCE matches the names itself, ignoring case except on Linux)
      if (!cowkit::juce::areFileNamesCaseSensitive())
        expected.insert("A.VITAL");
      QCOMPARE(relative(root_, found), expected);
    }

    void folderBeforeItsFiles() {
      QList<QFileInfo> found = cowkit::juce::findChildFiles(QFileInfo(root_), cowkit::juce::findFilesAndDirectories, true);
      int sub = indexOf(root_, found, "sub");
      int deeper = indexOf(root_, found, "sub/deeper");
      int x = indexOf(root_, found, "sub/x.vital");
      int y = indexOf(root_, found, "sub/deeper/y.vital");
      QVERIFY(sub >= 0 && deeper > sub && x > sub && y > deeper);
      // the folder's whole contents come before the next entry of its parent
      int after_sub = -1;
      for (int i = sub + 1; i < found.size(); ++i) {
        if (!QDir(root_).relativeFilePath(found[i].absoluteFilePath()).startsWith("sub/")) {
          after_sub = i;
          break;
        }
      }
      QVERIFY(after_sub < 0 || (after_sub > x && after_sub > y));
      QCOMPARE(found.size(), 11);
    }

    void ignoreHidden() {
      QList<QFileInfo> found = cowkit::juce::findChildFiles(QFileInfo(root_), cowkit::juce::findFiles | cowkit::juce::ignoreHiddenFiles,
                                                     true, "*.vital");
      QSet<QString> names = relative(root_, found);
      QVERIFY(!names.contains(".hidden.vital"));
      QVERIFY(!names.contains(".hiddendir/z.vital"));
      QVERIFY(names.contains("sub/deeper/y.vital"));
    }

    void oneWildcardSystemIgnoresCase() {
      // one pattern, no recursion: the system matches it, ignoring case on every system (fnmatch
      // FNM_CASEFOLD, FindFirstFile)
      QSet<QString> found = relative(root_, cowkit::juce::findChildFiles(QFileInfo(root_), cowkit::juce::findFiles, false, "*.vital"));
      QCOMPARE(found, (QSet<QString>{ "b.vital", "A.VITAL", ".hidden.vital" }));
      // two patterns: JUCE matches each name itself, ignoring case except on Linux
      QSet<QString> two = relative(root_, cowkit::juce::findChildFiles(QFileInfo(root_), cowkit::juce::findFiles, false, "*.txt; *.vital"));
      QSet<QString> expected = { "b.vital", ".hidden.vital", "c.txt" };
      if (!cowkit::juce::areFileNamesCaseSensitive())
        expected.insert("A.VITAL");
      QCOMPARE(two, expected);
    }

    void folders() {
      QSet<QString> found = relative(root_, cowkit::juce::findChildFiles(QFileInfo(root_), cowkit::juce::findDirectories, false));
      QCOMPARE(found, (QSet<QString>{ "sub", ".hiddendir", "Folder.vital" }));
      // the system's match applies to folders too
      QSet<QString> matching = relative(root_, cowkit::juce::findChildFiles(QFileInfo(root_), cowkit::juce::findDirectories, false, "*.vital"));
      QCOMPARE(matching, (QSet<QString>{ "Folder.vital" }));
    }

    void numberOfChildFiles() {
      QCOMPARE(cowkit::juce::getNumberOfChildFiles(QFileInfo(root_), cowkit::juce::findFiles), 4);
      QCOMPARE(cowkit::juce::getNumberOfChildFiles(QFileInfo(root_), cowkit::juce::findDirectories), 3);
      QCOMPARE(cowkit::juce::getNumberOfChildFiles(QFileInfo(root_ + "/no such folder"), cowkit::juce::findFiles), 0);
      QCOMPARE(cowkit::juce::findChildFiles(QFileInfo(), cowkit::juce::findFiles, true).size(), 0);
    }

    void namesOfDotsSkipped() {
#if defined(_WIN32)
      QSKIP("Windows has no file names made only of dots");
#else
      QTemporaryDir dots;
      touch(dots.path() + "/...");
      touch(dots.path() + "/a");
      QCOMPARE(cowkit::juce::getNumberOfChildFiles(QFileInfo(dots.path()), cowkit::juce::findFiles), 1);
#endif
    }

    void deleteRecursivelyAsJuce() {
      // (0.18.0) a tree with hidden files: all gone; a missing file counts as deleted
      QDir dir(root_);
      QVERIFY(dir.mkpath("gone/inner/.secret"));
      touch(root_ + "/gone/a.vital");
      touch(root_ + "/gone/.hidden");
      touch(root_ + "/gone/inner/b.txt");
      touch(root_ + "/gone/inner/.secret/c");
      makeHidden(root_ + "/gone/.hidden");
      QVERIFY(cowkit::juce::deleteRecursively(QFileInfo(root_ + "/gone")));
      QVERIFY(!QFileInfo::exists(root_ + "/gone"));
      QVERIFY(cowkit::juce::deleteRecursively(QFileInfo(root_ + "/gone")));
      QVERIFY(cowkit::juce::deleteFile(QFileInfo(root_ + "/never-there")));
      // a single file; a folder that is not empty is not removed by deleteFile
      touch(root_ + "/single.vital");
      QVERIFY(cowkit::juce::deleteRecursively(QFileInfo(root_ + "/single.vital")));
      QVERIFY(!QFileInfo::exists(root_ + "/single.vital"));
      QVERIFY(dir.mkpath("full"));
      touch(root_ + "/full/f");
      QVERIFY(!cowkit::juce::deleteFile(QFileInfo(root_ + "/full")));
      QVERIFY(QFileInfo::exists(root_ + "/full/f"));
      QVERIFY(cowkit::juce::deleteRecursively(QFileInfo(root_ + "/full")));
#if !defined(_WIN32)
      // a link to a folder: the link goes, the folder and its files stay (unless followed)
      QVERIFY(dir.mkpath("target"));
      touch(root_ + "/target/kept");
      QVERIFY(QFile::link(root_ + "/target", root_ + "/link"));
      QVERIFY(cowkit::juce::deleteRecursively(QFileInfo(root_ + "/link")));
      QVERIFY(!QFileInfo(root_ + "/link").isSymbolicLink());
      QVERIFY(QFileInfo::exists(root_ + "/target/kept"));
      QVERIFY(QFile::link(root_ + "/target", root_ + "/link2"));
      QVERIFY(cowkit::juce::deleteRecursively(QFileInfo(root_ + "/link2"), true));
      QVERIFY(!QFileInfo::exists(root_ + "/target/kept"));
      QVERIFY(cowkit::juce::deleteRecursively(QFileInfo(root_ + "/target")));
#endif
    }

    void copyFileToAsJuce() {
      // (0.27.0) a new copy; an existing target replaced (also a longer one); the same file is true
      // without touching it; a missing source is false and leaves the target alone
      auto write = [](const QString& path, const QByteArray& data) {
        QFile f(path);
        return f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write(data) == data.size();
      };
      auto read = [](const QString& path) {
        QFile f(path);
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("<missing>");
      };
      QDir dir(root_);
      QVERIFY(dir.mkpath("copies"));
      QByteArray data;
      for (int i = 0; i < 20000; ++i)
        data.append(static_cast<char>(i * 7));
      QVERIFY(write(root_ + "/copies/source.vitalskin", data));
      QVERIFY(cowkit::juce::copyFileTo(QFileInfo(root_ + "/copies/source.vitalskin"),
                                       QFileInfo(root_ + "/copies/new.vitalskin")));
      QCOMPARE(read(root_ + "/copies/new.vitalskin"), data);
      QVERIFY(write(root_ + "/copies/longer", QByteArray(50000, 'x')));
      QVERIFY(cowkit::juce::copyFileTo(QFileInfo(root_ + "/copies/source.vitalskin"), QFileInfo(root_ + "/copies/longer")));
      QCOMPARE(read(root_ + "/copies/longer"), data);
      QVERIFY(cowkit::juce::copyFileTo(QFileInfo(root_ + "/copies/source.vitalskin"),
                                       QFileInfo(root_ + "/copies/../copies/./source.vitalskin")));
      QCOMPARE(read(root_ + "/copies/source.vitalskin"), data);
      QVERIFY(write(root_ + "/copies/kept", "kept"));
      QVERIFY(!cowkit::juce::copyFileTo(QFileInfo(root_ + "/copies/not-there"), QFileInfo(root_ + "/copies/kept")));
      QCOMPARE(read(root_ + "/copies/kept"), QByteArray("kept"));
      // an empty source copies as an empty file; a target folder that is not empty stays and fails it; an
      // empty one is replaced; a target in a folder that is not there fails
      QVERIFY(write(root_ + "/copies/empty", ""));
      QVERIFY(cowkit::juce::copyFileTo(QFileInfo(root_ + "/copies/empty"), QFileInfo(root_ + "/copies/empty2")));
      QCOMPARE(read(root_ + "/copies/empty2"), QByteArray());
      QVERIFY(dir.mkpath("copies/full"));
      QVERIFY(write(root_ + "/copies/full/f", "f"));
      QVERIFY(!cowkit::juce::copyFileTo(QFileInfo(root_ + "/copies/source.vitalskin"), QFileInfo(root_ + "/copies/full")));
      QCOMPARE(read(root_ + "/copies/full/f"), QByteArray("f"));
      QVERIFY(dir.mkpath("copies/hollow"));
      QVERIFY(cowkit::juce::copyFileTo(QFileInfo(root_ + "/copies/source.vitalskin"), QFileInfo(root_ + "/copies/hollow")));
      QCOMPARE(read(root_ + "/copies/hollow"), data);
      QVERIFY(!cowkit::juce::copyFileTo(QFileInfo(root_ + "/copies/source.vitalskin"),
                                        QFileInfo(root_ + "/copies/nowhere/x")));
#if !defined(_WIN32)
      // Linux: a folder as the source removes the target and copies nothing; a new copy is 0644 under
      // the umask, whatever the source's mode was
      QVERIFY(write(root_ + "/copies/before-folder", "b"));
      QVERIFY(!cowkit::juce::copyFileTo(QFileInfo(root_ + "/copies/full"), QFileInfo(root_ + "/copies/before-folder")));
      QVERIFY(!QFileInfo::exists(root_ + "/copies/before-folder"));
      mode_t old_mask = umask(0002);
      QVERIFY(QFile::setPermissions(root_ + "/copies/source.vitalskin",
                                    QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner | QFile::ReadOther |
                                    QFile::WriteOther));
      QVERIFY(cowkit::juce::copyFileTo(QFileInfo(root_ + "/copies/source.vitalskin"), QFileInfo(root_ + "/copies/mode")));
      umask(old_mask);
      struct stat info;
      QCOMPARE(stat(QFile::encodeName(root_ + "/copies/mode").constData(), &info), 0);
      QCOMPARE(static_cast<int>(info.st_mode & 0777), 0644);
#endif
    }

    void hasWriteAccessAsJuce() {
      // (0.27.0) a file and a folder that are there; something missing asks its folder (also two levels
      // down); a read-only file
      QDir dir(root_);
      QVERIFY(dir.mkpath("access"));
      touch(root_ + "/access/file");
      QVERIFY(cowkit::juce::hasWriteAccess(QFileInfo(root_ + "/access/file")));
      QVERIFY(cowkit::juce::hasWriteAccess(QFileInfo(root_ + "/access")));
      QVERIFY(cowkit::juce::hasWriteAccess(QFileInfo(root_ + "/access/missing")));
      QVERIFY(cowkit::juce::hasWriteAccess(QFileInfo(root_ + "/access/missing/deeper/x")));
      touch(root_ + "/access/read-only");
      QVERIFY(QFile::setPermissions(root_ + "/access/read-only", QFile::ReadOwner | QFile::ReadGroup | QFile::ReadOther));
#if defined(_WIN32)
      QVERIFY(!cowkit::juce::hasWriteAccess(QFileInfo(root_ + "/access/read-only")));
      QVERIFY(cowkit::juce::hasWriteAccess(QFileInfo()));
#else
  #if defined(__linux__)
      // (root may write anything, as JUCE says)
      QCOMPARE(cowkit::juce::hasWriteAccess(QFileInfo(root_ + "/access/read-only")), geteuid() == 0);
  #else
      QVERIFY(!cowkit::juce::hasWriteAccess(QFileInfo(root_ + "/access/read-only")));
  #endif
      QVERIFY(!cowkit::juce::hasWriteAccess(QFileInfo()));
#endif
      QVERIFY(QFile::setPermissions(root_ + "/access/read-only", QFile::ReadOwner | QFile::WriteOwner));
    }

    void moveFileToAsJuce() {
      // (0.28.0) a rename; an existing target replaced; the same path is true; a missing source is false;
      // a target folder that is not empty fails it and stays
      auto write = [](const QString& path, const QByteArray& data) {
        QFile f(path);
        return f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write(data) == data.size();
      };
      auto read = [](const QString& path) {
        QFile f(path);
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("<missing>");
      };
      QDir dir(root_);
      QVERIFY(dir.mkpath("moves/full"));
      QString m = root_ + "/moves/";
      QVERIFY(write(m + "a.vital", "first"));
      QVERIFY(cowkit::juce::moveFileTo(QFileInfo(m + "a.vital"), QFileInfo(m + "b.vital")));
      QVERIFY(!QFileInfo::exists(m + "a.vital"));
      QCOMPARE(read(m + "b.vital"), QByteArray("first"));
      QVERIFY(write(m + "c.vital", "second"));
      QVERIFY(cowkit::juce::moveFileTo(QFileInfo(m + "c.vital"), QFileInfo(m + "b.vital")));
      QCOMPARE(read(m + "b.vital"), QByteArray("second"));
      QVERIFY(cowkit::juce::moveFileTo(QFileInfo(m + "b.vital"), QFileInfo(m + "./b.vital")));
      QVERIFY(!cowkit::juce::moveFileTo(QFileInfo(m + "missing"), QFileInfo(m + "b.vital")));
      QCOMPARE(read(m + "b.vital"), QByteArray("second"));
      QVERIFY(write(m + "full/f", "f"));
      QVERIFY(!cowkit::juce::moveFileTo(QFileInfo(m + "b.vital"), QFileInfo(m + "full")));
      QCOMPARE(read(m + "full/f"), QByteArray("f"));
      QCOMPARE(read(m + "b.vital"), QByteArray("second"));
      // a folder moves too
      QVERIFY(dir.mkpath("moves/folder/inner"));
      QVERIFY(cowkit::juce::moveFileTo(QFileInfo(m + "folder"), QFileInfo(m + "renamed")));
      QVERIFY(QFileInfo(m + "renamed/inner").isDir());
    }

    void creationTimeAsJuce() {
      // (0.28.0) a file that is there has a time (Linux: in whole seconds); one that is not has 0
      touch(root_ + "/created");
      qint64 created = cowkit::juce::getCreationTime(QFileInfo(root_ + "/created"));
      qint64 now = QDateTime::currentMSecsSinceEpoch();
      QVERIFY(created > 0 && created <= now + 1000 && created > now - 600000);
#if defined(__linux__)
      QCOMPARE(created % 1000, 0);
#endif
      QCOMPARE(cowkit::juce::getCreationTime(QFileInfo(root_ + "/not-there")), 0);
      QCOMPARE(cowkit::juce::getCreationTime(QFileInfo()), 0);
    }

    void legalFileNameAsJuce() {
      // (0.28.0) the characters JUCE takes out; long names cut to 128 characters, a short extension kept
      QCOMPARE(cowkit::juce::createLegalFileName("a\"b#c@d,e;f:g<h>i*j^k|l?m\\n/o.vital"), QString("abcdefghijklmno.vital"));
      QCOMPARE(cowkit::juce::createLegalFileName("plain name.vital"), QString("plain name.vital"));
      QString long_name = QString(140, QChar('x')) + ".vital";
      QString legal = cowkit::juce::createLegalFileName(long_name);
      QCOMPARE(legal.size(), 128);
      QVERIFY(legal.endsWith(".vital"));
      QString long_extension = QString(130, QChar('y')) + "." + QString(20, QChar('z'));
      QCOMPARE(cowkit::juce::createLegalFileName(long_extension), long_extension.left(128));
      // (a character outside the 16-bit range counts once, as in JUCE)
      QString wide;
      for (int i = 0; i < 130; ++i)
        wide += QString::fromUcs4(U"\U0001F431", 1);
      QCOMPARE(cowkit::juce::createLegalFileName(wide).toStdU32String().size(), static_cast<size_t>(128));
    }

    void textFilesAsJuce() {
      // (0.28.0) replaceWithText: "\n" written as "\r\n", "\r\n" kept; an existing file replaced, no temporary
      // file left; a folder that is not there is false
      auto read = [](const QString& path) {
        QFile f(path);
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("<missing>");
      };
      QDir dir(root_);
      QVERIFY(dir.mkpath("text"));
      QString t = root_ + "/text/";
      QVERIFY(cowkit::juce::replaceWithText(QFileInfo(t + "a.json"), QString::fromUtf8("one\ntwo\r\nthree\r é")));
      QCOMPARE(read(t + "a.json"), QByteArray("one\r\ntwo\r\nthree\r \xc3\xa9"));
      QVERIFY(cowkit::juce::replaceWithText(QFileInfo(t + "a.json"), "x"));
      QCOMPARE(read(t + "a.json"), QByteArray("x"));
      QVERIFY(cowkit::juce::appendText(QFileInfo(t + "a.json"), "y\n"));
      QCOMPARE(read(t + "a.json"), QByteArray("xy\r\n"));
      QVERIFY(cowkit::juce::replaceWithText(QFileInfo(t + "empty"), ""));
      QCOMPARE(read(t + "empty"), QByteArray());
      QCOMPARE(QDir(t).entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot).size(), 2);
      QVERIFY(!cowkit::juce::replaceWithText(QFileInfo(t + "nowhere/b"), "b"));
      QVERIFY(!cowkit::juce::appendText(QFileInfo(t + "nowhere/b"), "b"));
      QVERIFY(!cowkit::juce::replaceWithText(QFileInfo(), "b"));
    }
    void childParentAndCreateDirectoryAsJuce() {
      // (0.30.0) getChildFile, getParentDirectory, isAChildOf, createDirectory, Result
      using namespace cowkit::juce;
      QFileInfo root(root_);
      // (0.36.2: the expected names with the system's separators, as JUCE's full path names have them -- '\\' on
      // Windows; the test wrote '/' and failed there)
      auto native = [](const QString& path) { return QDir::toNativeSeparators(path); };
      QCOMPARE(getFullPathName(getChildFile(root, "sub/x.vital")), native(root_ + "/sub/x.vital"));
      QCOMPARE(getFullPathName(getChildFile(root, "./sub/../b.vital")), native(root_ + "/b.vital"));   // (removeEllipsis)
      QCOMPARE(getFullPathName(getChildFile(root, "../up")), native(QFileInfo(root_).absolutePath() + "/up"));
      QCOMPARE(getFullPathName(getChildFile(root, ".")), native(root_));
#if !defined(_WIN32)
      QCOMPARE(getFullPathName(getChildFile(root, "/etc/x")), QString("/etc/x"));
      QCOMPARE(getFullPathName(getChildFile(root, "~/x")), QDir::homePath() + "/x");
      QCOMPARE(getFullPathName(getParentDirectory(QFileInfo("/x"))), QString("/"));
      QCOMPARE(getFullPathName(getParentDirectory(QFileInfo("/"))), QString("/"));
#endif
      QCOMPARE(getFullPathName(getParentDirectory(QFileInfo(root_ + "/sub/x.vital"))), native(root_ + "/sub"));

      QVERIFY(isAChildOf(QFileInfo(root_ + "/sub/deeper/y.vital"), root));
      QVERIFY(isAChildOf(QFileInfo(root_ + "/sub"), root));
      QVERIFY(!isAChildOf(root, root));
      QVERIFY(!isAChildOf(QFileInfo(root_ + "x/y"), root));
      QVERIFY(!isAChildOf(QFileInfo(root_ + "/sub"), QFileInfo()));
      // (as JUCE: ".." taken out of the full path first)
      QVERIFY(!isAChildOf(QFileInfo(root_ + "/sub/../../escape"), root));
      QVERIFY(isAChildOf(QFileInfo(root_ + "/sub/../in"), root));
      QCOMPARE(isAChildOf(QFileInfo(root_ + "/SUB/x"), QFileInfo(root_ + "/sub")), !areFileNamesCaseSensitive());

      QVERIFY(createDirectory(QFileInfo(root_ + "/made/a/b")).wasOk());
      QVERIFY(QFileInfo(root_ + "/made/a/b").isDir());
      QVERIFY(createDirectory(QFileInfo(root_ + "/made/a/b")).wasOk());
      Result over_file = createDirectory(QFileInfo(root_ + "/b.vital/inside"));
      QVERIFY(over_file.failed());
#if !defined(_WIN32)
      QCOMPARE(over_file.getErrorMessage(), QString("File exists"));   // (the parent, b.vital, is made first)
      Result exists = createDirectory(QFileInfo(root_ + "/c.txt"));
      QCOMPARE(exists.getErrorMessage(), QString("File exists"));
#endif

      QVERIFY(Result::ok().wasOk() && !Result::ok().failed() && static_cast<bool>(Result::ok()));
      QCOMPARE(Result::fail("").getErrorMessage(), QString("Unknown Error"));
      QVERIFY(Result::fail("x") == Result::fail("x") && Result::fail("x") != Result::ok());
      QVERIFY(!Result::fail("x"));
    }

    // (0.34.0) File::create, loadFileAsString, readLines
    void createAndReadLinesAsJuce() {
      QFileInfo made(root_ + "/create/deep/new.txt");
      QVERIFY(cowkit::juce::create(made).wasOk());
      QVERIFY(QFileInfo(made.absoluteFilePath()).isFile() && QFileInfo(made.absoluteFilePath()).size() == 0);
      {
        QFile file(made.absoluteFilePath());
        QVERIFY(file.open(QIODevice::WriteOnly) && file.write("kept") == 4);
      }
      QVERIFY(cowkit::juce::create(made).wasOk());   // (there already: left as it is)
      QCOMPARE(cowkit::juce::loadFileAsString(made), QString("kept"));
      QVERIFY(cowkit::juce::create(QFileInfo(root_ + "/create")).wasOk());   // (a folder exists too)
      QVERIFY(cowkit::juce::create(QFileInfo(root_ + "/create/deep/new.txt/under")).failed());
      QVERIFY(cowkit::juce::create(QFileInfo()).failed());
      QCOMPARE(cowkit::juce::loadFileAsString(QFileInfo(root_ + "/create/missing")), QString());

      {
        QFile file(made.absoluteFilePath());
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate) && file.write("1.0.7\r\n1.2\n\nlast") > 0);
      }
      QStringList lines("before");
      cowkit::juce::readLines(made, lines);
      QCOMPARE(lines, QStringList({ "before", "1.0.7", "1.2", "", "last" }));
    }
};

int runFileFunctionsTest(int argc, char** argv) {
  FileFunctionsTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "file_functions_test.moc"
