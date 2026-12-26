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

// URLTest (CowKit 0.25.0): JUCE's URL -- the parameters taken off and put back, the escapes, the sub
// path, and readEntireTextStream against a small HTTP server on a thread of its own (the read blocks
// the test's thread, as JUCE's blocks its caller). (The comparison with JUCE 6.0.5 itself is TESTS.md
// D12 and D13.)

#include "cowkit_juce/juce_core/network/URL_qt.h"

#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QMutex>
#include <QObject>
#include <QTemporaryDir>
#include <QSemaphore>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTest>
#include <QThread>
#include <QUrl>

#include <memory>

namespace {
  // A server that answers by the request's path:
  //   /ok            200 "hello"
  //   /missing       404 "not here"
  //   /r/<n>...      302 to /r/<n-1> while n > 0 (JUCE puts the address's parameters after it), then 200
  //                  with the request's target as its body
  //   /echo...       200, the request's target as its body
  //   /away          302 to "other" (not absolute, no "/": JUCE puts it after the address and a "/")
  //   /same          302 to its own full address
  //   /big/<n>       (0.34.0) 200, n bytes (byte i is i % 251), with its Content-Length
  //   /nolen/<n>     (0.34.0) the same with no Content-Length (the body ends when the connection closes)
  //   /short/<n>     (0.34.0) Content-Length n, but only n / 2 bytes sent before the connection closes
  class SmallServer : public QObject {
    public:
      void start(QSemaphore* ready) {
        server_ = new QTcpServer(this);
        server_->listen(QHostAddress::LocalHost, 0);
        port_ = server_->serverPort();
        QObject::connect(server_, &QTcpServer::newConnection, this, [this]() {
          while (QTcpSocket* socket = server_->nextPendingConnection()) {
            QObject::connect(socket, &QTcpSocket::readyRead, socket, [this, socket]() { answer(socket); });
            QObject::connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
          }
        });
        ready->release();
      }

      quint16 port() const { return port_; }

    private:
      void answer(QTcpSocket* socket) {
        request_ += socket->readAll();
        if (!request_.contains("\r\n\r\n"))
          return;

        QByteArray line = request_.left(request_.indexOf("\r\n"));
        request_.clear();
        QByteArray target = line.split(' ').value(1);
        QByteArray path = target;

        int status = 200;
        QByteArray location;
        QByteArray body;
        if (path == "/ok")
          body = "hello";
        else if (path == "/missing") {
          status = 404;
          body = "not here";
        }
        else if (path.startsWith("/r/")) {
          QByteArray rest = path.mid(3);
          int digits = 0;
          while (digits < rest.size() && rest[digits] >= '0' && rest[digits] <= '9')
            ++digits;
          int n = rest.left(digits).toInt();
          if (n > 0) {
            status = 302;
            location = "/r/" + QByteArray::number(n - 1);
            body = "moved " + QByteArray::number(n);
          }
          else
            body = target;
        }
        else if (path == "/away") {
          status = 302;
          location = "other";
        }
        else if (path == "/same") {
          status = 302;
          location = "http://127.0.0.1:" + QByteArray::number(port_) + "/same";
          body = "same";
        }
        else if (path.startsWith("/big/") || path.startsWith("/nolen/") || path.startsWith("/short/")) {
          int n = path.mid(path.lastIndexOf('/') + 1).toInt();
          QByteArray bytes(n, '\0');
          for (int i = 0; i < n; ++i)
            bytes[i] = static_cast<char>(i % 251);
          QByteArray head = "HTTP/1.1 200 OK\r\n";
          if (!path.startsWith("/nolen/"))
            head += "Content-Length: " + QByteArray::number(n) + "\r\n";
          head += "Connection: close\r\n\r\n";
          socket->write(head + (path.startsWith("/short/") ? bytes.left(n / 2) : bytes));
          socket->disconnectFromHost();
          return;
        }
        else
          body = target;

        QByteArray reason = status == 200 ? "OK" : status == 404 ? "Not Found" : "Found";
        QByteArray reply = "HTTP/1.1 " + QByteArray::number(status) + " " + reason + "\r\n";
        if (!location.isEmpty())
          reply += "Location: " + location + "\r\n";
        reply += "Content-Length: " + QByteArray::number(body.size()) + "\r\nConnection: close\r\n\r\n" + body;
        socket->write(reply);
        socket->disconnectFromHost();
      }

      QTcpServer* server_ = nullptr;
      quint16 port_ = 0;
      QByteArray request_;
  };
} // namespace

class URLTest : public QObject {
  Q_OBJECT

  private slots:
    void initTestCase() {
      thread_ = std::make_unique<QThread>();
      server_ = new SmallServer();
      server_->moveToThread(thread_.get());
      thread_->start();
      QSemaphore ready;
      QMetaObject::invokeMethod(server_, [this, &ready]() { server_->start(&ready); });
      ready.acquire();
      base_ = QStringLiteral("http://127.0.0.1:") + QString::number(server_->port());
    }

    void cleanupTestCase() {
      QMetaObject::invokeMethod(server_, [this]() { delete server_; }, Qt::BlockingQueuedConnection);
      thread_->quit();
      thread_->wait();
    }

