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

#include <cowkit_juce/juce_core/network/URL_qt.h>
#include <cowkit_juce/juce_core/text/StringFunctions_qt.h>

#include <cowkit_juce/juce_core/files/FileFunctions_qt.h>

#include <QByteArray>
#include <QEventLoop>
#include <QFile>
#include <QSemaphore>
#include <QTimer>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QThread>
#include <QUrl>
#include <QRegularExpression>
#include <QVariant>

#include <memory>

namespace cowkit::juce {

  namespace {
    constexpr int kNumRedirectsToFollow = 5;     // (JUCE's createInputStream default)
    constexpr int kTimeOutMs = 30000;            // (JUCE's timeout of 0: 30 seconds)
    constexpr qint64 kDownloadBufferSize = 0x8000;  // (JUCE's createFallbackDownloader)
    constexpr int kDownloadPollMs = 20;          // (how often the task's thread looks whether it should stop)

    bool isAsciiLetterOrDigit(char16_t c) {
      return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
    }

    QChar charAt(const QString& text, qsizetype index) {
      return index >= 0 && index < text.size() ? text[index] : QChar(0);
    }

    // (JUCE's String::substring (start, end): start below 0 is 0, end past the length is the length, an
    // end at or before the start gives nothing)
    QString substring(const QString& text, qsizetype start, qsizetype end) {
      if (start < 0)
        start = 0;
      if (end > text.size())
        end = text.size();
      if (end <= start)
        return QString();
      return text.mid(start, end - start);
    }

    QString substring(const QString& text, qsizetype start) {
      return substring(text, start, text.size());
    }

    // (JUCE's URLHelpers: positions in the text, found as JUCE finds them)
    qsizetype findEndOfScheme(const QString& url) {
      // (JUCE's CharacterFunctions::isLetterOrDigit for a character is the C library's iswalnum, which
      // takes letters outside ASCII too -- é, 中 --, how many depends on the system; here Qt's letters
      // and numbers, a character at a time, a surrogate pair as one)
      qsizetype i = 0;
      for (;;) {
        QChar c = charAt(url, i);
        if (c == u'+' || c == u'-' || c == u'.') {
          ++i;
          continue;
        }
        if (c.isHighSurrogate() && charAt(url, i + 1).isLowSurrogate()) {
          if (!QChar::isLetterOrNumber(QChar::surrogateToUcs4(c, charAt(url, i + 1))))
            break;
          i += 2;
          continue;
        }
        if (c.unicode() == 0 || !c.isLetterOrNumber())
          break;
        ++i;
      }

      return substring(url, i).startsWith(QStringLiteral("://")) ? i + 1 : 0;
    }

    qsizetype findStartOfNetLocation(const QString& url) {
      qsizetype start = findEndOfScheme(url);
      while (charAt(url, start) == u'/')
        ++start;
      return start;
    }

    qsizetype findStartOfPath(const QString& url) {
      return url.indexOf(u'/', findStartOfNetLocation(url)) + 1;
    }

    void concatenatePaths(QString& path, const QString& suffix) {
      if (!path.endsWith(u'/'))
        path += u'/';

      if (suffix.startsWith(u'/'))
        path += substring(suffix, 1);
      else
        path += suffix;
    }

    int hexDigitValue(char c) {
      if (c >= '0' && c <= '9')
        return c - '0';
      if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
      if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
      return -1;
    }
  } // namespace

  URL::URL(const QString& url) : url_(url) {
    init();
  }

