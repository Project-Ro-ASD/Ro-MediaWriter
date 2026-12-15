// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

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
    Q_PROPERTY(QVariantMap colors READ colors NOTIFY colorsChanged)
    Q_PROPERTY(QVariantMap disabledColors READ disabledColors NOTIFY colorsChanged)

public:
    // Must run before the QML engine is created.
    explicit RoTheme(QGuiApplication &app);
    bool eventFilter(QObject *watched, QEvent *event) override;

    bool active() const;
    QVariantMap colors() const;
    QVariantMap disabledColors() const;

Q_SIGNALS:
    void colorsChanged();

private:
    void load();
    void loadSystem();

    bool m_active{false};
    QVariantMap m_colors;
    QVariantMap m_disabledColors;
};