    void parametersTakenOffAndPutBack() {
      cowkit::juce::URL url(QStringLiteral("http://a.b/c?x=1&y=hello%20world&z"));
      QCOMPARE(url.toString(false), QStringLiteral("http://a.b/c"));
      QCOMPARE(url.getParameterNames(), QStringList({ "x", "y", "z" }));
      QCOMPARE(url.getParameterValues(), QStringList({ "1", "hello world", "" }));
      QCOMPARE(url.toString(true), QStringLiteral("http://a.b/c?x=1&y=hello%20world&z"));
      // ("+" is a space when taken off; it goes back as %20)
      QCOMPARE(cowkit::juce::URL(QStringLiteral("http://a/?q=a+b")).toString(true), QStringLiteral("http://a/?q=a%20b"));
    }

    void parameterWithoutEqualsBeforeOneWithIsDropped() {
      // (JUCE's quirk: "a" has no "=", and the next "=" is after the next "&")
      cowkit::juce::URL url(QStringLiteral("http://a/?a&b=c"));
      QCOMPARE(url.getParameterNames(), QStringList({ "b" }));
      QCOMPARE(url.toString(true), QStringLiteral("http://a/?b=c"));
    }

    void escapes() {
      QCOMPARE(cowkit::juce::URL::addEscapeChars(QStringLiteral("a b(c)~"), true), QStringLiteral("a%20b(c)~"));
      QCOMPARE(cowkit::juce::URL::addEscapeChars(QStringLiteral("a b(c)"), true, false), QStringLiteral("a%20b%28c%29"));
      QCOMPARE(cowkit::juce::URL::addEscapeChars(QStringLiteral("$*!'~"), false), QStringLiteral("$*!'%7E"));
      QCOMPARE(cowkit::juce::URL::addEscapeChars(QString::fromUtf8("é"), true), QStringLiteral("%C3%A9"));
      // (for a parameter with round brackets: Qt's toPercentEncoding, as Vital's port uses it)
      QString text = QString::fromUtf8("Hi there + (é) /?&=");
      QCOMPARE(cowkit::juce::URL::addEscapeChars(text, true),
               QString::fromLatin1(QUrl::toPercentEncoding(text, "()")));

      QCOMPARE(cowkit::juce::URL::removeEscapeChars(QStringLiteral("a+b%20c%zz%4")), QStringLiteral("a b c%zz%4"));
      QCOMPARE(cowkit::juce::URL::removeEscapeChars(QStringLiteral("%C3%A9")), QString::fromUtf8("é"));
      // (a "%25" makes a "%" that is not read again)
      QCOMPARE(cowkit::juce::URL::removeEscapeChars(QStringLiteral("%2541")), QStringLiteral("%41"));
    }

    void schemeAndSubPath() {
      QCOMPARE(cowkit::juce::URL(QStringLiteral("https://a.b/c")).getScheme(), QStringLiteral("https"));
      QCOMPARE(cowkit::juce::URL(QStringLiteral("a.b/c")).getScheme(), QString());
      QVERIFY(cowkit::juce::URL(QStringLiteral("file:///tmp/x")).isLocalFile());
      QCOMPARE(cowkit::juce::URL(QStringLiteral("http://a.b/c/d?x=1")).withNewSubPath("/e").toString(true),
               QStringLiteral("http://a.b/e?x=1"));
      QCOMPARE(cowkit::juce::URL(QStringLiteral("http://a.b")).withNewSubPath("e").toString(false),
               QStringLiteral("http://a.b/e"));
    }

    void readsTheBody() {
      QCOMPARE(cowkit::juce::URL(base_ + "/ok").readEntireTextStream(), QStringLiteral("hello"));
      // (any status: a 404 page is its text too)
      QCOMPARE(cowkit::juce::URL(base_ + "/missing").readEntireTextStream(), QStringLiteral("not here"));
      // (the parameters go out as toString (true) gives them)
      QCOMPARE(cowkit::juce::URL(base_ + "/echo?t=a+b&u=%41").readEntireTextStream(),
               QStringLiteral("/echo?t=a%20b&u=A"));
    }

    void followsFiveRedirections() {
      // (a "/path" Location keeps the address's parameters, put after it)
      QCOMPARE(cowkit::juce::URL(base_ + "/r/5?k=v").readEntireTextStream(), QStringLiteral("/r/0?k=v"));
      // (the sixth is not followed: the 3xx answer's own body)
      QCOMPARE(cowkit::juce::URL(base_ + "/r/6").readEntireTextStream(), QStringLiteral("moved 1"));
      // (a Location that is the address itself is not followed)
      QCOMPARE(cowkit::juce::URL(base_ + "/same").readEntireTextStream(), QStringLiteral("same"));
      // (not absolute and no "/": after the address and a "/")
      QCOMPARE(cowkit::juce::URL(base_ + "/away").readEntireTextStream(), QStringLiteral("/away/other"));
    }

