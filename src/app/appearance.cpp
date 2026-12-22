// SPDX-License-Identifier: GPL-2.0-or-later
#include "appearance.h"

#include <QApplication>
#include <QPalette>
#include <QStyle>
#include <QStyleHints>

Appearance::Appearance(QObject *parent)
    : QObject(parent)
{
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, &Appearance::changed);
}

bool Appearance::dark() const
{
    const QString choice = qEnvironmentVariable("RO_MEDIAWRITER_THEME");
    if (choice == QLatin1String("dark") || choice == QLatin1String("light"))
        return choice == QLatin1String("dark");
    const Qt::ColorScheme scheme = QGuiApplication::styleHints()->colorScheme();
    if (scheme == Qt::ColorScheme::Unknown)
        return QGuiApplication::palette().color(QPalette::Window).lightnessF() < 0.5;
    return scheme == Qt::ColorScheme::Dark;
}

bool Appearance::animated() const
{
    const QStyle *style = QApplication::style();
    return !style || style->styleHint(QStyle::SH_Widget_Animation_Duration) > 0;
}
