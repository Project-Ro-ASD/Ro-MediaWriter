// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QObject>

// "Controlled folder access" of Windows Security stops programs it does not know from writing to
// drives. It is off unless the user turned it on. When it is on and does not list the helper yet,
// the user is asked to allow it before the drive is erased, instead of failing halfway.
// Only the user changes that list: the app opens the page for it and never edits it.
bool windowsBlocksWriting(const QString &program);

class WritePermission : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool missing READ missing NOTIFY missingChanged)

public:
    explicit WritePermission(QObject *parent = nullptr);

    bool missing() const;

    Q_INVOKABLE void refresh();
    // Opens the list of allowed apps and copies the address of the helper for it.
    Q_INVOKABLE void openSettings();

Q_SIGNALS:
    void missingChanged();

private:
    QString m_helper;
    bool m_missing{false};
};
