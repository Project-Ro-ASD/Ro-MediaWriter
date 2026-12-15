/*
 * Fedora Media Writer
 * Copyright (C) 2024 Jan Grulich <jgrulich@redhat.com>
 * Copyright (C) 2016 Martin Bříza <mbriza@redhat.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 */

#include "job.h"

#include <QDBusArgument>
#include <QDBusInterface>
#include <QtDBus>

Q_DECLARE_METATYPE(Properties)
Q_DECLARE_METATYPE(InterfacesAndProperties)
Q_DECLARE_METATYPE(DBusIntrospection)

Job::Job(const QString &where, const QString &serial, quint64 size)
    : Job(QString(), where, serial, size)
{
}

Job::Job(const QString &what, const QString &where, const QString &serial, quint64 size)
    : what(what)
    , where(where)
    , expectedSerial(serial)
    , expectedSize(size)
{
    qDBusRegisterMetaType<Properties>();
    qDBusRegisterMetaType<InterfacesAndProperties>();
    qDBusRegisterMetaType<DBusIntrospection>();
}

bool Job::verifyTarget()
{
    const auto refuse = [this](const QString &reason) {
        err << tr("The selected drive changed or is not a removable drive. Select the drive again.") << "\n";
        err << reason << "\n";
        err.flush();
        qApp->exit(2);
        return false;
    };

    if (!where.startsWith("/org/freedesktop/UDisks2/block_devices/"))
        return refuse("not a UDisks block device: " + where);

    QDBusInterface device("org.freedesktop.UDisks2", where, "org.freedesktop.UDisks2.Block", QDBusConnection::systemBus());
    const QString drivePath = qvariant_cast<QDBusObjectPath>(device.property("Drive")).path();
    if (!device.isValid() || drivePath.isEmpty() || drivePath == "/")
        return refuse("no drive behind " + where);

    QDBusInterface drive("org.freedesktop.UDisks2", drivePath, "org.freedesktop.UDisks2.Drive", QDBusConnection::systemBus());
    const bool removable = drive.property("Removable").toBool() || drive.property("ConnectionBus").toString().toLower() == "usb";
    const QString serial = drive.property("Serial").toString();
    const quint64 size = drive.property("Size").toULongLong();
    if (!removable || drive.property("Optical").toBool())
        return refuse("drive is not removable: " + drivePath);
    if (serial != expectedSerial || size != expectedSize || size == 0)
        return refuse(QString("drive identity changed: serial '%1' size %2, expected serial '%3' size %4").arg(serial).arg(size).arg(expectedSerial).arg(expectedSize));

    // Never touch a drive that carries a mounted system path, even if it is on USB.
    static const QStringList systemMounts{"/", "/boot", "/boot/efi", "/efi", "/home", "/usr", "/var", "/etc", "/opt", "/srv", "/root", "/sysroot"};
    QDBusInterface manager("org.freedesktop.UDisks2", "/org/freedesktop/UDisks2", "org.freedesktop.DBus.ObjectManager", QDBusConnection::systemBus());
    QDBusMessage message = manager.call("GetManagedObjects");
    if (message.arguments().length() != 1)
        return refuse("UDisks did not list its objects: " + message.errorMessage());
    QDBusArgument arg = qvariant_cast<QDBusArgument>(message.arguments().first());
    DBusIntrospection objects;
    arg >> objects;
    for (auto i = objects.cbegin(); i != objects.cend(); ++i) {
        if (!i.value().contains("org.freedesktop.UDisks2.Filesystem"))
            continue;
        if (qvariant_cast<QDBusObjectPath>(i.value()["org.freedesktop.UDisks2.Block"]["Drive"]).path() != drivePath)
            continue;
        const QVariant mountPoints = i.value()["org.freedesktop.UDisks2.Filesystem"]["MountPoints"];
        QList<QByteArray> points;
        if (mountPoints.canConvert<QDBusArgument>())
            qvariant_cast<QDBusArgument>(mountPoints) >> points;
        else
            points = qvariant_cast<QList<QByteArray>>(mountPoints);
        for (QByteArray point : points) {
            while (point.endsWith('\0'))
                point.chop(1);
            if (systemMounts.contains(QString::fromLocal8Bit(point)))
                return refuse("a system path is mounted from this drive: " + QString::fromLocal8Bit(point));
        }
    }
    return true;
}

QDBusUnixFileDescriptor Job::getDescriptor()
{
    if (!verifyTarget())
        return QDBusUnixFileDescriptor(-1);

    QDBusInterface device("org.freedesktop.UDisks2", where, "org.freedesktop.UDisks2.Block", QDBusConnection::systemBus(), this);
    QString drivePath = qvariant_cast<QDBusObjectPath>(device.property("Drive")).path();
    QDBusInterface manager("org.freedesktop.UDisks2", "/org/freedesktop/UDisks2", "org.freedesktop.DBus.ObjectManager", QDBusConnection::systemBus());
    QDBusMessage message = manager.call("GetManagedObjects");

    if (message.arguments().length() == 1) {
        QDBusArgument arg = qvariant_cast<QDBusArgument>(message.arguments().first());
        DBusIntrospection objects;
        arg >> objects;
        for (auto i : objects.keys()) {
            if (objects[i].contains("org.freedesktop.UDisks2.Filesystem")) {
                QString currentDrivePath = qvariant_cast<QDBusObjectPath>(objects[i]["org.freedesktop.UDisks2.Block"]["Drive"]).path();
                if (currentDrivePath == drivePath) {
                    QDBusInterface partition("org.freedesktop.UDisks2", i.path(), "org.freedesktop.UDisks2.Filesystem", QDBusConnection::systemBus());
                    message = partition.call("Unmount", Properties{{"force", true}});
                }
            }
        }
    } else {
        err << message.errorMessage();
        err.flush();
        qApp->exit(2);
        return QDBusUnixFileDescriptor(-1);
    }

    // Opening the drive asks for the administrator password (polkit auth_admin_keep). The default
    // 25 s D-Bus timeout failed the write while the user was still typing it: wait up to 5 minutes.
    QDBusMessage open = QDBusMessage::createMethodCall("org.freedesktop.UDisks2", where, "org.freedesktop.UDisks2.Block", "OpenDevice");
    open << QStringLiteral("rw") << QVariant::fromValue(Properties{{"flags", O_DIRECT | O_SYNC | O_CLOEXEC}});
    QDBusReply<QDBusUnixFileDescriptor> reply = QDBusConnection::systemBus().call(open, QDBus::Block, 5 * 60 * 1000);
    QDBusUnixFileDescriptor fd = reply.value();

    if (!fd.isValid()) {
        err << reply.error().message();
        err.flush();
        qApp->exit(2);
        return QDBusUnixFileDescriptor(-1);
    }

    return fd;
}
