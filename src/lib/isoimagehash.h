// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QCryptographicHash>

// Reads `size` bytes back from a device and compares their SHA-256 (hex) to `expected`.
// Reads are requested in multiples of `alignment` (needed for O_DIRECT devices); bytes past
// `size` are read but not hashed. A short, failed or oversized read fails the check.
template<typename Read, typename Progress>
bool verifyDeviceHash(qint64 size, const QByteArray &expected, char *buffer, qint64 capacity, qint64 alignment, Read read, Progress progress)
{
    if (size <= 0 || expected.size() != 64 || alignment <= 0 || capacity < alignment || capacity % alignment != 0)
        return false;

    QCryptographicHash hash(QCryptographicHash::Sha256);
    qint64 offset = 0;
    while (offset < size) {
        const qint64 remaining = size - offset;
        const qint64 requested = qMin(capacity, (remaining + alignment - 1) / alignment * alignment);
        const qint64 count = read(buffer, requested);
        if (count <= 0 || count > requested)
            return false;
        const qint64 used = qMin(count, remaining);
        hash.addData(QByteArrayView(buffer, used));
        offset += used;
        progress(offset, size);
    }
    return hash.result().toHex() == expected;
}

template<typename Read, typename Progress>
bool verifyWrittenIso(qint64 size, const QByteArray &expected, char *buffer, qint64 capacity, Read read, Progress progress)
{
    return verifyDeviceHash(size, expected, buffer, capacity, 1, read, progress);
}
