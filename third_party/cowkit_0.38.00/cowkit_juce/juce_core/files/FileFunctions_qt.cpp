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

#include <cowkit_juce/juce_core/files/FileFunctions_qt.h>
#include <cowkit_juce/juce_core/text/StringFunctions_qt.h>

#include <QDesktopServices>
#include <QRandomGenerator>
#include <QThread>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QStringList>
#include <QUrl>

#include <algorithm>
#include <cerrno>
#include <cstring>

#if defined(_WIN32)
  // (0.32.1: windows.h's min / max macros break std::min / std::max and numeric_limits<>::max; MSVC found it,
  // Vital 1.0.6.63 on Windows)
  #ifndef NOMINMAX
    #define NOMINMAX
  #endif
  #include <windows.h>
  #include <shlobj.h>
#else
  #include <fcntl.h>
  #include <pwd.h>
  #include <sys/stat.h>
  #include <unistd.h>
#endif

namespace cowkit::juce {

  bool areFileNamesCaseSensitive() {
#if defined(_WIN32) || defined(__APPLE__)
    return false;
#else
    return true;
#endif
  }

  namespace {
    QChar separator() {
#if defined(_WIN32)
      return QLatin1Char('\\');
#else
      return QLatin1Char('/');
#endif
    }

    // JUCE's removeEllipsis: only when the path has "./" in it; split at the separators (empty parts
    // kept), a ".." takes out itself and the part before it (even an empty one, as "//.." has; not
    // another ".."), a "." takes out itself, the first part is never looked at
    QString removeEllipsis(const QString& path) {
      if (!path.contains(QString(QLatin1Char('.')) + separator()))
        return path;

      QStringList parts = path.split(separator(), Qt::KeepEmptyParts);
      bool anything_changed = false;
      for (qsizetype i = 1; i < parts.size(); ++i) {
        if (parts[i] == QLatin1String("..") && parts[i - 1] != QLatin1String("..")) {
          anything_changed = true;
          parts.remove(i - 1, 2);
          i = std::max<qsizetype>(0, i - 2);
        }
        else if (parts[i] == QLatin1String(".")) {
          anything_changed = true;
          parts.removeAt(i--);
        }
      }
      return anything_changed ? parts.join(separator()) : path;
    }

    // JUCE's normaliseSeparators: doubled separators made single, but a UNC path keeps its two
    QString normaliseSeparators(const QString& path) {
      QString single(separator());
      QString doubled = single + single;
      QString normalised = path;
      bool unc_path = normalised.startsWith(doubled) && !normalised.mid(2).startsWith(single);
      if (unc_path)
        normalised = normalised.mid(2);
      while (normalised.contains(doubled))
        normalised.replace(doubled, single);
      return unc_path ? doubled + normalised : normalised;
    }
  }

  QString getFullPathName(const QFileInfo& file) {
    if (file.filePath().isEmpty())
      return QString();

    // (JUCE wants an absolute path and evaluates any other against the working folder; Qt's
    // absoluteFilePath does the same, without JUCE's "~" for the home folder: no Vital path has one)
    QString path = QDir::toNativeSeparators(QDir::isRelativePath(file.filePath()) ? file.absoluteFilePath()
                                                                                    : file.filePath());
    path = normaliseSeparators(removeEllipsis(path));
    // (".." can leave a path that is no longer absolute, even an empty one: JUCE then takes it from
    // the working folder)
#if defined(_WIN32)
    bool now_relative = !path.contains(QLatin1Char(':')) && !path.startsWith(separator());
#else
    bool now_relative = !path.startsWith(separator());
#endif
    if (now_relative)
      return getFullPathName(QFileInfo(QDir::currentPath() + QLatin1Char('/') + QDir::fromNativeSeparators(path)));
#if defined(_WIN32)
    // (a path from the root of no drive gets the working folder's drive, as JUCE)
    if (path.startsWith(separator()) && !path.startsWith(QString(separator()) + separator()))
      path = QDir::toNativeSeparators(QDir::currentPath()).left(2) + path;
#endif
    while (path.endsWith(separator()) && path != QString(separator()))
      path.chop(1);
    return path;
  }

