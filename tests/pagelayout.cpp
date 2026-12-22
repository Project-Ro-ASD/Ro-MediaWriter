// SPDX-License-Identifier: GPL-2.0-or-later
// Loads the real main.qml with mock drives and releases, walks through all states and checks that
// buttons stay inside the window and texts do not run into each other - for every translation,
// at the normal and the smallest window size, however long the name of a drive is.
// "pagelayout-test <language> <folder>" also saves a picture of every state.
#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTranslator>

namespace
{
const char mocks[] = R"(
import QtQuick
QtObject {
    id: mocks
    property string driveName
    property real driveSize
    property bool plugged: true
    property string calls
    property QtObject drive: QtObject {
        property string name: mocks.driveName
        property real size: mocks.driveSize
        property int restoreStatus: 1
        property QtObject progress: QtObject { property real ratio: 0.42 }
        function setRestoreStatus(s) { restoreStatus = s }
        function setImage(i) {}
        function write(i) { mocks.calls += "write " }
        function cancel() { mocks.calls += "cancel "; restoreStatus = 0 }
        function restore() { mocks.calls += "restore "; restoreStatus = 2 }
    }
    property ListModel drives: ListModel {
        dynamicRoles: true
        readonly property int length: count
        readonly property var selected: count ? mocks.drive : null
        property int selectedIndex: count ? 0 : -1
        readonly property var restoreableDrives: [mocks.drive]
        signal drivesChanged()
        Component.onCompleted: append({ display: mocks.driveName })
    }
    onPluggedChanged: plugged ? drives.append({ display: driveName }) : drives.clear()
    property QtObject variant: QtObject {
        property int status: 0
        property string errorString: ""
        property bool reconnecting: false
        property string url: "https://example.org/a.iso"
        property real size: 3.6e9
        property QtObject progress: QtObject { property real ratio: 0.55 }
        function download() { mocks.calls += "download "; status = 1 }
        function pause() { status = 11 }
        function resume() { status = 1 }
        function resetStatus() { status = 0 }
        function erase() {}
    }
    property QtObject releases: QtObject {
        id: rel
        property bool available: true
        property var official: ({ versions: available ? [{ title: "Ro-ASD 1.0", channelName: "Stable", variant: mocks.variant }, { title: "Ro-ASD 1.1 Beta", channelName: "Beta", variant: mocks.variant }] : [], versionIndex: 0 })
        property var testing: ({ versions: [], versionIndex: 0 })
        property var variant: mocks.variant
        property var localFile: ({ iso: "" })
        property bool localFileIsRoAsd: false
        property bool localFileStartsFromUsb: true
        property bool localFileIsWindows: false
        property int selectedIndex: 0
        property bool teamTesting: false
        property bool beingUpdated: false
        property string catalogError: ""
        function selectLocalFile(u) {}
        function fetchReleases() {}
    }
    property QtObject downloadManager: QtObject {
        function isDownloaded(u) { return false }
        function cancel() {}
    }
    property QtObject writePermission: QtObject {
        property bool missing: false
        function refresh() {}
        function openSettings() { mocks.calls += "settings " }
    }
    property QtObject portal: QtObject {
        property bool isAvailable: false
        signal fileSelected(string fileName)
    }
}
)";

void collect(QQuickItem *root, QList<QQuickItem *> &buttons, QHash<QString, QQuickItem *> &named)
{
    if (!root->isVisible() || root->opacity() == 0)
        return;
    if (root->inherits("QQuickAbstractButton") && !root->inherits("QQuickItemDelegate"))
        buttons << root;
    if (!root->objectName().isEmpty())
        named.insert(root->objectName(), root);
    const auto children = root->childItems();
    for (QQuickItem *child : children)
        collect(child, buttons, named);
}

QRectF box(const QQuickItem *item)
{
    return item->mapRectToScene(QRectF(0, 0, item->width(), item->height()));
}

// Lays out everything now instead of with the next frame.
void polish(QQuickItem *item)
{
    const auto children = item->childItems();
    for (QQuickItem *child : children)
        polish(child);
    item->ensurePolished();
}

