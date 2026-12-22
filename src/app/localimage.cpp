// SPDX-License-Identifier: GPL-2.0-or-later
#include "localimage.h"

#include <QFile>

LocalImage LocalImage::read(const QString &path)
{
    LocalImage image;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return image;
    const QByteArray start = file.read(512);
    // ISO 9660: the volume descriptors begin at 32 KiB, the label is at byte 40 of the first one.
    if (!file.seek(32768))
        return image;
    const QByteArray volume = file.read(2048);
    if (volume.size() < 72 || volume.mid(1, 5) != "CD001")
        return image; // compressed or not a disc image: nothing is known about it
    image.roAsd = volume.mid(40, 32).startsWith("Ro-ASD");
    image.startsFromUsb = start.endsWith(QByteArrayLiteral("\x55\xaa"));
    return image;
}
