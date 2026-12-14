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

#include "writejob.h"

#include <QCoreApplication>
#include <QFile>
#include <QFileSystemModel>
#include <QLocale>
#include <QProcess>
#include <QRegularExpression>
#include <QThread>
#include <QTimer>

#include <io.h>

#include <lzma.h>

#include "isoimagehash.h"
#include "targetcheck.h"

static QString getLastError()
{
    TCHAR message[256];
    FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM, NULL, GetLastError(), MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), message, 255, NULL);
    return QString::fromWCharArray(message).trimmed();
}

WriteJob::WriteJob(const QString &image, const QString &driveNumber, const QString &serial, quint64 size, const QByteArray &expectedHash, QObject *parent)
    : QObject(parent)
    , m_image(image)
    , m_expectedHash(expectedHash)
    , m_expectedSerial(serial)
    , m_expectedSize(size)
{
    const int wmiDriveNumber = driveNumber.toInt();
    m_index = wmiDriveNumber;

    m_diskManagement = std::make_unique<WinDiskManagement>(this, true);
    m_disk = m_diskManagement->getDiskDriveInformation(wmiDriveNumber);

    if (m_image.endsWith(".part")) {
        connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, &WriteJob::onFileChanged);
        QTimer::singleShot(0, this, [this]() {
            const bool watching = m_watcher.addPath(m_image);
            if (!QFile::exists(m_image)) {
                onFileChanged(m_image);
            } else if (!watching) {
                m_err << tr("Unable to watch the downloaded image.") << "\n";
                m_err.flush();
                qApp->exit(4);
            }
        });
    } else {
        QTimer::singleShot(0, this, &WriteJob::work);
    }
}

int WriteJob::staticOnMediaCheckAdvanced(void *data, long long offset, long long total)
{
    return ((WriteJob *)data)->onMediaCheckAdvanced(offset, total);
}

int WriteJob::onMediaCheckAdvanced(long long offset, long long total)
{
    Q_UNUSED(total);
    m_out << offset << "\n";
    m_out.flush();
    return 0;
}

void WriteJob::sourceWritten(const char *data, qint64 bytes)
{
    m_sourceHash.addData(QByteArrayView(data, bytes));
    m_written += bytes;
}

void WriteJob::work()
{
    // The image may have been downloading for minutes: make sure the disk number still
    // belongs to the USB drive the user confirmed before anything is erased.
    const QString mismatch = targetMismatch(m_diskManagement.get(), m_index, m_expectedSerial, m_expectedSize);
    if (!mismatch.isEmpty()) {
        m_diskManagement->logMessage(QtCriticalMsg, mismatch);
        m_err << tr("The selected drive changed or is not a removable drive. Select the drive again.") << "\n" << mismatch << "\n";
        m_err.flush();
        qApp->exit(2);
        return;
    }
    m_disk = m_diskManagement->getDiskDriveInformation(m_index);

    HANDLE driveHandle = INVALID_HANDLE_VALUE;
    HANDLE logicalHandle = INVALID_HANDLE_VALUE;

    for (int attempts = 1; attempts <= 3; attempts++) {
        // Close handles from any previous failed attempt
        if (logicalHandle != INVALID_HANDLE_VALUE) {
            m_diskManagement->unlockDrive(logicalHandle);
            CloseHandle(logicalHandle);
            logicalHandle = INVALID_HANDLE_VALUE;
        }
        if (driveHandle != INVALID_HANDLE_VALUE) {
            m_diskManagement->unlockDrive(driveHandle);
            CloseHandle(driveHandle);
            driveHandle = INVALID_HANDLE_VALUE;
        }

        if (write(driveHandle, logicalHandle))
            break;

        if (attempts == 3) {
            if (logicalHandle != INVALID_HANDLE_VALUE) {
                m_diskManagement->unlockDrive(logicalHandle);
                CloseHandle(logicalHandle);
            }
            if (driveHandle != INVALID_HANDLE_VALUE) {
                m_diskManagement->unlockDrive(driveHandle);
                CloseHandle(driveHandle);
            }
            qApp->exit(1);
            return;
        }

        m_diskManagement->logMessage(QtDebugMsg, QStringLiteral("Re-trying to write the image from scratch"));
    }

    const bool checkResult = check(driveHandle);

    // Unlock and close handles only after verification is complete
    if (logicalHandle != INVALID_HANDLE_VALUE) {
        m_diskManagement->unlockDrive(logicalHandle);
        CloseHandle(logicalHandle);
    }
    m_diskManagement->unlockDrive(driveHandle);
    CloseHandle(driveHandle);

    if (!checkResult) {
        qApp->exit(1);
        return;
    }

    qApp->exit(0);
}

