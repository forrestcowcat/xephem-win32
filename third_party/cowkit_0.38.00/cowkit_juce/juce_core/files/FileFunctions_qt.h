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

// JUCE File's functions QFileInfo / QDir have no match for (CowKit 0.17.0, requested by Forrest Cowcat:
// the Vital port needs them in more than one file). A JUCE File is a full path; here it is a QFileInfo.
//
//   getFullPathName(file)       File::getFullPathName, the path made as JUCE makes it when a File is
//                               made: the platform's separators, "." and ".." taken out JUCE's way (its
//                               own rules: a ".." also takes out the empty part "//" leaves, a "."
//                               or ".." at the very end stays), doubled separators made single (a UNC
//                               path keeps its two), no separator at the end; "" for an empty QFileInfo
//                               (JUCE's File()). A relative path, also one that ".." made relative, is
//                               taken from the working folder.
//   isSameFile(a, b)            File::operator==: the two full path names compared, ignoring upper /
//                               lower case (A-Z only, as JUCE in the C locale) on Windows and macOS,
//                               exactly on Linux -- the paths, not what they point to
//   getFileNameWithoutExtension File::getFileNameWithoutExtension: the last part of the full path up to
//                               its last dot (a name that starts with its only dot, such as ".hidden",
//                               is kept whole)
//   withFileExtension(file, ext) File::withFileExtension (0.20.0): the file name with what follows its
//                               last dot replaced by the new extension (a dot put in front of it
//                               unless it starts with one or is empty; a name without a dot gets it
//                               added; a name that starts with its only dot, such as ".hidden",
//                               becomes only the extension -- JUCE's getFileName, unlike
//                               getFileNameWithoutExtension), in the same folder (getSiblingFile: the
//                               folder's getChildFile, "./" and "../" at the start of the new name
//                               taken JUCE's way); an empty QFileInfo for an empty one
//   findChildFiles(...)         File::findChildFiles, in the order JUCE's DirectoryIterator gives: the
//                               folder's entries as the system lists them, names made only of dots
//                               skipped, hidden ones included unless ignoreHiddenFiles is given; with
//                               search_recursively a folder is entered as soon as it is met (after the
//                               folder itself, if folders are looked for). Several patterns are
//                               separated by ';' or ','. Patterns know '*' and '?' only. As JUCE: with one
//                               pattern and no recursion the system matches it, ignoring case (Linux
//                               and macOS fnmatch FNM_CASEFOLD, Windows FindFirstFile); otherwise JUCE
//                               matches each name itself, ignoring case except on Linux. (fnmatch's
//                               [...] and \ are not supported: no Vital pattern has them.)
//   getNumberOfChildFiles(...)  File::getNumberOfChildFiles: findChildFiles without recursion, counted
//   revealToUser(file)          File::revealToUser: Windows: Explorer opened on the file's folder with
//                               the file selected (SHOpenFolderAndSelectItems, as JUCE); Linux: the
//                               folder itself, or the file's folder, opened (as JUCE's startAsProcess:
//                               the desktop's file manager). macOS: NOT PORTED YET (JUCE selects the
//                               file in Finder); the folder is opened as on Linux.

#include <cowkit_juce/juce_core/misc/Result_qt.h>

#include <QtGlobal>
#include <QFileInfo>
#include <QList>
#include <QString>
#include <QStringList>

namespace cowkit::juce {

  // File::TypesOfFileToFind
  enum TypesOfFileToFind {
    findDirectories = 1,
    findFiles = 2,
    findFilesAndDirectories = 3,
    ignoreHiddenFiles = 4
  };