int check(QQuickWindow *window, const QString &what)
{
    for (int pass = 0; pass < 3; ++pass)
        polish(window->contentItem());
    int failures = 0;
    const auto fail = [&](const QString &why) {
        qWarning("%s: %s (window %dx%d)", qPrintable(what), qPrintable(why), window->width(), window->height());
        ++failures;
    };
    QList<QQuickItem *> buttons;
    QHash<QString, QQuickItem *> named;
    collect(window->contentItem(), buttons, named);

    const QRectF inside(0, 0, window->width(), window->height());
    for (const QQuickItem *button : std::as_const(buttons)) {
        const QRectF b = box(button);
        if (b.isEmpty() || !inside.contains(b))
            fail(QStringLiteral("button \"%1\" at %2-%3, %4-%5").arg(button->property("text").toString()).arg(b.left()).arg(b.right()).arg(b.top()).arg(b.bottom()));
    }
    if (buttons.size() < 2)
        fail(QStringLiteral("only %1 buttons").arg(buttons.size()));
    if (!named.contains("heading") || !named.contains("dock")) {
        fail("heading or dock is missing");
        return failures;
    }
    const QRectF heading = box(named["heading"]), dock = box(named["dock"]);
    if (!inside.contains(dock))
        fail("the dock leaves the window");
    if (const auto *steps = named.value("steps")) {
        if (heading.bottom() > box(steps).top())
            fail(QStringLiteral("the heading ends at %1, the steps begin at %2").arg(heading.bottom()).arg(box(steps).top()));
        if (box(steps).bottom() > dock.top())
            fail("the steps run into the dock");
    }
    return failures;
}

// Presses the action button with this label.
void press(QQuickWindow *window, const QString &text)
{
    QCoreApplication::processEvents();
    QCoreApplication::processEvents();
    QList<QQuickItem *> buttons;
    QHash<QString, QQuickItem *> named;
    collect(window->contentItem(), buttons, named);
    for (QQuickItem *button : std::as_const(buttons)) {
        if (button->property("text").toString() == text && button->isEnabled()) {
            QMetaObject::invokeMethod(button, "click");
            QCoreApplication::processEvents();
            QCoreApplication::processEvents();
            return;
        }
    }
    qFatal("There is no button \"%s\" in state %s", qPrintable(text), qPrintable(window->property("phase").toString()));
}