  bool isSameFile(const QFileInfo& first, const QFileInfo& second) {
    QString first_path = getFullPathName(first);
    QString second_path = getFullPathName(second);
    if (areFileNamesCaseSensitive())
      return first_path == second_path;
    // (JUCE's compareIgnoreCase: each character through towupper, A-Z only in the C locale)
    return toUpperCase(first_path) == toUpperCase(second_path);
  }

  QString getFileNameWithoutExtension(const QFileInfo& file) {
    // (JUCE: on the full path, from after the last separator to the last dot if that comes later)
    QString full_path = getFullPathName(file);
    qsizetype last_slash = full_path.lastIndexOf(separator()) + 1;
    qsizetype last_dot = full_path.lastIndexOf(QLatin1Char('.'));
    if (last_dot > last_slash)
      return full_path.mid(last_slash, last_dot - last_slash);
    return full_path.mid(last_slash);
  }

  namespace {
    // JUCE's File::isAbsolutePath: a separator first (Linux and macOS also "~"; Windows also a drive
    // letter and ':')
    bool isAbsolutePath(const QString& path) {
      if (path.isEmpty())
        return false;
#if defined(_WIN32)
      return path[0] == separator() || (path.size() > 1 && path[1] == QLatin1Char(':'));
#else
      return path[0] == separator() || path[0] == QLatin1Char('~');
#endif
    }

    // JUCE's File::getChildFile (for withFileExtension's getSiblingFile): an absolute name is the file
    // itself; otherwise "./" and "../" at its start taken off (".." takes off the folder's last part,
    // doubled separators after them skipped), then the name after the folder and one separator
    QFileInfo childFileOf(const QString& folder, QString relative_path) {
      if (isAbsolutePath(relative_path)) {
#if !defined(_WIN32)
        // (JUCE's parseAbsolutePath: ".." taken out and doubled separators made one first; then "~" alone
        // or "~/..." is the home folder, "~name/..." that user's when there is one. What is left that is not
        // absolute (".." took off all of it) is taken from the working folder. "~name/..." for a user who is
        // not there stays a name JUCE keeps as it is, which no QFileInfo can hold: here it is taken from the
        // working folder too.)
        relative_path = normaliseSeparators(removeEllipsis(relative_path));
        if (relative_path == QLatin1String("~") || relative_path.startsWith(QLatin1String("~/"))) {
          relative_path = QDir::homePath() + relative_path.mid(1);
        }
        else if (relative_path.startsWith(QLatin1Char('~'))) {
          qsizetype slash = relative_path.indexOf(QLatin1Char('/'));
          QString user_name = relative_path.mid(1, slash < 0 ? -1 : slash - 1);
          if (passwd* pw = getpwnam(user_name.toUtf8().constData())) {
            QString home = QString::fromUtf8(pw->pw_dir);
            if (!home.endsWith(QLatin1Char('/')))
              home += QLatin1Char('/');
            relative_path = home + (slash < 0 ? QString() : relative_path.mid(slash + 1));
          }
        }
        else if (!relative_path.startsWith(separator())) {
          return childFileOf(QDir::currentPath(), relative_path);
        }
#endif
        return QFileInfo(getFullPathName(QFileInfo(relative_path)));
      }
#if defined(_WIN32)
      relative_path.replace(QLatin1Char('/'), QLatin1Char('\\'));
#endif
      QString path = folder;
      qsizetype r = 0;
      auto at = [&](qsizetype i) { return i < relative_path.size() ? relative_path[i] : QChar(0); };
      while (at(r) == QLatin1Char('.')) {
        qsizetype last_pos = r;
        QChar second_char = at(++r);
        if (second_char == QLatin1Char('.')) {
          QChar third_char = at(++r);
          if (third_char == separator() || third_char == QChar(0)) {
            qsizetype last_slash = path.lastIndexOf(separator());
            if (last_slash >= 0)
              path = path.left(last_slash);
            while (at(r) == separator())
              ++r;
          }
          else {
            r = last_pos;
            break;
          }
        }
        else if (second_char == separator() || second_char == QChar(0)) {
          while (at(r) == separator())
            ++r;
        }
        else {
          r = last_pos;
          break;
        }
      }
      if (!path.endsWith(separator()))
        path += separator();
      path += relative_path.mid(r);
      return QFileInfo(getFullPathName(QFileInfo(path)));
    }
  }