  void URL::init() {
    qsizetype i = url_.indexOf(u'?');
    if (i < 0)
      return;

    do {
      qsizetype next_amp = url_.indexOf(u'&', i + 1);
      qsizetype equals_pos = url_.indexOf(u'=', i + 1);

      if (next_amp < 0) {
        addParameter(removeEscapeChars(equals_pos < 0 ? substring(url_, i + 1) : substring(url_, i + 1, equals_pos)),
                     equals_pos < 0 ? QString() : removeEscapeChars(substring(url_, equals_pos + 1)));
      }
      else if (next_amp > 0 && equals_pos < next_amp) {
        addParameter(removeEscapeChars(equals_pos < 0 ? substring(url_, i + 1, next_amp)
                                                      : substring(url_, i + 1, equals_pos)),
                     equals_pos < 0 ? QString() : removeEscapeChars(substring(url_, equals_pos + 1, next_amp)));
      }

      i = next_amp;
    }
    while (i >= 0);

    url_ = url_.left(url_.indexOf(u'?'));
  }

  void URL::addParameter(const QString& name, const QString& value) {
    parameter_names_.append(name);
    parameter_values_.append(value);
  }

  QString URL::getQueryString() const {
    if (parameter_names_.isEmpty())
      return QString();

    // (JUCE's getMangledParameters)
    QString parameters;
    for (qsizetype i = 0; i < parameter_names_.size(); ++i) {
      if (i > 0)
        parameters += u'&';

      parameters += addEscapeChars(parameter_names_[i], true);
      if (!parameter_values_[i].isEmpty())
        parameters += u'=' + addEscapeChars(parameter_values_[i], true);
    }

    return u'?' + parameters;
  }

  QString URL::toString(bool include_get_parameters) const {
    if (include_get_parameters)
      return url_ + getQueryString();
    return url_;
  }

  QString URL::getScheme() const {
    return substring(url_, 0, findEndOfScheme(url_) - 1);
  }

  bool URL::isLocalFile() const {
    return getScheme() == QStringLiteral("file");
  }

  URL URL::withNewSubPath(const QString& new_path) const {
    URL result(*this);

    qsizetype start_of_path = findStartOfPath(url_);
    if (start_of_path > 0)
      result.url_ = substring(url_, 0, start_of_path);

    concatenatePaths(result.url_, new_path);
    return result;
  }

  QString URL::addEscapeChars(const QString& text, bool is_parameter, bool round_brackets_are_legal) {
    QByteArray legal_chars = is_parameter ? QByteArray("_-.~") : QByteArray(",$_-.*!'");
    if (round_brackets_are_legal)
      legal_chars += "()";

    static const char kHexDigits[] = "0123456789ABCDEF";
    QByteArray utf8 = text.toUtf8();
    QByteArray escaped;
    escaped.reserve(utf8.size());
    for (char c : utf8) {
      if (isAsciiLetterOrDigit(static_cast<unsigned char>(c)) || (c != 0 && legal_chars.contains(c)))
        escaped.append(c);
      else {
        unsigned char byte = static_cast<unsigned char>(c);
        escaped.append('%');
        escaped.append(kHexDigits[byte >> 4]);
        escaped.append(kHexDigits[byte & 15]);
      }
    }

    return fromUTF8(escaped);
  }

  QString URL::removeEscapeChars(const QString& text) {
    QString result = text;
    result.replace(u'+', u' ');

    if (!result.contains(u'%'))
      return result;

    QByteArray utf8 = result.toUtf8();
    for (qsizetype i = 0; i < utf8.size(); ++i) {
      if (utf8[i] == '%') {
        int digit1 = hexDigitValue(i + 1 < utf8.size() ? utf8[i + 1] : 0);
        int digit2 = hexDigitValue(i + 2 < utf8.size() ? utf8[i + 2] : 0);

        if (digit1 >= 0 && digit2 >= 0) {
          utf8[i] = static_cast<char>((digit1 << 4) + digit2);
          utf8.remove(i + 1, 2);
        }
      }
    }

    return fromUTF8(utf8);
  }

