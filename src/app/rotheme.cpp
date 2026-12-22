// SPDX-License-Identifier: GPL-2.0-or-later
#include "rotheme.h"

#include "utilities.h"

#include <QApplication>
#include <QColor>
#include <QEvent>
#include <QFile>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPalette>
#include <QQuickStyle>
#include <QStyle>
#include <QStyleHints>

namespace
{
QString choice()
{
    return qEnvironmentVariable("RO_MEDIAWRITER_THEME");
}

bool useSystemTheme()
{
    if (choice() == QLatin1String("system"))
        return true;
    if (choice().startsWith(QLatin1String("ro")))
        return false;
#ifdef __linux__
    return qEnvironmentVariable("XDG_CURRENT_DESKTOP").split(QLatin1Char(':')).contains(QLatin1String("KDE"), Qt::CaseInsensitive);
#else
    return false;
#endif
}

bool prefersDark()
{
    if (choice() == QLatin1String("ro-dark"))
        return true;
    if (choice() == QLatin1String("ro-light"))
        return false;
    return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
}

// QML palette role -> Ro colour token. Roles follow the Ro colour scheme in Ro-Theme
// (window = bg, view = surface, button = bgAlt, selection = accent).
const std::pair<const char *, const char *> roles[] = {
    {"window", "bg"},
    {"windowText", "text"},
    {"base", "surface"},
    {"alternateBase", "bgAlt"},
    {"text", "text"},
    {"button", "bgAlt"},
    {"buttonText", "text"},
    {"brightText", "surface"},
    {"placeholderText", "textSecondary"},
    {"toolTipBase", "surface"},
    {"toolTipText", "text"},
    {"highlight", "accent"},
    {"highlightedText", "selectionText"},
    {"accent", "accent"},
    {"link", "link"},
    {"linkVisited", "visited"},
    {"light", "surface"},
    {"midlight", "bgAlt"},
    {"mid", "border"},
    {"dark", "controlBorder"},
    {"shadow", "controlBorder"},
};

const std::pair<const char *, const char *> disabledRoles[] = {
    {"windowText", "disabled"},
    {"text", "disabled"},
    {"buttonText", "disabled"},
    {"placeholderText", "disabled"},
    {"highlight", "border"},
};

const std::pair<const char *, QPalette::ColorRole> paletteRoles[] = {
    {"window", QPalette::Window},
    {"windowText", QPalette::WindowText},
    {"base", QPalette::Base},
    {"alternateBase", QPalette::AlternateBase},
    {"text", QPalette::Text},
    {"button", QPalette::Button},
    {"buttonText", QPalette::ButtonText},
    {"brightText", QPalette::BrightText},
    {"placeholderText", QPalette::PlaceholderText},
    {"toolTipBase", QPalette::ToolTipBase},
    {"toolTipText", QPalette::ToolTipText},
    {"highlight", QPalette::Highlight},
    {"highlightedText", QPalette::HighlightedText},
    {"accent", QPalette::Accent},
    {"link", QPalette::Link},
    {"linkVisited", QPalette::LinkVisited},
    {"light", QPalette::Light},
    {"midlight", QPalette::Midlight},
    {"mid", QPalette::Mid},
    {"dark", QPalette::Dark},
    {"shadow", QPalette::Shadow},
};
}

RoTheme::RoTheme(QGuiApplication &app)
    : QObject(&app)
    , m_active(!useSystemTheme())
{
    if (!m_active) {
        mDebug() << "Using the system theme";
        loadSystem();
        app.installEventFilter(this);
        return;
    }
    QQuickStyle::setStyle(QStringLiteral("Fusion"));
    load();
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, [this] {
        load();
        Q_EMIT colorsChanged();
    });
}

void RoTheme::load()
{
    QFile file(QStringLiteral(":/theme/ro-colors.json"));
    if (!file.open(QIODevice::ReadOnly)) {
        mWarning() << "Ro colours are missing from the resources";
        return;
    }
    const QJsonObject all = QJsonDocument::fromJson(file.readAll()).object();
    const bool dark = prefersDark();
    const QJsonObject tokens = all[dark ? QLatin1String("dark") : QLatin1String("light")].toObject();
    const auto color = [&tokens](const char *token) {
        return QColor::fromString(tokens[QLatin1String(token)].toString());
    };

    m_colors.clear();
    m_disabledColors.clear();
    for (const auto &[role, token] : roles)
        m_colors.insert(QLatin1String(role), color(token));
    for (const auto &[role, token] : disabledRoles)
        m_disabledColors.insert(QLatin1String(role), color(token));

    // The same palette for anything not drawn by Qt Quick (native file dialogs, widgets).
    QPalette palette;
    for (const auto &[role, paletteRole] : paletteRoles)
        palette.setColor(paletteRole, m_colors.value(QLatin1String(role)).value<QColor>());
    for (const auto &[role, paletteRole] : paletteRoles) {
        if (m_disabledColors.contains(QLatin1String(role)))
            palette.setColor(QPalette::Disabled, paletteRole, m_disabledColors.value(QLatin1String(role)).value<QColor>());
    }
    QGuiApplication::setPalette(palette);
    mDebug() << "Using the embedded Ro palette" << (dark ? "dark" : "light") << all["version"].toString();
}

void RoTheme::loadSystem()
{
    const QPalette palette = QGuiApplication::palette();
    m_colors.clear();
    m_disabledColors.clear();
    for (const auto &[role, paletteRole] : paletteRoles) {
        m_colors.insert(QLatin1String(role), palette.color(QPalette::Active, paletteRole));
        m_disabledColors.insert(QLatin1String(role), palette.color(QPalette::Disabled, paletteRole));
    }
}

bool RoTheme::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == qApp && event->type() == QEvent::ApplicationPaletteChange) {
        loadSystem();
        Q_EMIT colorsChanged();
    }
    return QObject::eventFilter(watched, event);
}

bool RoTheme::dark() const
{
    return m_colors.value(QStringLiteral("window")).value<QColor>().lightnessF() < 0.5;
}

QColor RoTheme::token(const char *name) const
{
    QFile file(QStringLiteral(":/theme/ro-colors.json"));
    if (!file.open(QIODevice::ReadOnly))
        return {};
    const QJsonObject all = QJsonDocument::fromJson(file.readAll()).object();
    return QColor::fromString(all[dark() ? QLatin1String("dark") : QLatin1String("light")][QLatin1String(name)].toString());
}

QColor RoTheme::positive() const
{
    return token("positive");
}

QColor RoTheme::negative() const
{
    return token("negative");
}

bool RoTheme::animated() const
{
    const QStyle *style = QApplication::style();
    return !style || style->styleHint(QStyle::SH_Widget_Animation_Duration) > 0;
}

bool RoTheme::active() const
{
    return m_active;
}

QVariantMap RoTheme::colors() const
{
    return m_colors;
}

QVariantMap RoTheme::disabledColors() const
{
    return m_disabledColors;
}