  QFileInfo withFileExtension(const QFileInfo& file, const QString& new_extension) {
    QString full_path = getFullPathName(file);
    if (full_path.isEmpty())
      return QFileInfo();

    // (getFileName: after the last separator)
    qsizetype last_slash = full_path.lastIndexOf(separator());
    QString file_part = full_path.mid(last_slash + 1);
    qsizetype last_dot = file_part.lastIndexOf(QLatin1Char('.'));
    if (last_dot >= 0)
      file_part = file_part.left(last_dot);
    if (!new_extension.isEmpty() && new_extension[0] != QLatin1Char('.'))
      file_part += QLatin1Char('.');

    // (getParentDirectory: up to the last separator; the root itself when that is the first character)
    QString folder = last_slash > 0 ? full_path.left(last_slash)
                                    : (last_slash == 0 ? QString(separator()) : full_path);
    return childFileOf(folder, file_part + new_extension);
  }

  namespace {
    QChar lowered(QChar c) {
      return (c >= QLatin1Char('A') && c <= QLatin1Char('Z')) ? QChar(c.unicode() + ('a' - 'A')) : c;
    }

    // JUCE's WildCardMatcher, on UTF-16 (a character past the end is 0, as JUCE's terminator)
    bool wildcardMatches(const QString& wildcard, qsizetype w, const QString& test, qsizetype t, bool ignore_case);

    bool wildcardMatchesAnywhere(const QString& wildcard, qsizetype w, const QString& test, qsizetype t,
                                 bool ignore_case) {
      for (; t < test.size(); ++t) {
        if (wildcardMatches(wildcard, w, test, t, ignore_case))
          return true;
      }
      return false;
    }

    bool wildcardMatches(const QString& wildcard, qsizetype w, const QString& test, qsizetype t, bool ignore_case) {
      for (;;) {
        QChar wc = w < wildcard.size() ? wildcard[w] : QChar(0);
        ++w;
        if (wc == QLatin1Char('*'))
          return w >= wildcard.size() || wildcardMatchesAnywhere(wildcard, w, test, t, ignore_case);

        QChar tc = t < test.size() ? test[t] : QChar(0);
        ++t;
        bool character_matches = wc == tc || (wc == QLatin1Char('?') && tc != QChar(0)) ||
                                 (ignore_case && lowered(wc) == lowered(tc));
        if (!character_matches)
          return false;
        if (wc == QChar(0))
          return true;
      }
    }

    // DirectoryIterator::parseWildcards: tokens separated by ';' or ',' (quotes keep them together),
    // trimmed, empty ones dropped
    QStringList parseWildcards(const QString& pattern) {
      QStringList tokens;
      QString token;
      QChar quote(0);
      for (QChar c : pattern) {
        if (quote != QChar(0)) {
          token += c;
          if (c == quote)
            quote = QChar(0);
        }
        else if (c == QLatin1Char('"') || c == QLatin1Char('\'')) {
          token += c;
          quote = c;
        }
        else if (c == QLatin1Char(';') || c == QLatin1Char(',')) {
          tokens.append(token);
          token.clear();
        }
        else
          token += c;
      }
      tokens.append(token);

      QStringList result;
      for (const QString& t : tokens) {
        // (String::trim: space and the controls 9 to 13)
        qsizetype start = 0;
        qsizetype end = t.size();
        auto is_white = [](QChar c) { return c == QLatin1Char(' ') || (c.unicode() >= 9 && c.unicode() <= 13); };
        while (start < end && is_white(t[start]))
          ++start;
        while (end > start && is_white(t[end - 1]))
          --end;
        if (end > start)
          result.append(t.mid(start, end - start));
      }
      return result;
    }

    bool fileMatches(const QStringList& wildcards, const QString& name) {
      for (const QString& wildcard : wildcards) {
        if (matchesWildcard(name, wildcard, !areFileNamesCaseSensitive()))
          return true;
      }
      return false;
    }