  bool areFileNamesCaseSensitive();
  QString getFullPathName(const QFileInfo& file);
  bool isSameFile(const QFileInfo& first, const QFileInfo& second);
  QString getFileNameWithoutExtension(const QFileInfo& file);
  QFileInfo withFileExtension(const QFileInfo& file, const QString& new_extension);
  QList<QFileInfo> findChildFiles(const QFileInfo& directory, int what_to_look_for, bool search_recursively,
                                  const QString& wildcard = QStringLiteral("*"));
  int getNumberOfChildFiles(const QFileInfo& directory, int what_to_look_for,
                            const QString& wildcard = QStringLiteral("*"));
  void revealToUser(const QFileInfo& file);
  // File::deleteFile (0.18.0): true if it is gone. A missing file counts as deleted; a folder is
  // removed only when empty; a link is removed itself (Windows: a link to a folder as a folder).
  bool deleteFile(const QFileInfo& file);
  // File::deleteRecursively (0.18.0): a folder's contents (hidden ones too) first, then the folder; a
  // link to a folder is not followed unless follow_symlinks. True if everything went.
  bool deleteRecursively(const QFileInfo& file, bool follow_symlinks = false);
  // File::copyFileTo (0.27.0): true at once if the two are the same file (isSameFile); otherwise the
  // source has to exist and the target is removed first (deleteFile: a missing one counts as removed, a
  // folder only when empty), then copied. As JUCE: Windows CopyFile (attributes and times copied with
  // it); Linux the bytes read and written into a new file opened 0644 (before the umask), the copy
  // counted good when the bytes read are the source's size, otherwise the new file removed again (a
  // folder as the source: the target removed, nothing copied, false). One difference: JUCE does not
  // look at what writing returned (a full disk gives a short copy and true); here a failed write fails
  // the copy, and the short file is removed. macOS: NOT PORTED YET (JUCE uses NSFileManager, which also
  // copies folders); done as on Linux.
  bool copyFileTo(const QFileInfo& source, const QFileInfo& target);
  // File::hasWriteAccess (0.27.0). Windows: true unless the file exists, is not a folder and is
  // read-only (an empty path: true). Linux / macOS: for something that exists, write permission
  // (access W_OK; on Linux always true for root, as JUCE); for something that does not, its folder's
  // answer (up the path until something exists); an empty path: false.
  bool hasWriteAccess(const QFileInfo& file);
  // File::moveFileTo (0.28.0): true at once if the two full paths are the same; otherwise the source has
  // to exist, the target is removed first (deleteFile; on Windows and macOS not when the two are the same
  // file but for upper / lower case, so that such a rename works), then moved: Windows MoveFile; Linux /
  // macOS rename, and when that fails (another drive) a copy as copyFileTo's and the source removed (the
  // copy removed again if the source cannot be).
  bool moveFileTo(const QFileInfo& source, const QFileInfo& target);
  // File::getCreationTime (0.28.0), in milliseconds since 1970 (JUCE's Time), 0 when it cannot be read.
  // As JUCE: Windows the file's creation time (GetFileTime); macOS its birth time; Linux the time of its
  // last status change (stat's st_ctime -- Linux keeps no creation time there), in whole seconds.
  qint64 getCreationTime(const QFileInfo& file);
  // File::createLegalFileName (0.28.0): " # @ , ; : < > * ^ | ? \ / taken out; a name over 128 characters
  // (counted as JUCE counts them: whole characters, not UTF-16 units) cut to 128, keeping an extension of
  // under 12 characters at its end.
  QString createLegalFileName(const QString& original);
  // File::replaceWithText / appendText (0.28.0), with JUCE's defaults (UTF-8, no byte order mark, "\n" written
  // as "\r\n" -- a "\r\n" already there stays one). appendText adds to the end (a new file is made 0644 on
  // Linux / macOS). replaceWithText writes a hidden file beside the target (".name_temp<hex>.ext") and then
  // puts it in the target's place (Linux / macOS rename -- the target gets the new file's mode; Windows
  // ReplaceFile, which keeps the target's attributes), trying five times 100 ms apart; false when the
  // file could not be written or put there (the folder must exist). One difference: JUCE's buffered
  // stream does not report a failed write; here it fails the call.
  bool appendText(const QFileInfo& file, const QString& text);
  bool replaceWithText(const QFileInfo& file, const QString& text);

  // File::getChildFile (0.30.0): an absolute name (Linux / macOS also one starting "~": "~/..." the home
  // folder, "~name/..." that user's home folder when there is one) is that file; otherwise "./" and "../"
  // at its start taken off JUCE's way (".." takes off the folder's last part), then the rest put after
  // the folder (Windows: '/' made '\\'), the full path made as getFullPathName makes it (".." in it taken
  // out). (withFileExtension's sibling file used it inside since 0.20.0.)
  QFileInfo getChildFile(const QFileInfo& folder, const QString& relative_path);
  // File::getParentDirectory (0.30.0): the full path up to its last separator (the root for a file at the
  // root; a path without a separator is its own parent)
  QFileInfo getParentDirectory(const QFileInfo& file);
  // File::isAChildOf (0.30.0): the folder is somewhere up the path (the paths compared, upper / lower case
  // ignored on Windows and macOS; nothing is a child of an empty path)
  bool isAChildOf(const QFileInfo& file, const QFileInfo& potential_parent);
  // File::createDirectory (0.30.0): ok if it is a folder already; otherwise its parent made first (failing
  // with "Cannot create parent directory" at a path that is its own parent), then this one (Linux /
  // macOS mkdir 0777 before the umask, Windows CreateDirectory), a failure with the system's message for
  // the error (strerror / FormatMessage).
  Result createDirectory(const QFileInfo& folder);

  // File::create (0.34.0): ok if it exists already (a file or a folder); otherwise its folder made
  // (createDirectory, "Cannot create parent directory" at a path that is its own parent) and the file made
  // empty (Linux / macOS open O_RDWR | O_CREAT 0644 before the umask, Windows CreateFile OPEN_ALWAYS), a
  // failure with the system's message.
  Result create(const QFileInfo& file);

  // File::loadFileAsString (0.34.0): the whole file through createStringFromData; nothing for a file that
  // cannot be read
  QString loadFileAsString(const QFileInfo& file);

  // File::readLines (0.34.0): loadFileAsString through addLines (StringFunctions_qt.h)
  void readLines(const QFileInfo& file, QStringList& dest_lines);

  // String::matchesWildcard (for findChildFiles; '*' and '?', upper / lower case A-Z ignored if asked)
  bool matchesWildcard(const QString& text, const QString& wildcard, bool ignore_case);

} // namespace cowkit::juce
