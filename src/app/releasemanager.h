/*
 * Fedora Media Writer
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

#ifndef RELEASEMANAGER_H
#define RELEASEMANAGER_H

#include <QAbstractListModel>
#include <QQmlListProperty>
#include <QSortFilterProxyModel>

#include <QDateTime>

#include "downloadmanager.h"
#include "localimage.h"
#include "roasdcatalog.h"

class ReleaseManager;
class ReleaseListModel;
class Release;
class ReleaseVersion;
class ReleaseVariant;
class ReleaseArchitecture;

/*
 * Architecture - singleton (x86, x86_64, etc)
 *
 * Release -> Version -> Variant
 *
 * Ro-ASD  -> one version per catalog entry ("Ro-ASD 1.0 Beta") -> x86_64
 * Test    -> the current team test image                       -> x86_64
 * Local   -> the image file the user picked                    -> x86_64
 *
 * Variant can be downloaded.
 * Variant can be written to a drive - that's handled by the target drive object itself.
 *
 * There should be no platform-dependent code in this file nor in potential child classes.
 */

/**
 * @brief The ReleaseManager class
 *
 * The main entry point to access all the available releases.
 *
 * It is a QSortFilterProxyModel - that means the actual release data has to be provided first by the @ref ReleaseListModel .
 *
 * It's also a @ref DownloadReceiver - it tries to fetch the list of current releases when the app is started
 *
 * @property beingUpdated is true when the background data update is still running (waiting for data)
 * @property catalogError why the release list could not be loaded, empty when it could
 * @property official the Ro-ASD releases from the signed catalog
 * @property testing the current team test image (only offered with --team-test)
 * @property selected the currently selected release
 * @property selectedIndex the index of the currently selected release
 */
class ReleaseManager : public QSortFilterProxyModel
{
    Q_OBJECT
    Q_PROPERTY(bool beingUpdated READ beingUpdated NOTIFY beingUpdatedChanged)
    Q_PROPERTY(QString catalogError READ catalogError NOTIFY catalogErrorChanged)

    Q_PROPERTY(Release *official READ official CONSTANT)
    Q_PROPERTY(Release *testing READ testing CONSTANT)
    Q_PROPERTY(bool teamTesting READ teamTesting CONSTANT)

    Q_PROPERTY(Release *selected READ selected NOTIFY selectedChanged)
    Q_PROPERTY(int selectedIndex READ selectedIndex WRITE setSelectedIndex NOTIFY selectedChanged)

    Q_PROPERTY(ReleaseVariant *variant READ variant NOTIFY variantChanged)

    Q_PROPERTY(ReleaseVariant *localFile READ localFile NOTIFY localFileChanged)
    // What is known about the local file, see LocalImage
    Q_PROPERTY(bool localFileIsRoAsd READ localFileIsRoAsd NOTIFY localFileChanged)
    Q_PROPERTY(bool localFileStartsFromUsb READ localFileStartsFromUsb NOTIFY localFileChanged)
    Q_PROPERTY(bool localFileIsWindows READ localFileIsWindows NOTIFY localFileChanged)
public:
    enum Row { OfficialRow = 0, LocalRow = 1, TestingRow = 2 };

    explicit ReleaseManager(QObject *parent = 0);

    Q_INVOKABLE Release *get(int index) const;

    bool beingUpdated() const;
    QString catalogError() const;
    Q_INVOKABLE void fetchTestImage();

    Release *official() const;
    Release *testing() const;
    bool teamTesting() const;

    Q_INVOKABLE void selectLocalFile(const QString &path = QString());
    ReleaseVariant *localFile() const;
    bool localFileIsRoAsd() const;
    bool localFileStartsFromUsb() const;
    bool localFileIsWindows() const;

    Release *selected() const;
    int selectedIndex() const;
    void setSelectedIndex(int o);

    ReleaseVariant *variant();

public Q_SLOTS:
    void fetchReleases();
    void variantChangedFilter();

Q_SIGNALS:
    void beingUpdatedChanged();
    void catalogErrorChanged();
    void selectedChanged();
    void variantChanged();
    void localFileChanged();

private:
    ReleaseListModel *m_sourceModel{nullptr};
    int m_selectedIndex{0};
    bool m_beingUpdated{false};
    // Ends an update of the release list; `error` is empty when it was loaded.
    void finishUpdate(const QString &error);

    QString m_catalogError;
    LocalImage m_localImage;
    QNetworkAccessManager m_catalogNetwork;
};

/**
 * @brief The ReleaseListModel class
 *
 * The list model containing all available releases without filtering.
 */
class ReleaseListModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum ItemRole { ReleaseRole = Qt::UserRole + 1, SourceIndexRole };
    Q_ENUMS(ItemRole)

    explicit ReleaseListModel(ReleaseManager *parent = 0);
    ReleaseManager *manager();

    Q_INVOKABLE Release *get(int index);

    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;

private:
    QList<Release *> m_releases{};
};

/**
 * @brief The Release class
 *
 * A group of images: the Ro-ASD releases, the team test image or a local file.
 *
 * It can have multiple versions.
 *
 * @property index the index in the list
 * @property name the name of the group, like "Ro-ASD"
 * @property summary the summary describing the release - displayed on the main screen
 * @property description the extensive description of the release - displayed on the detail screen
 * @property source one of the sources listed in the @ref Source enum
 * @property isLocal true if @ref source is @ref Source::LOCAL
 * @property icon path of the icon of this release
 * @property versions a list of available versions of the @ref ReleaseVersion class
 * @property versionNames a list of the names of the available versions
 * @property version the currently selected @ref ReleaseVersion
 * @property versionIndex the index of the currently selected @ref ReleaseVersion
 */
class Release : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int index READ index CONSTANT)
    Q_PROPERTY(QString name READ name CONSTANT)
    Q_PROPERTY(QString summary READ summary CONSTANT)
    Q_PROPERTY(QString description READ description CONSTANT)

    Q_PROPERTY(Source source READ source CONSTANT)
    Q_PROPERTY(bool isLocal READ isLocal CONSTANT)

    Q_PROPERTY(QString icon READ icon CONSTANT)

    Q_PROPERTY(QQmlListProperty<ReleaseVersion> versions READ versions NOTIFY versionsChanged)
    Q_PROPERTY(QStringList versionNames READ versionNames NOTIFY versionsChanged)
    Q_PROPERTY(ReleaseVersion *version READ selectedVersion NOTIFY selectedVersionChanged)
    Q_PROPERTY(int versionIndex READ selectedVersionIndex WRITE setSelectedVersionIndex NOTIFY selectedVersionChanged)
public:
    enum Source { PRODUCT, LOCAL, OTHER };
    Q_ENUMS(Source)

    Release(ReleaseManager *parent, int index, const QString &name, const QString &summary, const QStringList &description, const QString &subvariant, Release::Source source, const QString &icon);
    void setLocalFile(const QString &path);
    ReleaseManager *manager();

    int index() const;
    QString name() const;
    QString summary() const;
    QString description() const;
    QString subvariant() const;
    Release::Source source() const;
    bool isLocal() const;
    QString icon() const;

    void addVersion(ReleaseVersion *version);
    void removeVersion(ReleaseVersion *version);
    QQmlListProperty<ReleaseVersion> versions();
    QList<ReleaseVersion *> versionList() const;
    QStringList versionNames() const;
    ReleaseVersion *selectedVersion() const;
    int selectedVersionIndex() const;
    void setSelectedVersionIndex(int o);

Q_SIGNALS:
    void versionsChanged();
    void selectedVersionChanged();

private:
    int m_index{0};
    QString m_name{};
    QString m_summary{};
    QStringList m_description{};
    QString m_subvariant{};
    Release::Source m_source{LOCAL};
    QString m_icon{};
    QList<ReleaseVersion *> m_versions{};
    int m_selectedVersion{0};
};

/**
 * @brief The ReleaseVersion class
 *
 * Represents the version of the release. It can have multiple variants (like a different architecture or netinst/live)
 *
 * @property number the version number (probably should change to string)
 * @property name the name of the release (version + alpha/beta/etc)
 * @property status the release status of the version (alpha - beta - release candidate - final)
 * @property releaseDate the release date
 * @property title the name shown in the release list ("Ro-ASD 1.0 Beta")
 * @property channel stable, beta or testing (empty for a local file)
 * @property channelName the translated name of @ref channel
 * @property dateText the release date as the user's locale writes it
 * @property variants list of the version's variants, like architectures
 * @property variant the currently selected variant
 * @property variantIndex the index of the currently selected variant
 */
