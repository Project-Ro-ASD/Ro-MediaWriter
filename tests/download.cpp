// SPDX-License-Identifier: GPL-2.0-or-later
// A download must survive lost connections: it goes on behind the last byte it has, and the
// resulting file and checksum are those of an undisturbed download.
#include "downloadmanager.h"

#include <QApplication>
#include <QCryptographicHash>
#include <QEventLoop>
#include <QNetworkProxyFactory>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>

namespace
{
struct Receiver : public DownloadReceiver {
    QEventLoop loop;
    QString path;
    QString hash;
    QString error;
    int interruptions{0};
    bool interrupted{false};
    void onFileDownloaded(const QString &file, const QString &sha) override
    {
        path = file;
        hash = sha;
        loop.quit();
    }
    void onDownloadError(const QString &message) override
    {
        error = message;
        loop.quit();
    }
    void onDownloadInterrupted(bool lost) override
    {
        interrupted = lost;
        interruptions += lost;
    }
};

// Serves `data` with Range support, but closes the first `drops` connections after `piece` bytes.
struct Server : public QTcpServer {
    QByteArray data;
    int drops{0};
    qsizetype piece{0};
    QList<qint64> offsets;
    Server(const QByteArray &d, int n, qsizetype p)
        : data(d)
        , drops(n)
        , piece(p)
    {
        if (!listen(QHostAddress::LocalHost))
            qFatal("Cannot listen on localhost");
        connect(this, &QTcpServer::newConnection, this, [this] {
            auto *socket = nextPendingConnection();
            connect(socket, &QTcpSocket::readyRead, socket, [this, socket] {
                const QString request = QString::fromLatin1(socket->readAll());
                const auto range = QRegularExpression("range: bytes=(\\d+)-", QRegularExpression::CaseInsensitiveOption).match(request);
                const qint64 offset = range.hasMatch() ? range.captured(1).toLongLong() : 0;
                offsets << offset;
                const QByteArray rest = data.mid(offset);
                QByteArray head = offset ? QByteArray("HTTP/1.1 206 Partial Content\r\nContent-Range: bytes ") + QByteArray::number(offset) + "-" + QByteArray::number(data.size() - 1) + "/" + QByteArray::number(data.size()) + "\r\n"
                                         : QByteArray("HTTP/1.1 200 OK\r\n");
                head += "Content-Length: " + QByteArray::number(rest.size()) + "\r\nConnection: close\r\n\r\n";
                socket->write(head + (drops > 0 ? rest.left(piece) : rest));
                --drops;
                socket->disconnectFromHost();
            });
        });
    }
};

void check(bool passed, const char *message)
{
    if (!passed)
        qFatal("%s", message);
}
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QNetworkProxyFactory::setUseSystemConfiguration(false);
    Download::retryDelays = {0.02, 0.02, 0.02};

    QByteArray data(5 * 1024 * 1024, Qt::Uninitialized);
    for (char &byte : data)
        byte = char(QRandomGenerator::global()->generate());
    const QString expected = QString::fromLatin1(QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex());
    QTemporaryDir folder;

    {
        // more breaks than attempts: arriving data gives new attempts
        Server server(data, 5, 700 * 1024);
        Receiver receiver;
        DownloadManager::instance()->downloadFile(&receiver, QUrl(QStringLiteral("http://127.0.0.1:%1/a.iso").arg(server.serverPort())), folder.path());
        receiver.loop.exec();
        check(receiver.error.isEmpty(), "Lost connections must not end the download");
        check(receiver.hash == expected, "The checksum must cover every byte exactly once");
        // Qt repeats some requests itself, so not every break is seen here.
        check(receiver.interruptions > 0 && !receiver.interrupted, "A break must be reported, and its end");
        check(server.offsets.last() > 0, "A new connection must go on where the last one ended");
        QFile file(receiver.path);
        check(file.open(QIODevice::ReadOnly) && file.readAll() == data, "The file must be identical");
    }
    {
        // a server that never answers
        Server server(data, 1000, 0);
        const quint16 port = server.serverPort();
        server.close();
        Receiver receiver;
        DownloadManager::instance()->downloadFile(&receiver, QUrl(QStringLiteral("http://127.0.0.1:%1/b.iso").arg(port)), folder.path());
        receiver.loop.exec();
        check(!receiver.error.isEmpty() && receiver.interruptions == 3, "The download must fail once all attempts are used up");
    }
    return 0;
}