  QString URL::readEntireTextStream() const {
    if (isLocalFile())
      return QString();

    QString address = toString(true);
    QByteArray body;
    bool connected = false;

    // (JUCE blocks the calling thread until the stream is read: the request runs on a thread of its own,
    // with its own event loop, and the caller waits for it)
    std::unique_ptr<QThread> thread(QThread::create([&address, &body, &connected]() {
      QNetworkAccessManager manager;
      int levels_of_redirection = 0;

      for (;;) {
        QNetworkRequest request(QUrl(address, QUrl::TolerantMode));
        request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
        request.setTransferTimeout(kTimeOutMs);

        std::unique_ptr<QNetworkReply> reply(manager.get(request));
        QEventLoop loop;
        QObject::connect(reply.get(), &QNetworkReply::finished, &loop, &QEventLoop::quit);
        if (!reply->isFinished())
          loop.exec();

        // (no HTTP answer: JUCE's connect fails, nothing to read)
        QVariant status_attribute = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute);
        if (!status_attribute.isValid())
          return;

        int status = status_attribute.toInt();
        if (status == 0)
          return;

        QString location = trim(QString::fromUtf8(reply->rawHeader("Location")));
        if (++levels_of_redirection <= kNumRedirectsToFollow && status >= 300 && status < 400
            && !location.isEmpty() && location != address) {
          if (!(location.startsWith(QStringLiteral("http://"), Qt::CaseInsensitive)
                || location.startsWith(QStringLiteral("https://"), Qt::CaseInsensitive)
                || location.startsWith(QStringLiteral("ftp://"), Qt::CaseInsensitive))) {
            if (location.startsWith(u'/'))
              location = URL(address).withNewSubPath(location).toString(true);
            else
              location = address + u'/' + location;
          }

          address = location;
          continue;
        }

        body = reply->readAll();
        connected = true;
        return;
      }
    }));

    thread->start();
    thread->wait();

