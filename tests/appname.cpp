// SPDX-License-Identifier: GPL-2.0-or-later
// The name people see is functional and follows the system language ("Media Writer",
// "Medya Yazıcı"); the old brand name stays a search keyword. The app id does not change.
#include <QCoreApplication>
#include <QFile>
#include <QStringList>
#include <QTranslator>

namespace
{
void check(bool passed, const char *message)
{
    if (!passed)
        qFatal("%s", message);
}

QStringList lines(const QString &path)
{
    QFile file(path);
    check(file.open(QIODevice::ReadOnly | QIODevice::Text), "cannot read a data file");
    return QString::fromUtf8(file.readAll()).split('\n');
}
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    check(argc == 2, "usage: appname-test <source dir>");
    const QString source = QString::fromLocal8Bit(argv[1]);

    // window title and applicationDisplayName (main.cpp and main.qml share the context)
    QTranslator turkish;
    check(turkish.load(source + "/src/translations/tr.qm"), "cannot load tr.qm");
    check(turkish.translate("main", "Media Writer") == QStringLiteral("Medya Yazıcı"), "Turkish display name");
    check(turkish.translate("AboutDialog", "About Media Writer") == QStringLiteral("Medya Yazıcı Hakkında"), "Turkish About title");

    const QStringList desktop = lines(source + "/src/app/data/org.roasd.MediaWriter.desktop");
    check(desktop.contains("Name=Media Writer"), "desktop Name");
    check(desktop.contains(QStringLiteral("Name[tr]=Medya Yazıcı")), "desktop Name[tr]");
    for (const QString &line : desktop) {
        if (line.startsWith("Keywords=") || line.startsWith("Keywords[tr]="))
            check(line.contains(";Ro-MediaWriter;MediaWriter;"), "the old name is a search keyword");
        check(!line.startsWith("Name") || !line.contains("Ro-ASD"), "no Ro-ASD in the shown name");
    }

    const QStringList metainfo = lines(source + "/src/app/data/org.roasd.MediaWriter.metainfo.xml");
    check(metainfo.contains("\t<id>org.roasd.MediaWriter</id>"), "AppStream id unchanged");
    check(metainfo.contains("\t<name>Media Writer</name>"), "AppStream name");
    check(metainfo.contains(QStringLiteral("\t<name xml:lang=\"tr\">Medya Yazıcı</name>")), "AppStream Turkish name");

    return 0;
}