    void search(const QString& folder, int what_to_look_for, bool recursive, const QString& wildcard,
                const QStringList& wildcards, QList<QFileInfo>& results) {
      // (the system's iterator: with one pattern and no recursion it matches the pattern, ignoring case)
      bool system_matches = !(recursive || wildcards.size() > 1);
      QDirIterator entries(folder, QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot);
      while (entries.hasNext()) {
        entries.next();
        QFileInfo entry = entries.fileInfo();
        QString name = entry.fileName();
        if (name.count(QLatin1Char('.')) == name.size())
          continue;
        if (system_matches && !matchesWildcard(name, wildcard, true))
          continue;

        bool is_directory = entry.isDir();
        bool is_hidden = entry.isHidden();
        bool enter = false;
        bool matches = false;
        if (is_directory) {
          enter = recursive && ((what_to_look_for & ignoreHiddenFiles) == 0 || !is_hidden);
          matches = (what_to_look_for & findDirectories) != 0;
        }
        else
          matches = (what_to_look_for & findFiles) != 0;

        if (matches && !system_matches)
          matches = fileMatches(wildcards, name);
        if (matches && (what_to_look_for & ignoreHiddenFiles) != 0)
          matches = !is_hidden;

        if (matches)
          results.append(entry);
        if (enter)
          search(entry.filePath(), what_to_look_for, recursive, wildcard, wildcards, results);
      }
    }
  }

  bool matchesWildcard(const QString& text, const QString& wildcard, bool ignore_case) {
    return wildcardMatches(wildcard, 0, text, 0, ignore_case);
  }

  QList<QFileInfo> findChildFiles(const QFileInfo& directory, int what_to_look_for, bool search_recursively,
                                  const QString& wildcard) {
    QList<QFileInfo> results;
    if (directory.filePath().isEmpty())
      return results;
    search(QDir::cleanPath(directory.absoluteFilePath()), what_to_look_for, search_recursively, wildcard,
           parseWildcards(wildcard), results);
    return results;
  }

  int getNumberOfChildFiles(const QFileInfo& directory, int what_to_look_for, const QString& wildcard) {
    return static_cast<int>(findChildFiles(directory, what_to_look_for, false, wildcard).size());
  }

  void revealToUser(const QFileInfo& file) {
#if defined(_WIN32)
    std::wstring path = getFullPathName(file).toStdWString();
    if (PIDLIST_ABSOLUTE item_id_list = ILCreateFromPathW(path.c_str())) {
      SHOpenFolderAndSelectItems(item_id_list, 0, nullptr, 0);
      ILFree(item_id_list);
    }
#else
    // (macOS: NOT PORTED YET -- JUCE selects the file in Finder; this opens its folder)
    QFileInfo target(getFullPathName(file));
    if (target.isDir())
      QDesktopServices::openUrl(QUrl::fromLocalFile(target.absoluteFilePath()));
    else if (QFileInfo(target.absolutePath()).exists())
      QDesktopServices::openUrl(QUrl::fromLocalFile(target.absolutePath()));
#endif
  }

  bool deleteFile(const QFileInfo& file) {
    QString path = getFullPathName(file);
    QFileInfo info(path);   // (asked of the file system now)
#if defined(Q_OS_WIN)
    // (JUCE: RemoveDirectory for a folder, DeleteFile for the rest)
    if (!info.exists())
      return true;
    return info.isDir() ? QDir().rmdir(path) : QFile::remove(path);
#else
    // (JUCE: rmdir for a folder that is not a link, remove for the rest -- a link goes itself)
    if (!info.isSymbolicLink()) {
      if (!info.exists())
        return true;
      if (info.isDir())
        return QDir().rmdir(path);
    }
    return QFile::remove(path);
#endif
  }

  bool deleteRecursively(const QFileInfo& file, bool follow_symlinks) {
    bool worked = true;
    QFileInfo info(getFullPathName(file));
    if (info.isDir() && (follow_symlinks || !info.isSymbolicLink())) {
      for (const QFileInfo& child : findChildFiles(info, findFilesAndDirectories, false))
        worked = deleteRecursively(child, follow_symlinks) && worked;
    }
    return deleteFile(info) && worked;
  }

#if !defined(_WIN32)
  // (JUCE's File::copyInternal on Linux, for copyFileTo and moveFileTo)
  bool copyInternal(const QString& from, const QFileInfo& target);
#endif