    if (!connected)
      return QString();
    return createStringFromData(body);
  }

  URL::DownloadTask::~DownloadTask() {
    // (JUCE: signalThreadShouldExit, stream->cancel, waitForThreadToExit (-1))
    should_exit_ = true;
    if (thread_) {
      thread_->wait();
      thread_.reset();
    }
  }

  std::unique_ptr<URL::DownloadTask> URL::downloadToFile(const QFileInfo& target, const QString& extra_headers,
                                                         DownloadTask::Listener* listener) const {
    // (JUCE: targetFileToUse.deleteFile (); createOutputStream -- none, no task)
    deleteFile(target);
    auto file = std::make_shared<QFile>(target.absoluteFilePath());
    if (!file->open(QIODevice::WriteOnly))
      return nullptr;

    std::unique_ptr<DownloadTask> task(new DownloadTask());
    task->target_ = target;
    DownloadTask* raw_task = task.get();

    // (the extra headers: "Name: value" lines)
    QList<QPair<QByteArray, QByteArray>> headers;
    const QStringList header_lines = extra_headers.split(QRegularExpression(QStringLiteral("[\\r\\n]+")),
                                                         Qt::SkipEmptyParts);
    for (const QString& line : header_lines) {
      qsizetype colon = line.indexOf(u':');
      if (colon > 0)
        headers.append({ line.left(colon).trimmed().toUtf8(), line.mid(colon + 1).trimmed().toUtf8() });
    }

    QString address = isLocalFile() ? QString() : toString(true);
    auto connected = std::make_shared<std::atomic<bool>>(false);
    auto ready = std::make_shared<QSemaphore>(0);

    task->thread_.reset(QThread::create([address, headers, file, listener, raw_task, connected, ready]() {
      QNetworkAccessManager manager;
      QString current = address;
      int levels_of_redirection = 0;
      std::unique_ptr<QNetworkReply> reply;

      // connect: the headers of the answer, redirections followed (as readEntireTextStream)
      for (;;) {
        if (current.isEmpty()) {
          ready->release();
          return;
        }
        QNetworkRequest request(QUrl(current, QUrl::TolerantMode));
        request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
        request.setTransferTimeout(kTimeOutMs);
        for (const auto& header : headers)
          request.setRawHeader(header.first, header.second);

        reply.reset(manager.get(request));
        if (!reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).isValid() && !reply->isFinished()) {
          QEventLoop loop;
          QObject::connect(reply.get(), &QNetworkReply::metaDataChanged, &loop, &QEventLoop::quit);
          QObject::connect(reply.get(), &QNetworkReply::finished, &loop, &QEventLoop::quit);
          loop.exec();
        }

        QVariant status_attribute = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute);
        if (!status_attribute.isValid() || status_attribute.toInt() == 0) {
          ready->release();
          return;
        }

        int status = status_attribute.toInt();
        QString location = trim(QString::fromUtf8(reply->rawHeader("Location")));
        if (++levels_of_redirection <= kNumRedirectsToFollow && status >= 300 && status < 400
            && !location.isEmpty() && location != current) {
          if (!(location.startsWith(QStringLiteral("http://"), Qt::CaseInsensitive)
                || location.startsWith(QStringLiteral("https://"), Qt::CaseInsensitive)
                || location.startsWith(QStringLiteral("ftp://"), Qt::CaseInsensitive))) {
            if (location.startsWith(u'/'))
              location = URL(current).withNewSubPath(location).toString(true);
            else
              location = current + u'/' + location;
          }

          reply->abort();
          current = location;
          continue;
        }

        raw_task->http_code_ = status;
        QVariant length_header = reply->header(QNetworkRequest::ContentLengthHeader);
        raw_task->content_length_ = length_header.isValid() ? length_header.toLongLong() : -1;
        break;
      }

      *connected = true;
      ready->release();

      // JUCE's FallbackDownloadTask::run, a read at a time: progress before each read; a read of 32 KB or
      // what is left of a known length, waiting until that much has come or the body has ended; 0 bytes read
      // at the end of the body (or asked for) ends it
      qint64 length = raw_task->content_length_;
      qint64 downloaded = 0;
      bool exhausted = false;
      bool progress_called = false;
      bool write_error = false;

      auto step = [&]() {
        for (;;) {
          if (exhausted || raw_task->should_exit_)
            return true;

          if (!progress_called) {
            if (listener)
              listener->progress(raw_task, downloaded, length);
            progress_called = true;
          }

          qint64 wanted = length < 0 ? kDownloadBufferSize : std::min(kDownloadBufferSize, length - downloaded);
          qint64 available = reply->bytesAvailable();
          qint64 actual = 0;
          if (wanted <= 0)
            exhausted = true;   // (recv of 0 bytes gives 0: the stream is finished)
          else if (available >= wanted)
            actual = wanted;
          else if (reply->isFinished()) {
            actual = available;
            if (actual == 0)
              exhausted = true;
          }
          else
            return false;

          QByteArray bytes = reply->read(actual);
          if (file->write(bytes) != bytes.size()) {
            write_error = true;
            return true;
          }

          downloaded += bytes.size();
          raw_task->downloaded_ = downloaded;
          progress_called = false;
          if (downloaded == length)
            return true;
        }
      };

      QEventLoop loop;
      QObject::connect(reply.get(), &QNetworkReply::readyRead, &loop, &QEventLoop::quit);
      QObject::connect(reply.get(), &QNetworkReply::finished, &loop, &QEventLoop::quit);
      QTimer poll;
      QObject::connect(&poll, &QTimer::timeout, &loop, &QEventLoop::quit);
      poll.start(kDownloadPollMs);
      while (!step())
        loop.exec();
      poll.stop();

      if (raw_task->should_exit_)
        reply->abort();
      file->close();

      bool error = write_error || raw_task->should_exit_ || (length > 0 && downloaded < length);
      raw_task->error_ = error;
      raw_task->finished_ = true;
      if (listener && !raw_task->should_exit_)
        listener->finished(raw_task, !error);
    }));

    task->thread_->setObjectName(QStringLiteral("DownloadTask thread"));
    task->thread_->start();
    ready->acquire();

    if (!*connected) {
      task->thread_->wait();
      task->thread_.reset();
      return nullptr;
    }
    return task;
  }

} // namespace cowkit::juce
