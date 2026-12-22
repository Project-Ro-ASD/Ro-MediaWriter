// SPDX-License-Identifier: GPL-2.0-or-later
#include "localimage.h"

#include <QFile>
#include <QTemporaryDir>

namespace
{
QByteArray disc(const QByteArray &label, bool bootRecord)
{
    QByteArray data(40000, '\0');
    if (bootRecord)
        data.replace(510, 2, QByteArrayLiteral("\x55\xaa"));
    data.replace(32768,
                 6,
                 QByteArrayLiteral("\x01"
                                   "CD001"));
    data.replace(32768 + 40, 32, label.leftJustified(32, ' '));
    return data;
}
}

int main()
{
    const QTemporaryDir dir;
    const auto check = [&](const QByteArray &data, bool roAsd, bool startsFromUsb, const char *what) {
        QFile file(dir.filePath("image.iso"));
        if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size())
            qFatal("Cannot write the test file");
        file.close();
        const LocalImage image = LocalImage::read(file.fileName());
        if (image.roAsd != roAsd || image.startsFromUsb != startsFromUsb)
            qFatal("%s: Ro-ASD %d, starts from USB %d", what, image.roAsd, image.startsFromUsb);
    };
    check(disc("Ro-ASD-44", true), true, true, "Ro-ASD");
    check(disc("Fedora-KDE-Live-44", true), false, true, "another distribution");
    check(disc("CCCOMA_X64FRE_EN-US_DV9", false), false, false, "Windows");
    check(QByteArray(40000, 'x'), false, true, "a raw or compressed image");
    check("short", false, true, "a short file");
    check({}, false, true, "an empty file");
    if (const LocalImage missing = LocalImage::read(dir.filePath("missing.iso")); missing.roAsd || !missing.startsFromUsb)
        qFatal("a missing file");
}
