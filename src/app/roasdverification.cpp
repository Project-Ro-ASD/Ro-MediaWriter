// SPDX-License-Identifier: GPL-2.0-or-later
#include "roasdverification.h"

#include <QCoreApplication>
#include <QFile>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QProcess>
#include <QRegularExpression>
#include <QTemporaryDir>

namespace RoAsd
{
void fetchMetadata(QNetworkAccessManager &network, const QUrl &url, QObject *context, MetadataCallback callback)
{
    QNetworkRequest request(url);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    request.setTransferTimeout(15000);
    auto *reply = network.get(request);
    reply->setReadBufferSize(maxMetadataBytes + 1);
    QObject::connect(reply, &QNetworkReply::readyRead, reply, [reply] {
        if (reply->bytesAvailable() > maxMetadataBytes)
            reply->abort();
    });
    QObject::connect(reply, &QNetworkReply::finished, reply, &QObject::deleteLater);
    QObject::connect(reply, &QNetworkReply::finished, context, [reply, callback = std::move(callback)] {
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (status == 0)
            callback({}, FetchResult::Unreachable);
        else if (status == 404)
            callback({}, FetchResult::NotFound);
        else if (reply->error() != QNetworkReply::NoError || status != 200 || reply->bytesAvailable() > maxMetadataBytes)
            callback({}, FetchResult::BadAnswer);
        else
            callback(reply->readAll(), FetchResult::Ok);
    });
}

void checkReachable(QNetworkAccessManager &network, const QUrl &url, QObject *context, std::function<void(bool)> callback)
{
    QNetworkRequest request(url);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    request.setTransferTimeout(5000);
    auto *reply = network.head(request);
    QObject::connect(reply, &QNetworkReply::finished, reply, &QObject::deleteLater);
    QObject::connect(reply, &QNetworkReply::finished, context, [reply, callback = std::move(callback)] {
        callback(reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() != 0);
    });
}

QString verifiedIsoHash(const QByteArray &checksums, const QByteArray &signature, const QString &filename)
{
    if (checksums.isEmpty() || checksums.size() > maxMetadataBytes || signature.isEmpty() || signature.size() > 64 * 1024)
        return {};

    QTemporaryDir workspace;
    QFile key(":/ro-asd/metadata.gpg");
    if (!workspace.isValid() || !key.open(QIODevice::ReadOnly))
        return {};
    const auto write = [&workspace](const QString &name, const QByteArray &data) {
        QFile file(workspace.filePath(name));
        return file.open(QIODevice::WriteOnly) && file.write(data) == data.size() && file.flush();
    };
    if (!write("metadata.gpg", key.readAll()) || !write("SHA256SUMS", checksums) || !write("SHA256SUMS.asc", signature))
        return {};

#ifdef Q_OS_WIN
    QString verifier = QCoreApplication::applicationDirPath() + "/gpgv.exe";
    if (!QFile::exists(verifier)) {
        for (const auto &root : {qEnvironmentVariable("ProgramFiles(x86)"), qEnvironmentVariable("ProgramFiles")}) {
            const QString candidate = root + "/GnuPG/bin/gpgv.exe";
            if (!root.isEmpty() && QFile::exists(candidate)) {
                verifier = candidate;
                break;
            }
        }
    }
#else
    const QString verifier = "/usr/bin/gpgv";
#endif
    QProcess process;
    process.start(verifier, {"--homedir", workspace.path(), "--keyring", workspace.filePath("metadata.gpg"), "--status-fd", "1", workspace.filePath("SHA256SUMS.asc"), workspace.filePath("SHA256SUMS")});
    if (!process.waitForFinished(5000) || process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0)
        return {};

    const QByteArray signer = "[GNUPG:] VALIDSIG 1715DDA529B9ADB46D47CB389A62B8F9026E75E5 ";
    bool validSigner = false;
    for (const auto &line : process.readAllStandardOutput().split('\n'))
        validSigner |= line.startsWith(signer);
    if (!validSigner)
        return {};

    const QRegularExpression record("\\A([a-fA-F0-9]{64})  " + QRegularExpression::escape(filename) + "\\z");
    QString hash;
    for (const auto &line : checksums.split('\n')) {
        const auto match = record.match(QString::fromUtf8(line));
        if (!match.hasMatch())
            continue;
        if (!hash.isEmpty())
            return {};
        hash = match.captured(1).toLower();
    }
    return hash;
}
}