  bool copyFileTo(const QFileInfo& source, const QFileInfo& target) {
    // (JUCE: *this == newFile || (exists() && newFile.deleteFile() && copyInternal (newFile)))
    if (isSameFile(source, target))
      return true;

    QString from = getFullPathName(source);
#if defined(_WIN32)
    QString to = getFullPathName(target);
    if (from.isEmpty() || GetFileAttributesW(reinterpret_cast<LPCWSTR>(from.utf16())) == INVALID_FILE_ATTRIBUTES)
      return false;
    if (!deleteFile(target))
      return false;
    return CopyFileW(reinterpret_cast<LPCWSTR>(from.utf16()), reinterpret_cast<LPCWSTR>(to.utf16()), FALSE) != 0;
#else
    QByteArray from_native = QFile::encodeName(from);
    if (from.isEmpty() || access(from_native.constData(), F_OK) != 0)
      return false;
    if (!deleteFile(target))
      return false;

    return copyInternal(from, target);
#endif
  }

#if !defined(_WIN32)
  bool copyInternal(const QString& from, const QFileInfo& target) {
    QByteArray from_native = QFile::encodeName(from);
    QByteArray to_native = QFile::encodeName(getFullPathName(target));

    // (JUCE's copyInternal: a FileInputStream -- one that did not open reads nothing --, the target
    // removed again, a FileOutputStream on it: a new file, O_RDWR | O_CREAT, 00644)
    int input = open(from_native.constData(), O_RDONLY);
    if (!deleteFile(target)) {
      if (input != -1)
        close(input);
      return false;
    }
    int output = open(to_native.constData(), O_RDWR | O_CREAT, 0644);
    if (output == -1) {
      if (input != -1)
        close(input);
      return false;
    }

    // (OutputStream::writeFromInputStream: 8192 bytes at a time until a read gives nothing; the bytes
    // read are counted)
    long long bytes_read = 0;
    bool write_failed = false;
    if (input != -1) {
      char buffer[8192];
      while (true) {
        ssize_t num = read(input, buffer, sizeof(buffer));
        if (num <= 0)
          break;
        bytes_read += num;
        ssize_t done = 0;
        while (done < num) {
          ssize_t written = write(output, buffer + done, static_cast<size_t>(num - done));
          if (written <= 0)
            break;
          done += written;
        }
        if (done < num) {
          write_failed = true;
          break;
        }
      }
      close(input);
    }
    bool closed = close(output) == 0;

    // (File::getSize: stat's size, 0 when stat fails)
    struct stat info;
    long long size = stat(from_native.constData(), &info) == 0 ? static_cast<long long>(info.st_size) : 0;
    if (!write_failed && closed && bytes_read == size)
      return true;

    deleteFile(target);
    return false;
  }
#endif

  bool hasWriteAccess(const QFileInfo& file) {
    QString path = getFullPathName(file);
#if defined(_WIN32)
    if (path.isEmpty())
      return true;
    // (folders always count as writable: Windows' read-only flag is not kept for them, JUCE says)
    DWORD attributes = GetFileAttributesW(reinterpret_cast<LPCWSTR>(path.utf16()));
    return attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0 ||
           (attributes & FILE_ATTRIBUTE_READONLY) == 0;
#else
    QByteArray native = QFile::encodeName(path);
    if (!path.isEmpty() && access(native.constData(), F_OK) == 0) {
  #if defined(__linux__)
      if (geteuid() == 0)
        return true;
  #endif
      return access(native.constData(), W_OK) == 0;
    }

    // (it does not exist, so it is no folder (stat fails): the folder above it, File::getParentDirectory --
    // the path up to its last '/', "/" for one right under the root)
    int last_slash = static_cast<int>(path.lastIndexOf(QLatin1Char('/')));
    if (last_slash < 0)
      return false;
    return hasWriteAccess(QFileInfo(last_slash == 0 ? QStringLiteral("/") : path.left(last_slash)));
#endif
  }

  namespace {
    // (File::exists: the path is not empty and is there -- following links)
    bool existsAsJuce(const QString& path) {
#if defined(_WIN32)
      return !path.isEmpty() && GetFileAttributesW(reinterpret_cast<LPCWSTR>(path.utf16())) != INVALID_FILE_ATTRIBUTES;
#else
      return !path.isEmpty() && access(QFile::encodeName(path).constData(), F_OK) == 0;
#endif
    }