void WriteJob::onFileChanged(const QString &path)
{
    if (!m_image.endsWith(".part") || QFile::exists(path))
        return;

    m_watcher.removePath(path);
    QRegularExpression reg("[.]part$");
    m_image = m_image.replace(reg, "");

    if (!QFile::exists(m_image)) {
        qApp->exit(4);
        return;
    }

    work();
}

bool WriteJob::write(HANDLE &driveHandle, HANDLE &logicalHandle)
{
    m_sourceHash.reset();
    m_written = 0;

    m_out << "WRITE\n";
    m_out.flush();

    m_diskManagement->logMessage(QtDebugMsg, "Preparing device for image writing");

    if (!m_diskManagement->removeDriveLetters(m_disk->index())) {
        m_err << tr("Couldn't remove drive mountpoints") << "\n";
        m_err.flush();
        return false;
    }

    // This doesn't need to be fatal and we can try to continue
    if (!m_diskManagement->clearPartitions(m_disk->index())) {
        m_err << tr("Failed to remove partitions from the drive") << "\n";
        m_err.flush();
    }

    m_diskManagement->refreshDiskDrive(m_disk->path());

    const QString drivePath = QString("\\\\.\\PhysicalDrive%0").arg(m_disk->index());
    driveHandle = CreateFile(drivePath.toStdWString().c_str(), GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (driveHandle == INVALID_HANDLE_VALUE) {
        m_err << tr("Failed to open the drive for formatting") << "\n";
        m_err.flush();
        return false;
    }

    if (!m_diskManagement->lockDrive(driveHandle, 10)) {
        m_err << tr("Couldn't lock the drive") << "\n";
        m_err.flush();
        return false;
    }

    m_diskManagement->disableIOBoundaryChecks(driveHandle);
    m_diskManagement->refreshPartitionLayout(driveHandle);

    const QString logicalVolumePath = m_diskManagement->getLogicalName(m_disk->index(), false);
    if (!logicalVolumePath.isEmpty()) {
        m_diskManagement->logMessage(QtDebugMsg, "Trying to lock and unmount logical volume");
        logicalHandle = CreateFile(logicalVolumePath.toStdWString().c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (logicalHandle == INVALID_HANDLE_VALUE) {
            m_err << tr("Couldn't open the logical handle") << "\n";
            m_err.flush();
            return false;
        }

        if (!m_diskManagement->lockDrive(logicalHandle, 10)) {
            m_err << tr("Couldn't lock the logical drive") << "\n";
            m_err.flush();
            return false;
        }

        // This doesn't need to be fatal and we can try to continue
        if (!m_diskManagement->unmountVolume(logicalHandle)) {
            m_err << tr("Couldn't unmount drive") << "\n";
            m_err.flush();
        }
    }

    if (m_image.endsWith(".xz")) {
        return writeCompressed(driveHandle);
    } else {
        return writePlain(driveHandle);
    }
}

bool WriteJob::writeCompressed(HANDLE driveHandle)
{
    m_diskManagement->logMessage(QtCriticalMsg, QStringLiteral("Starting to write compressed data"));

    const qint64 blockSize = m_disk->sectorSize() * 512;

    QFile isoFile(m_image);
    isoFile.open(QIODevice::ReadOnly);
    if (!isoFile.isOpen()) {
        m_err << tr("Source image is not readable");
        m_err.flush();
        return false;
    }
    auto isoCleanup = qScopeGuard([&isoFile] {
        isoFile.close();
    });

    uint8_t *outBuffer = NULL;
    // ALT: For unbuffered writing
    // buffer = static_cast<uint8_t *>(_mm_malloc(blockSize, sectorSize));
    outBuffer = static_cast<uint8_t *>(malloc(blockSize));
    if (!outBuffer) {
        m_err << tr("Failed to allocate the buffer") << "\n";
        m_err.flush();
        return false;
    }
    auto bufferCleanup = qScopeGuard([outBuffer] {
        if (outBuffer) {
            // ALT: For unbuffered writing
            // _mm_free(buffer);
            free(outBuffer);
        }
    });

    qint64 totalRead = 0;

    lzma_stream strm = LZMA_STREAM_INIT;
    lzma_ret ret;

    uint8_t *inBuffer = new uint8_t[blockSize];
    auto inBufferCleanup = qScopeGuard([inBuffer] {
        delete[] inBuffer;
    });

    QFile file(m_image);
    file.open(QIODevice::ReadOnly);

    ret = lzma_stream_decoder(&strm, MEDIAWRITER_LZMA_LIMIT, LZMA_CONCATENATED);
    if (ret != LZMA_OK) {
        m_err << tr("Failed to start decompressing.") << "\n";
        return false;
    }

    strm.next_in = inBuffer;
    strm.avail_in = 0;
    strm.next_out = outBuffer;
    strm.avail_out = blockSize;

    const qint64 sectorSize = m_disk->sectorSize();
    while (true) {
        if (strm.avail_in == 0) {
            qint64 len = file.read((char *)inBuffer, blockSize);
            totalRead += len;

            strm.next_in = inBuffer;
            strm.avail_in = len;

            m_out << totalRead << "\n";
            m_out.flush();
        }

        ret = lzma_code(&strm, strm.avail_in == 0 ? LZMA_FINISH : LZMA_RUN);
        if (ret == LZMA_STREAM_END) {
            qint64 writtenBytes = 0;
            qint64 readBytes = blockSize - strm.avail_out;
            sourceWritten(reinterpret_cast<char *>(outBuffer), readBytes);
            // pad the last block to whole sectors; only the image bytes are verified
            readBytes = ((readBytes + sectorSize - 1) / sectorSize) * sectorSize;
            // ALT: Qt for writing
            // writtenBytes = drive.write(reinterpret_cast<char *>(outBuffer), readBytes);
            writtenBytes = m_diskManagement->writeFileWithRetry(driveHandle, reinterpret_cast<char *>(outBuffer), readBytes, 3);
            if (writtenBytes <= 0) {
                m_diskManagement->logMessage(QtCriticalMsg, QStringLiteral("Destination drive is not writable: %1").arg(getLastError()));
                m_err << tr("Destination drive is not writable") << ": " << getLastError() << "\n";
                m_err.flush();
                qApp->exit(1);
                return false;
            }

            if (writtenBytes != readBytes) {
                m_err << tr("The last block was not fully written") << "\n";
                m_err.flush();
                return false;
            }

            return true;
        }

        if (ret != LZMA_OK) {
            switch (ret) {
            case LZMA_MEM_ERROR:
                m_err << tr("There is not enough memory to decompress the file.") << "\n";
                break;
            case LZMA_FORMAT_ERROR:
            case LZMA_DATA_ERROR:
            case LZMA_BUF_ERROR:
                m_err << tr("The downloaded compressed file is corrupted.") << "\n";
                break;
            case LZMA_OPTIONS_ERROR:
                m_err << tr("Unsupported compression options.") << "\n";
                break;
            default:
                m_err << tr("Unknown decompression error.") << "\n";
                break;
            }
            qApp->exit(4);
            return false;
        }

        if (strm.avail_out == 0) {
            qint64 writtenBytes = 0;
            // The output buffer is full: write all of it (upstream wrote only its first sector).
            writtenBytes = m_diskManagement->writeFileWithRetry(driveHandle, reinterpret_cast<char *>(outBuffer), blockSize, 3);
            if (writtenBytes <= 0) {
                m_diskManagement->logMessage(QtCriticalMsg, QStringLiteral("Destination drive is not writable: %1").arg(getLastError()));
                m_err << tr("Destination drive is not writable") << ": " << getLastError() << "\n";
                m_err.flush();
                qApp->exit(1);
                return false;
            }

            if (writtenBytes != blockSize) {
                m_err << tr("The last block was not fully written") << "\n";
                m_err.flush();
                qApp->exit(1);
                return false;
            }
            sourceWritten(reinterpret_cast<char *>(outBuffer), blockSize);

            strm.next_out = static_cast<uint8_t *>(outBuffer);
            strm.avail_out = blockSize;
        }
    }
    return false;
}

static QString calculcateSizeString(quint64 bytes)
{
    const quint64 kb = 1024;
    const quint64 mb = 1024 * kb;
    const quint64 gb = 1024 * mb;
    const quint64 tb = 1024 * gb;

    if (bytes >= tb) {
        return QFileSystemModel::tr("%1 TB").arg(QLocale().toString(qreal(bytes) / tb, 'f', 3));
    } else if (bytes >= gb) {
        return QFileSystemModel::tr("%1 GB").arg(QLocale().toString(qreal(bytes) / gb, 'f', 2));
    } else if (bytes >= mb) {
        return QFileSystemModel::tr("%1 MB").arg(QLocale().toString(qreal(bytes) / mb, 'f', 1));
    } else if (bytes >= kb) {
        return QFileSystemModel::tr("%1 KB").arg(QLocale().toString(bytes / kb));
    }

    return QFileSystemModel::tr("%1 byte(s)").arg(QLocale().toString(bytes));
}

bool WriteJob::writePlain(HANDLE driveHandle)
{
    m_diskManagement->logMessage(QtCriticalMsg, QStringLiteral("Starting to write plain data"));

    qint64 sectorSize = m_disk->sectorSize();
    const qint64 blockSize = sectorSize * 128;

    QFile isoFile(m_image);
    isoFile.open(QIODevice::ReadOnly);
    if (!isoFile.isOpen()) {
        m_err << tr("Source image is not readable") << "\n";
        m_err.flush();
        return false;
    }
    const qint64 imageSize = isoFile.size();
    auto isoCleanup = qScopeGuard([&isoFile] {
        isoFile.close();
    });

    char *buffer = NULL;
    // ALT: For unbuffered writing
    // buffer = static_cast<char *>(_mm_malloc(blockSize, sectorSize));
    buffer = static_cast<char *>(malloc(blockSize));
    if (!buffer) {
        m_err << tr("Failed to allocate the buffer") << "\n";
        m_err.flush();
        return false;
    }
    auto bufferCleanup = qScopeGuard([buffer] {
        if (buffer) {
            // ALT: For unbuffered writing
            // _mm_free(buffer);
            free(buffer);
        }
    });

    OVERLAPPED osWrite = {};
    osWrite.hEvent = 0;

    qint64 totalBytes = 0;
    qint64 readBytes;
    qint64 writtenBytes;
    while (true) {
        if ((readBytes = isoFile.read(buffer, blockSize)) <= 0) {
            m_diskManagement->logMessage(QtCriticalMsg, QStringLiteral("Failed to read %1").arg(blockSize));
            break;
        }

        // ALT: For unbuffered writing
        // readBytes = ((readBytes + sectorSize - 1) / sectorSize) * sectorSize;

        writtenBytes = m_diskManagement->writeFileAsync(driveHandle, buffer, readBytes, &osWrite);
        if (writtenBytes <= 0) {
            m_diskManagement->logMessage(QtCriticalMsg, QStringLiteral("Destination drive is not writable: %1").arg(getLastError()));
            m_diskManagement->logMessage(QtCriticalMsg, QStringLiteral("Wrote %1 out of %2").arg(calculcateSizeString(totalBytes)).arg(calculcateSizeString(imageSize)));
            m_err << tr("Destination drive is not writable") << ": " << getLastError() << "\n";
            m_err << tr("Wrote %1 out of %2").arg(calculcateSizeString(totalBytes)).arg(calculcateSizeString(imageSize)) << "\n";
            m_err.flush();
            return false;
        }

        if (writtenBytes != readBytes) {
            m_diskManagement->logMessage(QtCriticalMsg, QStringLiteral("The last block was not fully written: %1").arg(getLastError()));
            m_err << tr("The last block was not fully written") << "\n";
            m_err.flush();
            return false;
        }

        uint64_t newOffset = (static_cast<uint64_t>(osWrite.OffsetHigh) << 32) + osWrite.Offset + readBytes;
        osWrite.Offset = static_cast<DWORD>(newOffset & 0xFFFFFFFF);
        osWrite.OffsetHigh = static_cast<DWORD>(newOffset >> 32);

        sourceWritten(buffer, readBytes);
        totalBytes += readBytes;
        m_out << totalBytes << "\n";
        m_out.flush();

        if (readBytes != blockSize || isoFile.atEnd()) {
            break;
        }
    }

    if (readBytes < 0) {
        m_err << tr("Failed to read the image file: ") << isoFile.errorString() << "\n";
        m_err.flush();
        return false;
    }

    if (totalBytes != imageSize) {
        m_err << tr("Failed to write entire image. Total written: %1 out of %2").arg(calculcateSizeString(totalBytes)).arg(calculcateSizeString(imageSize)) << "\n";
        m_err.flush();
        return false;
    }

    FlushFileBuffers(driveHandle);

    return true;
}

bool WriteJob::check(HANDLE driveHandle)
{
    // A Ro-ASD image must match its signed checksum byte for byte.
    if (!m_expectedHash.isEmpty() && m_sourceHash.result().toHex() != m_expectedHash) {
        m_diskManagement->logMessage(QtCriticalMsg, QStringLiteral("Image does not match the signed checksum"));
        m_err << tr("The image does not match its signed checksum. Download it again.") << "\n";
        m_err.flush();
        return false;
    }

    m_diskManagement->logMessage(QtCriticalMsg, QStringLiteral("Starting verification of written data"));

    m_out << "CHECK\n";
    m_out.flush();

    // Seek back to the beginning of the drive before verifying
    LARGE_INTEGER zero = {};
    if (!SetFilePointerEx(driveHandle, zero, NULL, FILE_BEGIN)) {
        m_err << tr("Couldn't seek to the beginning of the drive for verification") << " (" << getLastError() << ")\n";
        m_err.flush();
        return false;
    }

    // Read every written byte back and compare it to the signed checksum, or to what was
    // written for a local image. Success is never reported without this comparison.
    const QByteArray expected = m_expectedHash.isEmpty() ? m_sourceHash.result().toHex() : m_expectedHash;
    const qint64 sectorSize = qMax<qint64>(512, m_disk->sectorSize());
    QByteArray buffer(sectorSize * 2048, Qt::Uninitialized);
    const bool verified = m_written > 0
        && verifyDeviceHash(
                              m_written,
                              expected,
                              buffer.data(),
                              buffer.size(),
                              sectorSize,
                              [driveHandle](char *data, qint64 bytes) -> qint64 {
                                  DWORD count = 0;
                                  return ReadFile(driveHandle, data, DWORD(bytes), &count, nullptr) ? qint64(count) : -1LL;
                              },
                              [this](qint64 offset, qint64 total) {
                                  onMediaCheckAdvanced(offset, total);
                              });
    if (!verified) {
        m_diskManagement->logMessage(QtCriticalMsg, QStringLiteral("Check failed"));
        m_err << tr("The data read back from the drive does not match the image. Your drive is probably damaged.") << "\n";
        m_err.flush();
        return false;
    }

    m_diskManagement->logMessage(QtCriticalMsg, QStringLiteral("Check passed"));
    m_out << "DONE\n";
    m_out.flush();
    m_err << "OK\n";
    m_err.flush();
    return true;
}
