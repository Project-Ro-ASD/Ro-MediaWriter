// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QCryptographicHash>

template<typename Read, typename Progress>
bool verifyWrittenIso(qint64 size, const QByteArray &expected, char *buffer, qint64 capacity, Read read, Progress progress)
{
    if (size <= 0 || expected.size() != 64 || capacity <= 0)
        return false;

    QCryptographicHash hash(QCryptographicHash::Sha256);
    qint64 offset = 0;
    while (offset < size) {
        const qint64 requested = qMin(capacity, size - offset);
        const qint64 count = read(buffer, requested);
        if (count <= 0 || count > requested)
            return false;
        hash.addData(QByteArrayView(buffer, count));
        offset += count;
        progress(offset, size);
    }
    return hash.result().toHex() == expected;
}