    // (File::moveInternal)
    bool moveInternal(const QString& from, const QFileInfo& target) {
      QString to = getFullPathName(target);
#if defined(_WIN32)
      return MoveFileW(reinterpret_cast<LPCWSTR>(from.utf16()), reinterpret_cast<LPCWSTR>(to.utf16())) != 0;
#else
      if (rename(QFile::encodeName(from).constData(), QFile::encodeName(to).constData()) == 0)
        return true;

      if (hasWriteAccess(QFileInfo(from)) && copyInternal(from, target)) {
        if (deleteFile(QFileInfo(from)))
          return true;

        deleteFile(target);
      }
      return false;
#endif
    }

    // (OutputStream::writeText (text, false, false, "\r\n"): the UTF-8 bytes, each "\n" written as "\r\n"; a
    // "\r\n" stays as it is; a NUL ends it)
    QByteArray textBytes(const QString& text) {
      QByteArray utf8 = text.toUtf8();
      QByteArray result;
      result.reserve(utf8.size());
      for (qsizetype i = 0; i < utf8.size(); ++i) {
        char c = utf8[i];
        if (c == 0)
          break;
        if (c == '\r' && i + 1 < utf8.size() && utf8[i + 1] == '\n') {
          result.append("\r\n");
          ++i;
        }
        else if (c == '\n')
          result.append("\r\n");
        else
          result.append(c);
      }
      return result;
    }

    // (FileOutputStream: an existing file opened at its end, a new one made -- 0644 on Linux / macOS; the
    // bytes written)
    bool appendBytes(const QString& path, const QByteArray& bytes) {
#if defined(_WIN32)
      HANDLE handle = CreateFileW(reinterpret_cast<LPCWSTR>(path.utf16()), GENERIC_WRITE, FILE_SHARE_READ, nullptr,
                                  OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
      if (handle == INVALID_HANDLE_VALUE)
        return false;
      LARGE_INTEGER end;
      end.QuadPart = 0;
      bool ok = SetFilePointerEx(handle, end, nullptr, FILE_END) != 0;
      qsizetype done = 0;
      while (ok && done < bytes.size()) {
        DWORD written = 0;
        DWORD chunk = static_cast<DWORD>(std::min<qsizetype>(bytes.size() - done, 1 << 20));
        ok = WriteFile(handle, bytes.constData() + done, chunk, &written, nullptr) != 0 && written > 0;
        done += written;
      }
      ok = CloseHandle(handle) != 0 && ok;
      return ok;
#else
      QByteArray native = QFile::encodeName(path);
      int handle = access(native.constData(), F_OK) == 0 ? open(native.constData(), O_RDWR)
                                                           : open(native.constData(), O_RDWR | O_CREAT, 0644);
      if (handle == -1)
        return false;
      bool ok = lseek(handle, 0, SEEK_END) >= 0;
      qsizetype done = 0;
      while (ok && done < bytes.size()) {
        ssize_t written = write(handle, bytes.constData() + done, static_cast<size_t>(bytes.size() - done));
        ok = written > 0;
        if (ok)
          done += written;
      }
      ok = close(handle) == 0 && ok;
      return ok;
#endif
    }
  }

  bool moveFileTo(const QFileInfo& source, const QFileInfo& target) {
    QString from = getFullPathName(source);
    if (getFullPathName(target) == from)
      return true;

    if (!existsAsJuce(from))
      return false;

#if defined(__linux__)
    if (!deleteFile(target))
      return false;
#else
    if (!isSameFile(source, target) && !deleteFile(target))
      return false;
#endif

    return moveInternal(from, target);
  }

