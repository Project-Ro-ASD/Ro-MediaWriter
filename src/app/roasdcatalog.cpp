// SPDX-License-Identifier: GPL-2.0-or-later

#include "roasdcatalog.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSet>
#include <algorithm>

namespace RoAsd
{
namespace
{
constexpr qsizetype maxCatalogBytes = 8 * 1024 * 1024;
const QRegularExpression versionPattern(QStringLiteral("\\A[A-Za-z0-9][A-Za-z0-9._+~-]*\\z"));

bool matchesUrl(const QUrl &url, const QString &host, const QString &path)
{
    return url.isValid() && url.scheme() == "https" && url.authority() == host && !url.hasQuery() && !url.hasFragment() && url.path(QUrl::FullyEncoded) == path;
}

std::optional<Image> parseImage(const QJsonObject &row, bool test)
{
    Image image{
        row[test ? "image_id" : "version"].toString(),
        test ? QStringLiteral("testing") : row["channel"].toString(),
        {},
        row["filename"].toString(),
        row["bytes"].toInteger(-1),
        QUrl(row["iso"].toString(), QUrl::StrictMode),
        QUrl(row[test ? "checksums" : "checksum"].toString(), QUrl::StrictMode),
        QUrl(row["signature"].toString(), QUrl::StrictMode),
        {},
    };
    // The display name is optional and only shown, never used for paths: keep it short and printable.
    const QString name = row["name"].toString().simplified();
    if (!name.isEmpty() && name.size() <= 80 && std::none_of(name.cbegin(), name.cend(), [](QChar c) {
            return c.category() == QChar::Other_Control || c.category() == QChar::Other_Format;
        }))
        image.name = name;
    if (!versionPattern.match(image.version).hasMatch() || row["arch"].toString() != "x86_64" || image.size <= 0)
        return std::nullopt;

    QString host;
    QString prefix;
    if (test) {
        if (!image.version.startsWith("Ro-ASD-44-integration-") || row["fedora"].toInt() != 44)
            return std::nullopt;
        image.date = QDateTime::fromString(row["published"].toString(), Qt::ISODate).date();
        image.filename = image.version + "-x86_64.iso";
        host = "packages.ro-asd.org";
        prefix = "/iso/fedora/44/" + image.version + "/";
    } else {
        if (image.channel != "stable" && image.channel != "beta")
            return std::nullopt;
        image.date = QDate::fromString(row["date"].toString(), Qt::ISODate);
        if (image.filename != "Ro-ASD-" + image.version + "-" + image.channel + "-x86_64.iso")
            return std::nullopt;
        host = "downloads.ro-asd.org";
        prefix = "/images/" + image.channel + "/" + image.version + "/";
    }

    if (!image.date.isValid() || !matchesUrl(image.iso, host, prefix + image.filename) || !matchesUrl(image.checksum, host, prefix + "SHA256SUMS") || !matchesUrl(image.signature, host, prefix + "SHA256SUMS.asc"))
        return std::nullopt;
    return image;
}
}

std::optional<QList<Image>> parseCatalog(const QByteArray &data)
{
    if (data.size() > maxCatalogBytes)
        return std::nullopt;
    const auto catalog = QJsonDocument::fromJson(data).object();
    if (catalog["version"].toInt() != 1 || !catalog["releases"].isArray())
        return std::nullopt;

    QList<Image> images;
    QSet<QString> seen;
    for (const auto &row : catalog["releases"].toArray()) {
        const auto record = row.toObject();
        if (record["arch"].isString() && record["arch"].toString() != "x86_64")
            continue;
        auto image = parseImage(record, false);
        if (!image || seen.contains(image->iso.path()))
            return std::nullopt;
        seen.insert(image->iso.path());
        images.append(*image);
    }
    std::stable_sort(images.begin(), images.end(), [](const Image &left, const Image &right) {
        if (left.channel != right.channel)
            return left.channel == "stable";
        return left.date > right.date;
    });
    return images;
}

std::optional<Image> parseTestImage(const QByteArray &data)
{
    if (data.size() > maxCatalogBytes)
        return std::nullopt;
    const auto record = QJsonDocument::fromJson(data).object();
    if (record["version"].toInt() != 1)
        return std::nullopt;
    return parseImage(record, true);
}
}
