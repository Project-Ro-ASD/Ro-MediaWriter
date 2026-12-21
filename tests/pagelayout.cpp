// SPDX-License-Identifier: GPL-2.0-or-later
// Loads the real main.qml with mock drives and releases and checks that the page buttons stay
// inside the window for every translation, however long the name of a connected drive is.
#include <QApplication>
#include <QDir>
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
    property QtObject drives: QtObject {
        property var restoreableDrives: [{ name: mocks.driveName, restoreStatus: 1, progress: { ratio: 0 } }]
        property int length: 1
        property var selected: null
    }
    property QtObject releases: QtObject {
        property var official: ({ versions: [], versionIndex: 0 })
        property var testing: official
        property var variant: null
        property var selected: null
        property int selectedIndex: 0
        property bool teamTesting: true
        property bool beingUpdated: false
        property string catalogError: "x ".repeat(120)
    }
}
)";

QVariantMap colors()
{
    QVariantMap map;
    for (const char *role : {"window", "base", "alternateBase", "button", "brightText", "toolTipBase", "highlightedText", "light", "midlight"})
        map.insert(role, QColor(Qt::white));
    for (const char *role : {"windowText", "text", "buttonText", "placeholderText", "toolTipText", "highlight", "accent", "link", "linkVisited", "mid", "dark", "shadow"})
        map.insert(role, QColor(Qt::black));
    return map;
}

QQuickItem *findVisible(QQuickItem *root, const QString &name)
{
    if (!root->isVisible())
        return nullptr;
    if (root->objectName() == name)
        return root;
    const auto children = root->childItems();
    for (QQuickItem *child : children) {
        if (QQuickItem *found = findVisible(child, name))
            return found;
    }
    return nullptr;
}

// Returns how many buttons are missing or outside the window.
int checkPage(QQuickWindow *window, const QString &what)
{
    int failures = 0;
    for (const char *name : {"previousButton", "nextButton"}) {
        const QQuickItem *button = findVisible(window->contentItem(), QLatin1String(name));
        if (!button) {
            qWarning("%s: %s is missing", qPrintable(what), name);
            ++failures;
            continue;
        }
        const QRectF box = button->mapRectToScene(QRectF(0, 0, button->width(), button->height()));
        if (box.left() < 0 || box.top() < 0 || box.right() > window->width() || box.bottom() > window->height() || box.isEmpty()) {
            qWarning("%s: %s spans x %.0f-%.0f, y %.0f-%.0f in a %dx%d window", qPrintable(what), name, box.left(), box.right(), box.top(), box.bottom(), window->width(), window->height());
            ++failures;
        }
    }
    return failures;
}
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    if (QQuickStyle::name().isEmpty())
        QQuickStyle::setStyle(QStringLiteral("Fusion"));

    const QStringList names{
        QStringLiteral("USB (8.0 GB)"),
        QStringLiteral("Kingston DataTraveler 3.0 (15.6 GB)"),
        QStringLiteral("Western Digital My Passport Ultra Portable External Storage 25E2 (2000.4 GB)"),
    };
    const QVariantMap theme{{"active", true}, {"colors", colors()}, {"disabledColors", colors()}};

    int failures = 0;
    for (const QString &file : QDir(QStringLiteral(":/translations")).entryList({QStringLiteral("*.qm")}) + QStringList{QString()}) {
        QTranslator translator;
        if (!file.isEmpty()) {
            if (!translator.load(QStringLiteral(":/translations/") + file))
                qFatal("Cannot load %s", qPrintable(file));
            app.installTranslator(&translator);
        }
        for (const QString &name : names) {
            QQmlApplicationEngine engine;
            QQmlComponent component(&engine);
            component.setData(mocks, QUrl());
            QObject *mock = component.createWithInitialProperties({{"driveName", name}}, engine.rootContext());
            if (!mock)
                qFatal("%s", qPrintable(component.errorString()));
            mock->setParent(&engine);
            engine.rootContext()->setContextProperty("drives", mock->property("drives").value<QObject *>());
            engine.rootContext()->setContextProperty("releases", mock->property("releases").value<QObject *>());
            engine.rootContext()->setContextProperty("roTheme", theme);
            engine.rootContext()->setContextProperty("mediawriterVersion", "test");
            engine.rootContext()->setContextProperty("downloadManager", QVariant());
            engine.rootContext()->setContextProperty("portalFileDialog", QVariant());
            engine.load(QUrl(QStringLiteral("qrc:/qml/main.qml")));
            auto *window = engine.rootObjects().isEmpty() ? nullptr : qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
            if (!window)
                qFatal("main.qml did not load");
            for (int i = 0; i < 5; ++i)
                app.processEvents();
            const QString what = (file.isEmpty() ? QStringLiteral("en") : file) + ", " + name;
            failures += checkPage(window, what);
            if (argc == 3 && what.startsWith(QString::fromLocal8Bit(argv[1])))
                window->grabWindow().save(QStringLiteral("%1/%2-%3.png").arg(QString::fromLocal8Bit(argv[2])).arg(QString::fromLocal8Bit(argv[1])).arg(names.indexOf(name)));
        }
        app.removeTranslator(&translator);
    }
    return failures ? 1 : 0;
}