  qint64 getCreationTime(const QFileInfo& file) {
    QString path = getFullPathName(file);
#if defined(_WIN32)
    HANDLE handle = CreateFileW(reinterpret_cast<LPCWSTR>(path.utf16()), GENERIC_READ, FILE_SHARE_READ, nullptr,
                                OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    if (handle == INVALID_HANDLE_VALUE)
      return 0;
    FILETIME created, accessed, modified;
    qint64 result = 0;
    if (GetFileTime(handle, &created, &accessed, &modified)) {
      ULARGE_INTEGER value;
      value.LowPart = created.dwLowDateTime;
      value.HighPart = created.dwHighDateTime;
      result = static_cast<qint64>((value.QuadPart - 116444736000000000ULL) / 10000);
    }
    CloseHandle(handle);
    return result;
#else
    struct stat info;
    if (path.isEmpty() || stat(QFile::encodeName(path).constData(), &info) != 0)
      return 0;
  #if defined(__APPLE__)
    return static_cast<qint64>(info.st_birthtimespec.tv_sec) * 1000 + info.st_birthtimespec.tv_nsec / 1000000;
  #else
    return static_cast<qint64>(info.st_ctime) * 1000;
  #endif
#endif
  }

  QString createLegalFileName(const QString& original) {
    // (JUCE's String counts whole characters: UTF-32 here)
    static const std::u32string kIllegal = U"\"#@,;:<>*^|?\\/";
    std::u32string s;
    for (char32_t c : original.toStdU32String()) {
      if (kIllegal.find(c) == std::u32string::npos)
        s.push_back(c);
    }

    const long long kMaxLength = 128;
    long long length = static_cast<long long>(s.size());
    if (length > kMaxLength) {
      size_t found = s.rfind(U'.');
      long long last_dot = found == std::u32string::npos ? -1 : static_cast<long long>(found);
      if (last_dot > std::max(0LL, length - 12))
        s = s.substr(0, static_cast<size_t>(kMaxLength - (length - last_dot))) + s.substr(static_cast<size_t>(last_dot));
      else
        s = s.substr(0, static_cast<size_t>(kMaxLength));
    }
    return QString::fromStdU32String(s);
  }

  bool appendText(const QFileInfo& file, const QString& text) {
    QString path = getFullPathName(file);
    if (path.isEmpty())
      return false;
    return appendBytes(path, textBytes(text));
  }

  bool replaceWithText(const QFileInfo& file, const QString& text) {
    QString path = getFullPathName(file);
    if (path.isEmpty())
      return false;

    // (TemporaryFile (target, useHiddenFile): ".<name without extension>_temp<random hex><extension>" in
    // the target's folder, a number added until it is a name not taken -- getNonexistentChildFile)
    int slash = static_cast<int>(path.lastIndexOf(QDir::separator()));
    QString folder = slash < 0 ? QString() : path.left(slash);
    QString name = getFileNameWithoutExtension(file);
    QString file_name = path.mid(slash + 1);
    int dot = static_cast<int>(file_name.lastIndexOf(QLatin1Char('.')));
    QString extension = dot < 0 ? QString() : file_name.mid(dot);
    QString prefix = QStringLiteral(".") + name + QStringLiteral("_temp") +
                     QString::number(QRandomGenerator::global()->generate(), 16);
    QString temporary = folder + QDir::separator() + prefix + extension;
    for (int number = 2; existsAsJuce(temporary); ++number)
      temporary = folder + QDir::separator() + prefix + QString::number(number) + extension;

    bool written = appendBytes(temporary, textBytes(text));
    bool replaced = false;
    if (existsAsJuce(temporary)) {
      // (overwriteTargetFileWithTemporary: replaceFileIn five times, 100 ms apart)
      for (int attempt = 0; attempt < 5 && !replaced; ++attempt) {
        if (!existsAsJuce(path))
          replaced = moveFileTo(QFileInfo(temporary), file);
        else {
#if defined(_WIN32)
          replaced = ReplaceFileW(reinterpret_cast<LPCWSTR>(path.utf16()), reinterpret_cast<LPCWSTR>(temporary.utf16()),
                                  nullptr, REPLACEFILE_IGNORE_MERGE_ERRORS | 4, nullptr, nullptr) != 0;
#else
          replaced = moveInternal(temporary, file);
#endif
          if (replaced)
            deleteFile(QFileInfo(temporary));
        }
        if (!replaced)
          QThread::msleep(100);
      }
      // (~TemporaryFile: what is left of the temporary file goes)
      deleteFile(QFileInfo(temporary));
    }
    return written && replaced;
  }

  QFileInfo getChildFile(const QFileInfo& folder, const QString& relative_path) {
    return childFileOf(getFullPathName(folder), relative_path);
  }

  namespace {
    // JUCE's getPathUpToLastSlash: up to the last separator; the separator itself for one at the start;
    // the whole path when there is none
    QString pathUpToLastSlash(const QString& full_path) {
      qsizetype last_slash = full_path.lastIndexOf(separator());
      if (last_slash > 0)
        return full_path.left(last_slash);
      if (last_slash == 0)
        return QString(separator());
      return full_path;
    }

    // JUCE's compareFilenames: upper / lower case (A-Z) ignored on Windows and macOS
    bool sameFilename(const QString& first, const QString& second) {
      if (areFileNamesCaseSensitive())
        return first == second;
      return toUpperCase(first) == toUpperCase(second);
    }

    // a failure with the system's message for the last error (JUCE's getResultForErrno /
    // getResultForLastError)
    Result resultForLastError() {
#if defined(_WIN32)
      wchar_t message[1024] = {};
      FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, GetLastError(),
                     MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), message, 1024, nullptr);
      return Result::fail(QString::fromWCharArray(message));
#else
      return Result::fail(QString::fromLocal8Bit(std::strerror(errno)));
#endif
    }
  }

