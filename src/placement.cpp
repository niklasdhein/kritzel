#include "placement.h"

#include <QGuiApplication>
#include <QScreen>
#include <QSettings>
#include <QWindow>
#include <algorithm>

Placement::Placement(const QString &settingsFile, QObject *parent) : QObject(parent), m_settingsFile(settingsFile) {}

void Placement::setWindow(QWindow *window, Apply apply) {
    m_window = window;
    m_apply = std::move(apply);
}

QSize Placement::screenSize() const {
    QScreen *screen = m_window && m_window->screen() ? m_window->screen() : QGuiApplication::primaryScreen();
    return screen ? screen->geometry().size() : QSize(1920, 1080);
}

QRect Placement::fit(QRect wanted, const QSize &screen) {
    const int width = std::clamp(wanted.width(), std::min(MinimumSize.width(), screen.width()), screen.width());
    const int height = std::clamp(wanted.height(), std::min(MinimumSize.height(), screen.height()), screen.height());
    const int x = std::clamp(wanted.x(), 0, screen.width() - width);
    const int y = std::clamp(wanted.y(), 0, screen.height() - height);
    return QRect(x, y, width, height);
}

QRect Placement::centered(const QSize &size, const QSize &screen) {
    return fit(QRect(QPoint((screen.width() - size.width()) / 2, (screen.height() - size.height()) / 2), size), screen);
}

void Placement::restore() {
    const QSize screen = screenSize();
    QSettings settings = m_settingsFile.isEmpty() ? QSettings("kritzel", "kritzel")
                                                  : QSettings(m_settingsFile, QSettings::IniFormat);
    const QRect saved = settings.value("pad/geometry").toRect();
    setGeometry(saved.isValid() ? fit(saved, screen) : centered(DefaultSize, screen));
}

void Placement::save() {
    QSettings settings = m_settingsFile.isEmpty() ? QSettings("kritzel", "kritzel")
                                                  : QSettings(m_settingsFile, QSettings::IniFormat);
    settings.setValue("pad/geometry", m_geometry);
}

void Placement::beginMove(qreal x, qreal y) {
    m_start = m_geometry;
    m_pressed = m_geometry.topLeft() + QPoint(qRound(x), qRound(y));
}

void Placement::moveTo(qreal x, qreal y) {
    const QPoint pointer = m_geometry.topLeft() + QPoint(qRound(x), qRound(y));
    setGeometry(fit(m_start.translated(pointer - m_pressed), screenSize()));
}

void Placement::beginResize(qreal x, qreal y) { beginMove(x, y); }

void Placement::resizeTo(qreal x, qreal y) {
    const QPoint delta = m_geometry.topLeft() + QPoint(qRound(x), qRound(y)) - m_pressed;
    setGeometry(fit(QRect(m_start.topLeft(), m_start.size() + QSize(delta.x(), delta.y())), screenSize()));
}

void Placement::setGeometry(const QRect &geometry) {
    if (geometry == m_geometry)
        return;
    m_geometry = geometry;
    if (m_apply)
        m_apply(geometry);
    emit geometryChanged();
}
