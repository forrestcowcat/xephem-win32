/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_juce: things JUCE has and Qt does not, written from scratch. Class and function names
 * follow JUCE (Raw Material Software) so that ported code keeps its call sites; no JUCE code is used.
 * This file (_qt) needs Qt's own types and networking: Qt 6 (Core, Network).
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

// JUCE's URL (0.25.0): the parts a port uses to build an address and read what is there as text.
// Qt's QUrl is a parser that checks and rewrites addresses; JUCE keeps the text as it is, takes the
// parameters after "?" off into names and values, and puts them back together when the address is
// used. Code that builds an address the way JUCE does and reads it gets the same request here.
//
//   URL(text)                 JUCE's URL (String): the text, its parameters ("?a=b&c=d") taken off and
//                             kept (decoded with removeEscapeChars). JUCE's quirk kept: a parameter
//                             without "=" that comes before one with "=" ("?a&b=c") is dropped.
//   toString(with_params)     the text, and with_params: "?" and the parameters again (each name and
//                             value through addEscapeChars (.., true); "=value" only when there is one)
//   getScheme / isLocalFile   what comes before "://" (letters, digits, "+-."); "file". (JUCE asks the
//                             C library, iswalnum, whether a character outside ASCII is a letter or a
//                             digit -- its answer depends on the system; here it is Qt's.)
//   withNewSubPath(path)      the address up to its path, then path (one "/" between)
//   addEscapeChars(text, is_parameter, round_brackets)
//                             each UTF-8 byte that is not a letter / digit (ASCII) or one of the legal
//                             characters ("_-.~" for a parameter, ",$_-.*!'" otherwise, and "()"
//                             unless round_brackets is false) as %XX (capitals). For a parameter, with
//                             round brackets, this is QUrl::toPercentEncoding (text, "()").
//   removeEscapeChars(text)   "+" to a space, then every %XX (both hex digits) to its byte; the bytes
//                             read as UTF-8 as JUCE reads them (fromUTF8)
//   readEntireTextStream()    JUCE's readEntireTextStream (false): a GET of toString (true), waited for
//                             (the calling thread is blocked as JUCE's is: the request runs on a thread
//                             of its own, nothing of the caller's runs meanwhile); the body as text
//                             (createStringFromData), whatever the status (a 404 page is its text too);
//                             nothing to read (no connection, no such host, no answer within 30 seconds,
//                             not an address Qt can fetch) -> an empty string. Redirections (3xx with a
//                             Location) are followed as JUCE follows them, at most 5: an address that is
//                             not absolute (http://, https://, ftp://) is "/path" -> withNewSubPath (path)
//                             of the address before, with its parameters; anything else -> address + "/"
//                             + location; a Location that is the same address is not followed; after
//                             the fifth, the 3xx answer's own body.
//                             Differences, known: JUCE's Linux code reads http only (https: nothing);
//                             here https too, as JUCE on Windows / Mac. Characters an address may not
//                             hold (a space, "{", non-ASCII) go out %-encoded here (QUrl), as they are
//                             in JUCE. Request headers are Qt's (another User-Agent). Proxies are Qt's
//                             (JUCE's Linux code takes the http_proxy variable). A "file:" address is
//                             not read here (JUCE reads the file): an empty string. JUCE's POST
//                             (readEntireTextStream (true)) is not here. A 204 or 304 answer has no
//                             body for Qt (HTTP says it has none); JUCE's Linux reader reads one if the
//                             server sends it anyway. Qt now and then sends a GET a second time when a
//                             server closes the connection right after answering (JUCE does not); the
//                             answer read is the same.
//   downloadToFile(target, extra_headers, listener)
//                             (0.34.0) JUCE's URL::downloadToFile (its fallback downloader, which Windows and
//                             Linux use): the target deleted, then opened for writing (it stays, empty, when
//                             the address cannot be read); the request sent and its answer's headers waited
//                             for (the calling thread blocked, as JUCE's connect blocks it), redirections
//                             followed as readEntireTextStream follows them; no answer -> null, and the
//                             listener is never called. Otherwise a DownloadTask, whose thread reads the
//                             body as JUCE's does: before each read listener->progress (task, bytes so far,
//                             the Content-Length or -1); reads of 32 KB (0x8000), or what is left of a
//                             known length; at the end of the body, or when a known length is reached, the
//                             file closed and listener->finished (task, success) -- success false when a
//                             known length was not reached or the task is being deleted (then finished is
//                             not called). The answer's status does not count: a 404 page is a successful
//                             download of that page, as in JUCE. Both calls come on the task's thread, as
//                             JUCE's. Deleting the task stops the download and waits for its thread.
//                             extra_headers: "Name: value" lines.
//                             Differences, known: JUCE's Linux reader stops each read at the end of an
//                             HTTP chunk ("Transfer-Encoding: chunked"), and its Windows reader returns
//                             what has come so far: their progress steps differ from each other and from
//                             these (whole 32 KB reads); the bytes written and the result are the same. A
//                             server that stops sending: JUCE's reader goes on waiting, 30 seconds at a
//                             time, calling progress again each time; here Qt gives up after 30 seconds
//                             and the download ends there (short of a known length: not successful).
//                             JUCE's POST download is not here. https, proxies, headers, file: as above.

