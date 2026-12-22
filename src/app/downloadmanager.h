/*
 * Fedora Media Writer
 * Copyright (C) 2017 Martin Bříza <mbriza@redhat.com>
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

#ifndef DOWNLOADMANAGER_H
#define DOWNLOADMANAGER_H

#include <QApplication>
#include <QElapsedTimer>
#include <QFile>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QObject>
#include <QTimer>

#include "utilities.h"

class DownloadReceiver;
class Download;
class DownloadManager;

/*
 * How this (Downloader stuff) works:
 * not very well
 *
 * All of this should be rewritten at some point (and I admit it's possible it never will be - for
 *  reference, today is Nov 9 2016)
 *
 * There are three classes:
 * Download, DownloadManager and DownloadReceiver
 *
 * DownloadReceiver is just an abstract class you should inherit in a class that you want to receive
 *  notifications about finished downloads.
 * I should have probably done that using a signal. Nothing wrong with this so far though.
 *
 * DownloadManager is the entry point where you request a download and provide your
 *  DownloadReceiver implementation that will be notified about it having finished at some point in the future.
 * You're able to either request a string containing whatever it found at the URL
 *  or you can get a path to a file where all the data from the link will be stored.
 * Getting strings is pretty straightforward while downloading files is not easy at all.
 *
 * When downloading a file, the Manager creates a Download object (there can be only one at a time)
 *  that stores the incoming data in a .part file while also computing its SHA256 hash.
 * Ro-ASD images come from a single host; if the connection breaks or times out, the download fails
 *  and can be retried or resumed.
 *
 * When resuming, the newly created Download first hashes the part already on the drive
 *  (hasCatchedUp()) and only then requests the rest with a Range header.
 *
 */

/**
 * @brief The DownloadReceiver class
 *
 * A virtual class for getting the results of a download
 */
class DownloadReceiver
{
public:
    virtual void onFileDownloaded(const QString &path, const QString &shaHash)
    {
        Q_UNUSED(path);
        Q_UNUSED(shaHash)
    }
    virtual void onStringDownloaded(const QString &text)
    {
        Q_UNUSED(text)
    }
    virtual void onDownloadError(const QString &message) = 0;
    // The connection was lost and is tried again (true), or data arrives again (false).
    virtual void onDownloadInterrupted(bool interrupted)
    {
        Q_UNUSED(interrupted)
    }
};

/**
 * @brief The Download class
 *
 * The download handler itself
 *
 * It processes the incoming data, computes its checksum and tracks the amount of data downloaded/required
 */
class Download : public QObject
{
    Q_OBJECT

public:
    Download(DownloadManager *parent, DownloadReceiver *receiver, const QString &filePath, Progress *progress = nullptr);
    DownloadManager *manager();

    void handleNewReply(QNetworkReply *reply);
    qint64 bytesDownloaded();

    bool hasCatchedUp();

    // Seconds to wait before each new attempt after the connection was lost. The attempts start
    // over whenever data has arrived, so a long download survives any number of short breaks.
    static inline QList<double> retryDelays{2, 4, 8, 15, 30};

private slots:
    void start();
    void catchUp();

    void onReadyRead();
    void onError(QNetworkReply::NetworkError code);
    void onSslErrors(const QList<QSslError> errors);
    void onFinished();
    void onDownloadProgress(qint64 bytesReceived, qint64 bytesTotal);
    void onTimedOut();
    void reconnect();

private:
    // Drops the broken connection and schedules another one; false when all attempts are used up.
    bool retryLater();

    int m_retries{0};
    QTimer m_retryTimer{};
    qint64 m_previousSize{0};
    qint64 m_bytesDownloaded{0};
    QNetworkReply *m_reply{nullptr};
    DownloadReceiver *m_receiver{nullptr};
    QString m_path{};
    Progress *m_progress{nullptr};
    QTimer m_timer{};
    QElapsedTimer m_progressClock;
    bool m_catchingUp{false};
    bool m_checkRange{false};
    bool m_downloadFailed{false};

    QFile *m_file{nullptr};
    QByteArray m_buf{};
    QCryptographicHash m_hash{QCryptographicHash::Sha256};
};

/**
 * @brief The DownloadManager class
 *
 * The class to use as an entry point to downloading some data
 *
 * It saves the data at a URL as a file in the download folder (see downloadFile()).
 */
class DownloadManager : public QObject
{
    Q_OBJECT
public:
    static DownloadManager *instance();
    static QString dir();
    static QString userAgent();

    QString downloadFile(DownloadReceiver *receiver, const QUrl &url, const QString &folder = dir(), Progress *progress = nullptr);

    // Requests the current download, from where its file ends.
    QNetworkReply *requestCurrent();

    Q_INVOKABLE void cancel();
    Q_INVOKABLE bool isDownloaded(const QUrl &url) const;

private:
    DownloadManager();
    static DownloadManager *_self;

    Download *m_current{nullptr};
    QUrl m_url;

    QNetworkAccessManager m_manager;
};

#endif // DOWNLOADMANAGER_H
