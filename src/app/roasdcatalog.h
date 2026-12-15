// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QDate>
#include <QList>
#include <QString>
#include <QUrl>
#include <optional>

namespace RoAsd
{
struct Image {
    QString version;
    QString channel;
    QDate date;
    QString filename;
    qint64 size;
    QUrl iso;
    QUrl checksum;
    QUrl signature;
    // Optional display name from the catalog ("Ro-ASD 1.0 Beta"); empty when not given.
    QString name;
};

inline const QUrl catalogUrl(QStringLiteral("https://downloads.ro-asd.org/images/catalog-v1.json"));
inline const QUrl testImageUrl(QStringLiteral("https://packages.ro-asd.org/iso/fedora/44/current.json"));

std::optional<QList<Image>> parseCatalog(const QByteArray &data);
std::optional<Image> parseTestImage(const QByteArray &data);
}
