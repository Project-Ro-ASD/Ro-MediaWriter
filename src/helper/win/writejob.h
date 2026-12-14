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

#ifndef WRITEJOB_H
#define WRITEJOB_H

#include <libwindisk/windisk.h>

#include <QCryptographicHash>
#include <QFileSystemWatcher>
#include <QObject>
#include <QTextStream>

#include <windows.h>

#ifndef MEDIAWRITER_LZMA_LIMIT
// 256MB memory limit for the decompressor
#define MEDIAWRITER_LZMA_LIMIT (1024 * 1024 * 256)
#endif

class WriteJob : public QObject
{
    Q_OBJECT
public:
    WriteJob(const QString &image, const QString &driveNumber, const QString &serial, quint64 size, const QByteArray &expectedHash, QObject *parent);

    static int staticOnMediaCheckAdvanced(void *data, long long offset, long long total);
    int onMediaCheckAdvanced(long long offset, long long total);

private:
    bool check(HANDLE driveHandle);
    bool write(HANDLE &driveHandle, HANDLE &logicalHandle);
    bool writeCompressed(HANDLE driveHandle);
    bool writePlain(HANDLE driveHandle);

private slots:
    void onFileChanged(const QString &path);
    void work();

private:
    QString m_image;
    void sourceWritten(const char *data, qint64 bytes);

    QByteArray m_expectedHash;
    QString m_expectedSerial;
    quint64 m_expectedSize{0};
    // SHA-256 and length of the bytes sent to the drive (decompressed for .xz images)
    QCryptographicHash m_sourceHash{QCryptographicHash::Sha256};
    qint64 m_written{0};
    quint32 m_index{0};
    std::unique_ptr<WinDiskManagement> m_diskManagement;
    std::unique_ptr<WinDisk> m_disk;

    QTextStream m_out{stdout};
    QTextStream m_err{stderr};

    QFileSystemWatcher m_watcher;
};

#endif // WRITEJOB_H
