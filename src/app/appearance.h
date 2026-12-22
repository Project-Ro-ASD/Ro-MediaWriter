// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QObject>

// The application draws all of its controls itself (src/app/qml/Look.qml has the colours). From the
// desktop it takes whether that is light or dark and whether things may move.
// RO_MEDIAWRITER_THEME=light|dark overrides the first one, for testing.
class Appearance : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool dark READ dark NOTIFY changed)
    // False when the desktop's animations are turned off.
    Q_PROPERTY(bool animated READ animated NOTIFY changed)

public:
    explicit Appearance(QObject *parent = nullptr);

    bool dark() const;
    bool animated() const;

Q_SIGNALS:
    void changed();
};