#include <QFileInfo>
#include <QString>
#include <QStringList>

#include <atomic>
#include <memory>

QT_FORWARD_DECLARE_CLASS(QThread)

namespace cowkit::juce {

  class URL {
    public:
      // JUCE's URL::DownloadTask (0.34.0): see downloadToFile above
      class DownloadTask {
        public:
          class Listener {
            public:
              virtual ~Listener() = default;
              virtual void finished(DownloadTask* task, bool success) = 0;
              virtual void progress(DownloadTask* task, qint64 bytes_downloaded, qint64 total_length) {
                (void)task;
                (void)bytes_downloaded;
                (void)total_length;
              }
          };

          ~DownloadTask();

          qint64 getTotalLength() const { return content_length_; }
          qint64 getLengthDownloaded() const { return downloaded_; }
          QFileInfo getTargetLocation() const { return target_; }
          int statusCode() const { return http_code_; }
          bool isFinished() const { return finished_; }
          bool hadError() const { return error_; }

          DownloadTask(const DownloadTask&) = delete;
          DownloadTask& operator=(const DownloadTask&) = delete;

        private:
          friend class URL;
          DownloadTask() = default;

          QFileInfo target_;
          std::atomic<qint64> content_length_ { -1 };
          std::atomic<qint64> downloaded_ { 0 };
          std::atomic<int> http_code_ { 0 };
          std::atomic<bool> finished_ { false };
          std::atomic<bool> error_ { false };
          std::atomic<bool> should_exit_ { false };
          std::unique_ptr<QThread> thread_;
      };

      URL() = default;
      explicit URL(const QString& url);

      QString toString(bool include_get_parameters) const;
      QString getScheme() const;
      bool isLocalFile() const;
      URL withNewSubPath(const QString& new_path) const;

      const QStringList& getParameterNames() const { return parameter_names_; }
      const QStringList& getParameterValues() const { return parameter_values_; }

      QString readEntireTextStream() const;
      std::unique_ptr<DownloadTask> downloadToFile(const QFileInfo& target, const QString& extra_headers = QString(),
                                                   DownloadTask::Listener* listener = nullptr) const;

      static QString addEscapeChars(const QString& text, bool is_parameter, bool round_brackets_are_legal = true);
      static QString removeEscapeChars(const QString& text);

    private:
      void init();
      void addParameter(const QString& name, const QString& value);
      QString getQueryString() const;

      QString url_;
      QStringList parameter_names_;
      QStringList parameter_values_;
  };

} // namespace cowkit::juce