class ReleaseVersion : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int number READ number CONSTANT)
    Q_PROPERTY(QString name READ name CONSTANT)

    Q_PROPERTY(ReleaseVersion::Status status READ status NOTIFY statusChanged)
    Q_PROPERTY(QDateTime releaseDate READ releaseDate NOTIFY releaseDateChanged)
    Q_PROPERTY(QString title READ title CONSTANT)
    Q_PROPERTY(QString channel READ channel CONSTANT)
    Q_PROPERTY(QString channelName READ channelName CONSTANT)
    Q_PROPERTY(QString dateText READ dateText CONSTANT)

    Q_PROPERTY(QQmlListProperty<ReleaseVariant> variants READ variants NOTIFY variantsChanged)
    Q_PROPERTY(ReleaseVariant *variant READ selectedVariant NOTIFY selectedVariantChanged)
    Q_PROPERTY(int variantIndex READ selectedVariantIndex WRITE setSelectedVariantIndex NOTIFY selectedVariantChanged)

public:
    enum Status { FINAL, RELEASE_CANDIDATE, BETA, ALPHA };

    Q_ENUMS(Status)

    ReleaseVersion(Release *parent, int number, ReleaseVersion::Status status = FINAL, QDateTime releaseDate = QDateTime());
    ReleaseVersion(Release *parent, const QString &file, int64_t size);
    ReleaseVersion(Release *parent, const RoAsd::Image &image, int order);
    Release *release();
    const Release *release() const;

    int number() const;
    QString name() const;
    ReleaseVersion::Status status() const;
    QDateTime releaseDate() const;
    QString title() const;
    QString channel() const;
    QString channelName() const;
    QString dateText() const;

    void addVariant(ReleaseVariant *v);
    QQmlListProperty<ReleaseVariant> variants();
    QList<ReleaseVariant *> variantList() const;
    ReleaseVariant *selectedVariant() const;
    int selectedVariantIndex() const;
    void setSelectedVariantIndex(int o);

Q_SIGNALS:
    void variantsChanged();
    void selectedVariantChanged();
    void statusChanged();
    void releaseDateChanged();

private:
    int m_number{0};
    QString m_displayName;
    QString m_title;
    QString m_channel;
    ReleaseVersion::Status m_status{FINAL};
    QDateTime m_releaseDate{};
    QList<ReleaseVariant *> m_variants{};
    int m_selectedVariant{0};
};

/**
 * @brief The ReleaseVariant class
 *
 * The variant of the release version. Usually it represents different architectures. It's possible to differentiate netinst and dvd images here too.
 *
 * @property arch architecture of the variant
 * @property type the type of the variant, like live or netinst
 * @property name the name of the release, generated from @ref arch and @ref type
 * @property url the URL pointing to the image
 * @property shaHash SHA256 hash of the image
 * @property iso the path to the image on the drive
 * @property size the size of the image in bytes
 * @property progress the progress object of the image - reports the progress of download
 * @property status status of the variant - if it's downloading, being written, etc.
 * @property statusString string representation of the @ref status
 * @property errorString a string better describing the current error @ref status of the variant
 */
class ReleaseVariant : public QObject, public DownloadReceiver
{
    Q_OBJECT
    Q_PROPERTY(ReleaseArchitecture *arch READ arch CONSTANT)
    Q_PROPERTY(ReleaseVariant::Type type READ type CONSTANT)
    Q_PROPERTY(QString name READ name CONSTANT)

    Q_PROPERTY(QString url READ url NOTIFY urlChanged)
    Q_PROPERTY(QString shaHash READ shaHash NOTIFY shaHashChanged)
    Q_PROPERTY(QString iso READ iso NOTIFY isoChanged)
    Q_PROPERTY(qreal size READ size NOTIFY sizeChanged) // stored as a 64b int, UI doesn't need the precision and QML doesn't support long ints
    Q_PROPERTY(qreal realSize READ realSize NOTIFY realSizeChanged) // size after decompression
    Q_PROPERTY(Progress *progress READ progress CONSTANT)

    Q_PROPERTY(Status status READ status NOTIFY statusChanged)
    Q_PROPERTY(QString statusString READ statusString NOTIFY statusChanged)
    Q_PROPERTY(QString errorString READ errorString WRITE setErrorString NOTIFY errorStringChanged)
    // True while a lost connection is tried again during the download.
    Q_PROPERTY(bool reconnecting READ reconnecting NOTIFY reconnectingChanged)
public:
    enum Type { LIVE = 0, NETINSTALL, FULL, ATOMIC };
    Q_ENUMS(Type)
    enum Status { PREPARING = 0, DOWNLOADING, DOWNLOAD_VERIFYING, READY, WRITING_NOT_POSSIBLE, WRITING, WRITE_VERIFYING, FINISHED, FAILED_VERIFICATION, FAILED_DOWNLOAD, FAILED, PAUSED };
    Q_ENUMS(Status)
    const QStringList m_statusStrings{tr("Preparing"),
                                      tr("Downloading"),
                                      tr("Checking the download"),
                                      tr("Ready to write"),
                                      tr("Image file was saved to your downloads folder. Writing is not possible"),
                                      tr("Writing"),
                                      tr("Checking the written data"),
                                      tr("Finished!"),
                                      tr("The written data is corrupted"),
                                      tr("Download failed"),
                                      tr("Error"),
                                      tr("Download paused")};

