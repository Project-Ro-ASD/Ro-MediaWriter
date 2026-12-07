// SPDX-License-Identifier: GPL-2.0-or-later
#include "roasdcatalog.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <cstdlib>

namespace
{
void check(bool passed, const char *message)
{
    if (!passed)
        qFatal("%s", message);
}

QJsonObject release(const QString &channel, const QString &version, const QString &date)
{
    const QString filename = "Ro-ASD-" + version + "-" + channel + "-x86_64.iso";
    const QString base = "https://downloads.ro-asd.org/images/" + channel + "/" + version + "/";
    return {
        {"channel", channel},
        {"version", version},
        {"date", date},
        {"filename", filename},
        {"arch", "x86_64"},
        {"bytes", qint64(3526602752)},
        {"iso", base + filename},
        {"checksum", base + "SHA256SUMS"},
        {"signature", base + "SHA256SUMS.asc"},
    };
}

QByteArray catalog(const QJsonArray &releases)
{
    return QJsonDocument(QJsonObject{{"version", 1}, {"releases", releases}}).toJson();
}
}

int main()
{
    const auto empty = RoAsd::parseCatalog(catalog({}));
    check(empty && empty->isEmpty(), "An empty official catalog is valid");

    const auto beta = release("beta", "2.1~beta", "2026-12-07");
    const auto stable = release("stable", "2.0", "2026-12-06");
    const auto result = RoAsd::parseCatalog(catalog({beta, stable}));
    check(result && result->size() == 2, "Both official releases must appear");
    check(result->first().channel == "stable", "Stable should be recommended ahead of beta");
    check(result->first().size == 3526602752LL, "ISO size must retain 64-bit precision");

    auto foreign = stable;
    foreign["signature"] = "https://example.com/SHA256SUMS.asc";
    check(!RoAsd::parseCatalog(catalog({foreign})), "Foreign signature URL must be rejected");
    check(!RoAsd::parseCatalog(catalog({stable, stable})), "Duplicate releases must be rejected");
    check(!RoAsd::parseCatalog("not JSON"), "Malformed catalogs must be rejected");

    const auto test = RoAsd::parseTestImage(R"({
        "version": 1, "arch": "x86_64", "fedora": 44, "image_id": "Ro-ASD-44-integration-0003",
        "published": "2026-11-21T22:09:19+00:00", "bytes": 3526602752,
        "iso": "https://packages.ro-asd.org/iso/fedora/44/Ro-ASD-44-integration-0003/Ro-ASD-44-integration-0003-x86_64.iso",
        "checksums": "https://packages.ro-asd.org/iso/fedora/44/Ro-ASD-44-integration-0003/SHA256SUMS",
        "signature": "https://packages.ro-asd.org/iso/fedora/44/Ro-ASD-44-integration-0003/SHA256SUMS.asc"
    })");
    check(test && test->channel == "testing" && test->date == QDate(2026, 11, 21), "The HP test record must parse independently of official releases");
    return EXIT_SUCCESS;
}
