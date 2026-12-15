// SPDX-License-Identifier: GPL-2.0-or-later
#include "roasdverification.h"
#include "isoimagehash.h"

#include <QBuffer>
#include <QCoreApplication>
#include <QFile>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    if (argc != 2)
        return 1;

    const QByteArray image("example ISO bytes");
    QBuffer device;
    device.setData(image + "previous USB contents");
    if (!device.open(QIODevice::ReadOnly))
        return 1;
    const auto read = [&device](char *data, qint64 size) {
        return device.read(data, size);
    };
    const auto progress = [](qint64, qint64) {};
    char buffer[8];
    const auto digest = QCryptographicHash::hash(image, QCryptographicHash::Sha256).toHex();
    if (!verifyWrittenIso(image.size(), digest, buffer, sizeof(buffer), read, progress) || device.pos() != image.size())
        qFatal("Read-back must verify exactly the image length");
    if (!device.seek(0) || verifyWrittenIso(image.size() - 1, digest, buffer, sizeof(buffer), read, progress))
        qFatal("A shorter image must fail read-back verification");
    if (!device.seek(0) || verifyWrittenIso(device.size() + 1, digest, buffer, sizeof(buffer), read, progress))
        qFatal("An unexpected end of data must fail verification");

    // O_DIRECT devices: reads are rounded up to the alignment, only the image bytes are hashed
    const auto aligned = [&device](char *data, qint64 size) {
        return size % 4 == 0 ? device.read(data, size) : -1;
    };
    if (!device.seek(0) || !verifyDeviceHash(image.size(), digest, buffer, sizeof(buffer), 4, aligned, progress))
        qFatal("Aligned read-back must verify an image whose size is not a multiple of the alignment");
    if (!device.seek(0) || verifyDeviceHash(image.size(), digest, buffer, 6, 4, aligned, progress))
        qFatal("A buffer that is not a multiple of the alignment must be rejected");
    QByteArray changed = image + "previous USB contents";
    changed[3] = 'X';
    QBuffer damaged(&changed);
    if (!damaged.open(QIODevice::ReadOnly)
        || verifyDeviceHash(image.size(), digest, buffer, sizeof(buffer), 4, [&damaged](char *data, qint64 size) {
               return damaged.read(data, size);
           }, progress))
        qFatal("A changed byte on the drive must fail verification");

    const QString directory = QString::fromLocal8Bit(argv[1]);
    QFile checksums(directory + "/SHA256SUMS");
    QFile signature(directory + "/SHA256SUMS.asc");
    if (!checksums.open(QIODevice::ReadOnly) || !signature.open(QIODevice::ReadOnly))
        return 1;
    auto checksumData = checksums.readAll();
    const auto signatureData = signature.readAll();
    const QString filename = QStringLiteral("Ro-ASD-44-integration-0003-x86_64.iso");
    if (RoAsd::verifiedIsoHash(checksumData, signatureData, filename) != "6967e61c834db8d28b344bafcd63b2d9454911f200f9ed9ff2c369442795aaea")
        qFatal("The archived production signature must verify");
    if (!RoAsd::verifiedIsoHash(checksumData, signatureData, "another.iso").isEmpty())
        qFatal("A valid signature must not authorize files outside its manifest");
    checksumData[0] = '0';
    if (!RoAsd::verifiedIsoHash(checksumData, signatureData, filename).isEmpty())
        qFatal("A modified manifest must not authorize any ISO");
    return 0;
}
