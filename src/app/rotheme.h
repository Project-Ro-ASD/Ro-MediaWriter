// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QColor>
#include <QObject>
#include <QVariantMap>

class QGuiApplication;

// On Ro-ASD (a KDE Plasma session) the system draws the app: Ro-Style and the Ro colour
// scheme come from Plasma, nothing is forced. Elsewhere (Windows, other desktops) the app
// uses the Fusion style with the Ro palette embedded from Ro-Theme, light or dark as the
// system prefers. RO_MEDIAWRITER_THEME=system|ro|ro-light|ro-dark overrides the choice
// (for testing).
//
// Qt Quick's Fusion style ignores QGuiApplication::palette(), so main.qml binds the window
// palette to `colors` (QML palette role -> colour). With the system theme `colors` mirrors
// the system palette and follows its changes, so nothing is overridden on Ro-ASD.
// (Assigning the palette from JavaScript after the window is created crashed Qt 6.11 in
// QQuickApplicationWindowPrivate::updateChildrenPalettes; bindings do not.)
class RoTheme : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool active READ active CONSTANT)
    Q_PROPERTY(bool dark READ dark NOTIFY colorsChanged)
    // Success and danger: QPalette has no such roles, so they come from the Ro colours in both cases.
    Q_PROPERTY(QColor positive READ positive NOTIFY colorsChanged)
    Q_PROPERTY(QColor negative READ negative NOTIFY colorsChanged)
    // False when the desktop's animations are turned off.
    Q_PROPERTY(bool animated READ animated NOTIFY colorsChanged)
    Q_PROPERTY(QVariantMap colors READ colors NOTIFY colorsChanged)
    Q_PROPERTY(QVariantMap disabledColors READ disabledColors NOTIFY colorsChanged)

public:
    // Must run before the QML engine is created.
    explicit RoTheme(QGuiApplication &app);
    bool eventFilter(QObject *watched, QEvent *event) override;

    bool active() const;
    bool dark() const;
    QColor positive() const;
    QColor negative() const;
    bool animated() const;
    QVariantMap colors() const;
    QVariantMap disabledColors() const;

Q_SIGNALS:
    void colorsChanged();

private:
    void load();
    void loadSystem();
    QColor token(const char *name) const;

    bool m_active{false};
    QVariantMap m_colors;
    QVariantMap m_disabledColors;
};