    void nothingToRead() {
      QTcpServer closed;
      closed.listen(QHostAddress::LocalHost, 0);
      quint16 port = closed.serverPort();
      closed.close();
      QCOMPARE(cowkit::juce::URL("http://127.0.0.1:" + QString::number(port) + "/x").readEntireTextStream(), QString());
      QCOMPARE(cowkit::juce::URL(QStringLiteral("hello&language=en-US&idToken=")).readEntireTextStream(), QString());
      QCOMPARE(cowkit::juce::URL(QStringLiteral("file:///etc/hostname")).readEntireTextStream(), QString());
    }

    // (0.34.0) downloadToFile, as JUCE's fallback downloader: a progress call before each 32 KB read (or what is
    // left of a known length), finished on the task's thread; the status does not count, a short body does
    void downloads() {
      struct Recorder : cowkit::juce::URL::DownloadTask::Listener {
        QMutex mutex;
        QList<qint64> steps;
        qint64 total = -2;
        int finishes = 0;
        bool success = false;
        bool on_other_thread = false;
        QSemaphore done;
        void progress(cowkit::juce::URL::DownloadTask*, qint64 downloaded, qint64 total_length) override {
          QMutexLocker lock(&mutex);
          steps.append(downloaded);
          total = total_length;
        }
        void finished(cowkit::juce::URL::DownloadTask*, bool succeeded) override {
          {
            QMutexLocker lock(&mutex);
            ++finishes;
            success = succeeded;
            on_other_thread = QThread::currentThread() != qApp->thread();
          }
          done.release();
        }
      };
      QTemporaryDir folder;
      QFileInfo target(folder.filePath("out.bin"));
      auto expected = [](int n) {
        QByteArray bytes(n, '\0');
        for (int i = 0; i < n; ++i)
          bytes[i] = static_cast<char>(i % 251);
        return bytes;
      };
      auto fileBytes = [&target]() {
        QFile file(target.absoluteFilePath());
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray("(none)");
      };

      {
        Recorder recorder;
        auto task = cowkit::juce::URL(base_ + "/big/100000").downloadToFile(target, QString(), &recorder);
        QVERIFY(task != nullptr);
        QVERIFY(recorder.done.tryAcquire(1, 10000));
        QCOMPARE(recorder.steps, QList<qint64>({ 0, 32768, 65536, 98304 }));
        QCOMPARE(recorder.total, 100000);
        QVERIFY(recorder.success && recorder.finishes == 1 && recorder.on_other_thread);
        QVERIFY(task->isFinished() && !task->hadError() && task->statusCode() == 200 &&
                task->getTotalLength() == 100000 && task->getLengthDownloaded() == 100000);
        QCOMPARE(fileBytes(), expected(100000));
      }
      {
        // (no length: reads until a read gives nothing, one progress call more)
        Recorder recorder;
        auto task = cowkit::juce::URL(base_ + "/nolen/70000").downloadToFile(target, QString(), &recorder);
        QVERIFY(task != nullptr && recorder.done.tryAcquire(1, 10000));
        QCOMPARE(recorder.steps, QList<qint64>({ 0, 32768, 65536, 70000 }));
        QVERIFY(recorder.total == -1 && recorder.success);
        QCOMPARE(fileBytes(), expected(70000));
      }
      {
        // (a known length not reached: not successful; what came is written)
        Recorder recorder;
        auto task = cowkit::juce::URL(base_ + "/short/80000").downloadToFile(target, QString(), &recorder);
        QVERIFY(task != nullptr && recorder.done.tryAcquire(1, 10000));
        QVERIFY(!recorder.success && task->hadError());
        QCOMPARE(fileBytes(), expected(80000).left(40000));
      }
      {
        // (a 404 page is downloaded; redirections followed)
        Recorder recorder;
        auto task = cowkit::juce::URL(base_ + "/missing").downloadToFile(target, QString(), &recorder);
        QVERIFY(task != nullptr && recorder.done.tryAcquire(1, 10000));
        QVERIFY(recorder.success && task->statusCode() == 404);
        QCOMPARE(fileBytes(), QByteArray("not here"));
        Recorder moved;
        auto redirected = cowkit::juce::URL(base_ + "/r/2").downloadToFile(target, QString(), &moved);
        QVERIFY(redirected != nullptr && moved.done.tryAcquire(1, 10000));
        QCOMPARE(fileBytes(), QByteArray("/r/0"));
      }
      {
        // (nothing to read: no task, no call; the target deleted and made again, empty)
        QFile old(target.absoluteFilePath());
        QVERIFY(old.open(QIODevice::WriteOnly) && old.write("old") == 3);
        old.close();
        Recorder recorder;
        QVERIFY(cowkit::juce::URL(QStringLiteral("")).downloadToFile(target, QString(), &recorder) == nullptr);
        QVERIFY(recorder.steps.isEmpty() && recorder.finishes == 0);
        QVERIFY(QFileInfo::exists(target.absoluteFilePath()));
        QCOMPARE(fileBytes(), QByteArray());
      }
    }

  private:
    std::unique_ptr<QThread> thread_;
    SmallServer* server_ = nullptr;
    QString base_;
};

int runURLTest(int argc, char** argv) {
  URLTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "url_test.moc"
