// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QByteArray>
#include <QString>
#include <functional>

class QObject;
class QUrl;
class QNetworkAccessManager;

namespace RoAsd
{
inline constexpr qint64 maxMetadataBytes = 8 * 1024 * 1024;
enum class FetchResult {
    Ok,
    NotFound, // the server answered 404: nothing is published at this address
    BadAnswer, // the server answered, but not with usable data
    Unreachable, // no HTTP answer at all: no connection, unknown host name, timeout, TLS error
};
using MetadataCallback = std::function<void(const QByteArray &, FetchResult)>;
void fetchMetadata(QNetworkAccessManager &network, const QUrl &url, QObject *context, MetadataCallback callback);
// Asks only for the headers of `url`: true when its server gives any HTTP answer.
void checkReachable(QNetworkAccessManager &network, const QUrl &url, QObject *context, std::function<void(bool)> callback);
QString verifiedIsoHash(const QByteArray &checksums, const QByteArray &signature, const QString &filename);
}
