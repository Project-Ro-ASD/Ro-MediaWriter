// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <libwindisk/windisk.h>

#include <QString>

// Returns why `index` must not be written to, or an empty string when it is still the
// USB drive the user confirmed (same serial number and size). Disk numbers are reused by
// Windows when drives come and go, so this runs right before the drive is touched.
inline QString targetMismatch(WinDiskManagement *diskManagement, quint32 index, const QString &serial, quint64 size)
{
    if (!diskManagement->getUSBDeviceList().contains(index))
        return QStringLiteral("disk %1 is not a USB drive").arg(index);
    const auto disk = diskManagement->getDiskDriveInformation(index);
    if (!disk)
        return QStringLiteral("disk %1 is gone").arg(index);
    if (disk->serialNumber() != serial || disk->size() != size || size == 0)
        return QStringLiteral("disk %1 identity changed: serial '%2' size %3, expected serial '%4' size %5")
            .arg(index)
            .arg(disk->serialNumber())
            .arg(disk->size())
            .arg(serial)
            .arg(size);
    return QString();
}
