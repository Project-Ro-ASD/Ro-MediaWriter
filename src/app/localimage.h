// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QString>

// What the beginning of an image file from the user's computer tells about it.
struct LocalImage {
    // Its disc label says that it is a Ro-ASD image.
    bool roAsd = false;
    // False for a disc image without a boot record: it starts from a DVD, but not from a USB drive it
    // is copied to. The installation images of Windows are like that.
    bool startsFromUsb = true;
    // An installation image of Windows: a disc from Microsoft that a computer can start from.
    bool windows = false;

    static LocalImage read(const QString &path);
};
