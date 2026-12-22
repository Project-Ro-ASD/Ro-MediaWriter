// SPDX-License-Identifier: GPL-2.0-or-later
#include "writepermission.h"

#include <QClipboard>
#include <QDesktopServices>
#include <QDir>
#include <QGuiApplication>
#include <QUrl>

#ifdef _WIN32
#include <windows.h>

#include <string>

namespace
{
// The second one is what an administrator set for the whole organization.
const std::wstring places[]{
    L"SOFTWARE\\Microsoft\\Windows Defender\\Windows Defender Exploit Guard\\Controlled Folder Access",
    L"SOFTWARE\\Policies\\Microsoft\\Windows Defender\\Windows Defender Exploit Guard\\Controlled Folder Access",
};

bool isOn(const std::wstring &place)
{
    DWORD mode = 0;
    DWORD size = sizeof(mode);
    if (RegGetValueW(HKEY_LOCAL_MACHINE, place.c_str(), L"EnableControlledFolderAccess", RRF_RT_REG_DWORD, nullptr, &mode, &size) != ERROR_SUCCESS)
        return false;
    // 1: block, 3: block writing to disks only; the others are off and "only report"
    return mode == 1 || mode == 3;
}

// Every allowed program is a value named after its path.
bool lists(const std::wstring &place, const QString &program)
{
    HKEY key;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, (place + L"\\AllowedApplications").c_str(), 0, KEY_QUERY_VALUE, &key) != ERROR_SUCCESS)
        return false;
    bool found = false;
    std::wstring name(16384, L'\0');
    for (DWORD index = 0; !found; ++index) {
        DWORD length = DWORD(name.size());
        if (RegEnumValueW(key, index, name.data(), &length, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS)
            break;
        found = QString::fromWCharArray(name.data(), length).compare(program, Qt::CaseInsensitive) == 0;
    }
    RegCloseKey(key);
    return found;
}
}
#endif

bool windowsBlocksWriting(const QString &program)
{
#ifdef _WIN32
    const QString path = QDir::toNativeSeparators(QDir::cleanPath(program));
    bool on = false;
    for (const std::wstring &place : places) {
        if (lists(place, path))
            return false;
        on = on || isOn(place);
    }
    return on;
#else
    Q_UNUSED(program)
    return false;
#endif
}

WritePermission::WritePermission(QObject *parent)
    : QObject(parent)
    , m_helper(QDir::toNativeSeparators(QCoreApplication::applicationDirPath() + "/helper.exe"))
{
    refresh();
    // The user comes back from the settings.
    connect(qGuiApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
        if (state == Qt::ApplicationActive)
            refresh();
    });
}

bool WritePermission::missing() const
{
    return m_missing;
}

void WritePermission::refresh()
{
    const bool missing = windowsBlocksWriting(m_helper);
    if (m_missing == missing)
        return;
    m_missing = missing;
    Q_EMIT missingChanged();
}

void WritePermission::openSettings()
{
    QGuiApplication::clipboard()->setText(m_helper);
    QDesktopServices::openUrl(QUrl(QStringLiteral("windowsdefender://allowappthroughfolder")));
}