  QFileInfo getParentDirectory(const QFileInfo& file) {
    QString full_path = getFullPathName(file);
    if (full_path.isEmpty())
      return QFileInfo();
    return QFileInfo(pathUpToLastSlash(full_path));
  }

  bool isAChildOf(const QFileInfo& file, const QFileInfo& potential_parent) {
    QString parent_path = getFullPathName(potential_parent);
    if (parent_path.isEmpty())
      return false;

    QString our_path = pathUpToLastSlash(getFullPathName(file));
    // (recursion as JUCE's, written as a loop)
    while (true) {
      if (sameFilename(parent_path, our_path))
        return true;
      if (parent_path.size() >= our_path.size())
        return false;
      our_path = pathUpToLastSlash(our_path);
    }
  }

  Result createDirectory(const QFileInfo& folder) {
    QString full_path = getFullPathName(folder);
    if (!full_path.isEmpty() && QFileInfo(full_path).isDir())
      return Result::ok();

    QString parent_path = full_path.isEmpty() ? QString() : pathUpToLastSlash(full_path);
    if (parent_path == full_path)
      return Result::fail("Cannot create parent directory");

    Result result = createDirectory(QFileInfo(parent_path));
    if (result.wasOk()) {
      // (JUCE: the path without separators at its end)
      QString path = full_path;
      while (path.endsWith(separator()))
        path.chop(1);
#if defined(_WIN32)
      std::wstring native = path.toStdWString();
      if (!CreateDirectoryW(native.c_str(), nullptr))
        result = resultForLastError();
#else
      if (mkdir(QFile::encodeName(path).constData(), 0777) == -1)
        result = resultForLastError();
#endif
    }
    return result;
  }

  Result create(const QFileInfo& file) {
    QString full_path = getFullPathName(file);
    if (!full_path.isEmpty() && QFileInfo::exists(full_path))
      return Result::ok();

    QString parent_path = full_path.isEmpty() ? QString() : pathUpToLastSlash(full_path);
    if (parent_path == full_path)
      return Result::fail("Cannot create parent directory");

    Result result = createDirectory(QFileInfo(parent_path));
    if (result.wasOk()) {
      // (JUCE: a FileOutputStream opened on it, then closed)
#if defined(_WIN32)
      std::wstring native = full_path.toStdWString();
      HANDLE handle = CreateFileW(native.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, OPEN_ALWAYS,
                                  FILE_ATTRIBUTE_NORMAL, nullptr);
      if (handle == INVALID_HANDLE_VALUE)
        result = resultForLastError();
      else
        CloseHandle(handle);
#else
      int handle = ::open(QFile::encodeName(full_path).constData(), O_RDWR | O_CREAT, 00644);
      if (handle == -1)
        result = resultForLastError();
      else
        ::close(handle);
#endif
    }
    return result;
  }

  QString loadFileAsString(const QFileInfo& file) {
    QFile input(getFullPathName(file));
    if (!input.open(QIODevice::ReadOnly))
      return QString();
    return createStringFromData(input.readAll());
  }

  void readLines(const QFileInfo& file, QStringList& dest_lines) {
    addLines(dest_lines, loadFileAsString(file));
  }

} // namespace cowkit::juce
