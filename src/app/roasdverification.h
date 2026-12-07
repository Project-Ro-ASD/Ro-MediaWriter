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
using MetadataCallback = std::function<void(const QByteArray &)>;
void fetchMetadata(QNetworkAccessManager &network, const QUrl &url, QObject *context, MetadataCallback callback);
QString verifiedIsoHash(const QByteArray &checksums, const QByteArray &signature, const QString &filename);
}