// The steps that decide about erasing a drive (English texts).
void checkFlow(QQuickWindow *window, QObject *mock)
{
    QObject *drive = mock->property("drive").value<QObject *>();
    QObject *variant = mock->property("variant").value<QObject *>();
    const auto expect = [&](const char *phase, const char *calls, const char *why) {
        QCoreApplication::processEvents();
        QCoreApplication::processEvents();
        if (window->property("phase").toString() != QLatin1String(phase) || mock->property("calls").toString().trimmed() != QLatin1String(calls))
            qFatal("%s: state %s, calls \"%s\"", why, qPrintable(window->property("phase").toString()), qPrintable(mock->property("calls").toString()));
        mock->setProperty("calls", QString());
    };
    const auto status = [&](int s) {
        variant->setProperty("status", s);
    };
    mock->setProperty("calls", QString());
    expect("choose", "", "The window starts with the choice");

    press(window, "Download and write");
    expect("ask", "", "Nothing may be written before the erasing is confirmed");
    press(window, "Do not erase");
    expect("choose", "", "Declining leaves the drive alone");

    press(window, "Download and write");
    mock->setProperty("plugged", false);
    expect("nodrive", "", "Unplugging the drive withdraws the question");
    mock->setProperty("plugged", true);
    expect("choose", "", "The question must not come back by itself");

    QObject *permission = mock->property("writePermission").value<QObject *>();
    permission->setProperty("missing", true);
    press(window, "Download and write");
    expect("permission", "", "A drive that Windows would not let us write to is not erased");
    press(window, "Open the permission page");
    expect("permission", "settings", "The permission is given in the settings of Windows");
    permission->setProperty("missing", false);
    expect("ask", "", "With the permission it goes on by itself, and still asks before erasing");
    press(window, "Do not erase");
    permission->setProperty("missing", true);
    press(window, "Download and write");
    press(window, "Skip");
    expect("ask", "", "Skipping still asks before erasing");
    press(window, "Do not erase");
    press(window, "Download and write");
    expect("permission", "", "Skipping counts for one attempt");
    permission->setProperty("missing", false);
    press(window, "Do not erase");
    expect("choose", "", "Declining leaves the drive alone");

    press(window, "Download and write");
    press(window, "Erase and write");
    expect("download", "download write", "The confirmed drive waits for the download");
    press(window, "Cancel");
    expect("choose", "cancel", "Cancelling a download is done at once");
    if (drive->property("restoreStatus").toInt() != 1)
        qFatal("A cancelled download does not change what is on the drive");

    press(window, "Download and write");
    press(window, "Erase and write");
    mock->setProperty("calls", QString());
    status(5);
    drive->setProperty("restoreStatus", 0);
    press(window, "Cancel");
    expect("write", "", "Stopping the writing needs a confirmation");
    press(window, "Continue");
    expect("write", "", "Continue changes nothing");
    window->close();
    if (!window->isVisible() || !window->property("cancelling").toBool())
        qFatal("Closing the window while writing must ask first");
    press(window, "Stop");
    expect("choose", "cancel", "Stop cancels the writing");
    if (drive->property("restoreStatus").toInt() != 1)
        qFatal("A half-written drive must be offered for restoring");

    press(window, "Download and write");
    press(window, "Erase and write");
    mock->setProperty("calls", QString());
    status(5);
    status(10);
    press(window, "Try again");
    expect("ask", "", "Another attempt to write asks again");
    press(window, "Do not erase");

    press(window, "Download and write");
    press(window, "Erase and write");
    mock->setProperty("calls", QString());
    status(6);
    status(7);
    press(window, "Finish");
    expect("choose", "", "Finish leads back to the choice");

    QObject *releases = mock->property("releases").value<QObject *>();
    releases->setProperty("localFile", QVariantMap{{"iso", "/home/user/windows.iso"}});
    releases->setProperty("localFileStartsFromUsb", false);
    window->setProperty("choiceKey", "local");
    expect("unusable", "", "An image that cannot start is recognised");
    QMetaObject::invokeMethod(window, "ask");
    expect("unusable", "", "No drive is erased for it");
    window->setProperty("choiceKey", "");
    releases->setProperty("localFileStartsFromUsb", true);
    expect("choose", "", "Another choice is possible at once");

    const auto askRestore = [&] {
        QMetaObject::invokeMethod(window, "askRestore", Q_ARG(QVariant, QVariant::fromValue(drive)));
    };
    askRestore();
    expect("restoreAsk", "", "Nothing may be restored before it is confirmed");
    press(window, "Do not erase");
    expect("choose", "", "Declining leaves the drive alone");
    askRestore();
    press(window, "Erase and restore");
    expect("restoring", "restore", "The confirmed drive is restored");
    drive->setProperty("restoreStatus", 3);
    expect("restoreFailed", "", "A failure is shown");
    press(window, "Try again");
    expect("restoreAsk", "", "Another attempt to restore asks again");
    press(window, "Erase and restore");
    mock->setProperty("calls", QString());
    drive->setProperty("restoreStatus", 4);
    expect("restored", "", "Success is shown");
    press(window, "Finish");
    expect("choose", "", "Finish leads back to the choice");
    drive->setProperty("restoreStatus", 1);
}