    ReleaseVariant(ReleaseVersion *parent, QString url, QString shaHash, int64_t size, ReleaseArchitecture *arch, Type type = LIVE);
    ReleaseVariant(ReleaseVersion *parent, const QString &file, int64_t size);

    ReleaseVersion *releaseVersion();
    const ReleaseVersion *releaseVersion() const;
    Release *release();
    const Release *release() const;

    ReleaseArchitecture *arch() const;
    ReleaseVariant::Type type() const;
    QString name() const;
    QString fullName();

    QString url() const;
    QString shaHash() const;
    bool isRoAsdImage() const
    {
        return m_roImage.has_value();
    }
    QString iso() const;
    QString temporaryPath() const;
    qreal size() const;
    qreal realSize() const;
    Progress *progress();

    void setRealSize(qint64 o);

    Status status() const;
    QString statusString() const;
    void setStatus(Status s);

    // Stops a running download and keeps what has arrived; resume() continues from there
    // (the partial file is hashed again, then the rest is requested with a Range header).
    Q_INVOKABLE void pause();
    Q_INVOKABLE void resume();

private:
    // download() without resetting the status first: resuming must not look like a new
    // start to a drive that waits for this image (a reset ends that wait).
    void beginDownload();

public:
    QString errorString() const;
    void setErrorString(const QString &o);

    // DownloadReceiver interface
    void onFileDownloaded(const QString &path, const QString &shaHash) override;
    virtual void onDownloadError(const QString &message) override;
    void onDownloadInterrupted(bool interrupted) override;
    bool reconnecting() const;

    static int staticOnMediaCheckAdvanced(void *data, long long offset, long long total);
    int onMediaCheckAdvanced(long long offset, long long total);

    Q_INVOKABLE bool erase();

Q_SIGNALS:
    void isoChanged();
    void statusChanged();
    void errorStringChanged();
    void reconnectingChanged();
    void urlChanged();
    void sizeChanged();
    void realSizeChanged();
    void shaHashChanged();

public Q_SLOTS:
    void download();
    void setRoAsdImage(const RoAsd::Image &image);
    void resetStatus();

private:
    void startIsoDownload();
    bool m_reconnecting{false};
    std::optional<RoAsd::Image> m_roImage;
    QNetworkAccessManager m_metadataNetwork;
    quint64 m_downloadAttempt{0};
    QString m_temporaryIso{};
    QString m_iso{};
    ReleaseArchitecture *m_arch{nullptr};
    ReleaseVariant::Type m_type{LIVE};
    QString m_url{};
    QString m_shaHash{};
    int64_t m_size{0};
    int64_t m_realSize{0};
    Status m_status{PREPARING};
    QString m_error{};

    Progress *m_progress{nullptr};
};

/**
 * @brief The ReleaseArchitecture class
 *
 * Class representing the possible architectures of the releases
 *
 * @property abbreviation short names for the architecture, like x86_64
 * @property description a better description what the short stands for, like Intel 64bit
 * @property details an even longer description of the architecture
 */
class ReleaseArchitecture : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QStringList abbreviation READ abbreviation CONSTANT)
    Q_PROPERTY(QString description READ description CONSTANT)
    Q_PROPERTY(QString details READ details CONSTANT)
    Q_PROPERTY(Id id READ id CONSTANT)
public:
    enum Id {
        X86_64 = 0,
        X86,
        ARM,
        AARCH64,
        _ARCHCOUNT,
    };
    Q_ENUMS(Id);
    static ReleaseArchitecture *fromId(Id id);
    static ReleaseArchitecture *fromAbbreviation(const QString &abbr);
    static bool isKnown(const QString &abbr);
    static QList<ReleaseArchitecture *> listAll();
    static QStringList listAllDescriptions();

    QStringList abbreviation() const;
    QString description() const;
    QString details() const;
    int index() const;
    Id id() const;

private:
    ReleaseArchitecture(const QStringList &abbreviation, const char *description, const char *details);

    static ReleaseArchitecture m_all[];

    const QStringList m_abbreviation{};
    const char *m_description{};
    const char *m_details{};
};

#endif // RELEASEMANAGER_H