struct State {
    const char *name;
    bool running;
    int status; // Units.DownloadStatus
    const char *flag; // property of the window that is set for this state
};
const State states[]{
    {"choose", false, 0, nullptr},
    {"nodrive", false, 0, nullptr},
    {"offline", false, 0, nullptr},
    {"ask", false, 0, "asking"},
    {"permission", false, 0, "asking"},
    {"download", true, 1, nullptr},
    {"reconnecting", true, 1, nullptr},
    {"paused", true, 11, nullptr},
    {"verify", true, 2, nullptr},
    {"write", true, 5, nullptr},
    {"stop", true, 5, "cancelling"},
    {"check", true, 6, nullptr},
    {"done", true, 7, nullptr},
    {"downloadFailed", true, 9, nullptr},
    {"failed", true, 10, nullptr},
    {"restoreAsk", false, 0, "restoring"},
    // an image that is not Ro-ASD
    {"otherChoose", false, 0, nullptr},
    {"otherWrite", true, 5, nullptr},
    {"otherDone", true, 7, nullptr},
    {"unusable", false, 0, nullptr},
    {"windows", false, 0, nullptr},
};
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    if (QQuickStyle::name().isEmpty())
        QQuickStyle::setStyle(QStringLiteral("Fusion"));
    const QString only = argc == 3 ? QString::fromLocal8Bit(argv[1]) : QString();
    const QString pictures = argc == 3 ? QString::fromLocal8Bit(argv[2]) : QString();

    const QList<std::pair<QString, double>> drives{
        {QStringLiteral("Kingston DataTraveler 3.0 (62.0 GB)"), 62e9},
        {QStringLiteral("Western Digital My Passport Ultra Portable External Storage 25E2 (2000.4 GB)"), 2000e9},
    };

    int failures = 0;
    for (const QString &file : QDir(QStringLiteral(":/translations")).entryList({QStringLiteral("*.qm")}) + QStringList{QStringLiteral("en.qm")}) {
        const QString language = file.chopped(3);
        if (!only.isEmpty() && language != only)
            continue;
        QTranslator translator;
        if (language != "en") {
            if (!translator.load(QStringLiteral(":/translations/") + file))
                qFatal("Cannot load %s", qPrintable(file));
            app.installTranslator(&translator);
        }
        for (const bool dark : {false, true}) {
            if (dark && pictures.isEmpty())
                continue; // the colours do not change the layout
            const auto &drive = drives.at(0);
            QQmlApplicationEngine engine;
            QQmlComponent component(&engine);
            component.setData(mocks, QUrl());
            QObject *mock = component.createWithInitialProperties({{"driveName", drive.first}, {"driveSize", drive.second}}, engine.rootContext());
            if (!mock)
                qFatal("%s", qPrintable(component.errorString()));
            mock->setParent(&engine);
            for (const char *name : {"drives", "releases", "downloadManager", "writePermission"})
                engine.rootContext()->setContextProperty(name, mock->property(name).value<QObject *>());
            engine.rootContext()->setContextProperty("portalFileDialog", mock->property("portal").value<QObject *>());
            engine.rootContext()->setContextProperty("appearance", QVariantMap{{"dark", dark}, {"animated", false}});
            engine.rootContext()->setContextProperty("mediawriterVersion", "test");
            engine.load(QUrl(QStringLiteral("qrc:/qml/main.qml")));
            auto *window = engine.rootObjects().isEmpty() ? nullptr : qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
            if (!window)
                qFatal("main.qml did not load");
            QObject *releases = mock->property("releases").value<QObject *>();
            QObject *variant = mock->property("variant").value<QObject *>();
            const QSize normal(900, 580);

            if (language == "en" && pictures.isEmpty()) {
                app.processEvents();
                checkFlow(window, mock);
            }

            if (!pictures.isEmpty()) {
                const auto settle = [&] {
                    QElapsedTimer clock;
                    clock.start();
                    while (clock.elapsed() < 400)
                        app.processEvents();
                };
                const auto grab = [&](const char *name) {
                    settle();
                    window->grabWindow().save(QStringLiteral("%1/%2-%3-%4.png").arg(pictures, language, dark ? "dark" : "light", QLatin1String(name)));
                };
                window->resize(normal);
                if (QObject *menu = window->findChild<QObject *>("moreMenu")) {
                    QMetaObject::invokeMethod(window->findChild<QObject *>("moreButton"), "click");
                    grab("menu");
                    QMetaObject::invokeMethod(menu, "close");
                }
                if (QObject *about = window->findChild<QObject *>("aboutDialog")) {
                    QMetaObject::invokeMethod(about, "open");
                    grab("about");
                    QMetaObject::invokeMethod(about, "close");
                }
                settle();
            }

            for (int round = 0; round < (pictures.isEmpty() ? 2 : 1); ++round) {
                window->resize(round ? QSize(760, 470) : normal);
                mock->setProperty("driveName", drives.at(round).first);
                mock->setProperty("driveSize", drives.at(round).second);
                for (const State &state : states) {
                    const QByteArray name(state.name);
                    for (const char *flag : {"asking", "cancelling", "restoring", "running"})
                        window->setProperty(flag, false);
                    const bool other = name.startsWith("other") || name == "unusable" || name == "windows";
                    const char *image = name == "windows" ? "/home/user/Windows11.iso" : name == "unusable" ? "/home/user/backup-2019.iso" : "/home/user/debian-live-13.2.0-amd64-kde.iso";
                    mock->setProperty("plugged", name != "nodrive");
                    mock->property("writePermission").value<QObject *>()->setProperty("missing", name == "permission");
                    releases->setProperty("localFileStartsFromUsb", name != "unusable" && name != "windows");
                    releases->setProperty("localFileIsWindows", name == "windows");
                    releases->setProperty("localFile", QVariantMap{{"iso", other ? image : ""}});
                    window->setProperty("choiceKey", other ? "local" : "");
                    releases->setProperty("available", name != "offline");
                    releases->setProperty("catalogError",
                                          name == "offline" ? QCoreApplication::translate("ReleaseManager", "The Ro-ASD release server cannot be reached right now. Your internet connection is working; try again later.") : QString());
                    variant->setProperty("status", state.status);
                    variant->setProperty("reconnecting", name == "reconnecting");
                    variant->setProperty("errorString", name.endsWith("ailed") ? QCoreApplication::translate("WriteJob", "The data read back from the drive does not match the image. Your drive is probably damaged.") : QString());
                    window->setProperty("withDownload", true);
                    window->setProperty("target",
                                        name == "choose" || name == "otherChoose" || name == "unusable" || name == "windows" || name == "nodrive" || name == "offline" ? QVariant::fromValue<QObject *>(nullptr) : mock->property("drive"));
                    window->setProperty("running", state.running);
                    if (state.flag)
                        window->setProperty(state.flag, true);
                    const QString expected = name == "reconnecting" ? QStringLiteral("download")
                        : name == "stop" || name == "otherWrite"    ? QStringLiteral("write")
                        : name == "otherDone"                       ? QStringLiteral("done")
                        : name == "windows"                         ? QStringLiteral("unusable")
                        : name == "otherChoose"                     ? QStringLiteral("choose")
                                                                    : QString::fromLatin1(name);
                    app.processEvents();
                    app.processEvents();
                    if (window->property("phase").toString() != expected) {
                        qWarning("%s: the window is in state %s", state.name, qPrintable(window->property("phase").toString()));
                        ++failures;
                    }
                    const QObject *box = window->findChild<QObject *>("sourceBox");
                    if (other && (!box->property("displayText").toString().contains(QFileInfo(QLatin1String(image)).fileName()) || box->property("currentIndex") != window->property("choiceIndex"))) {
                        qWarning("%s: the box shows \"%s\" instead of the chosen file", state.name, qPrintable(box->property("displayText").toString()));
                        ++failures;
                    }
                    failures += check(window, language + ", " + QLatin1String(name) + (round ? ", small" : ""));
                    if (!pictures.isEmpty()) {
                        QElapsedTimer clock;
                        clock.start();
                        while (clock.elapsed() < 150)
                            app.processEvents();
                        window->grabWindow().save(QStringLiteral("%1/%2-%3-%4.png").arg(pictures, language, dark ? "dark" : "light", QLatin1String(name)));
                    }
                }
            }
        }
        app.removeTranslator(&translator);
    }
    return failures ? 1 : 0;
}
