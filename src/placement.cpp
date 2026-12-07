#include "placement.h"

#include <QGuiApplication>
#include <QMouseEvent>
#include <QScreen>
#include <QSettings>
#include <QWindow>
#include <algorithm>

Placement::Placement(const QString &settingsFile, QObject *parent) : QObject(parent), m_settingsFile(settingsFile) {}

void Placement::setWindow(QWindow *window, Apply apply) {
    if (m_window)
        m_window->removeEventFilter(this);
    m_window = window;
    if (m_window)
        m_window->installEventFilter(this);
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
    m_origin = m_geometry.topLeft();
    m_touchDrag = m_touch;
    m_pressed = m_origin + QPoint(qRound(x), qRound(y));
}

void Placement::moveTo(qreal x, qreal y) {
    const QPoint pointer = m_origin + QPoint(qRound(x), qRound(y));
    setGeometry(fit(m_start.translated(pointer - m_pressed), screenSize()));
}

void Placement::beginResize(qreal x, qreal y) { beginMove(x, y); }

void Placement::endResize() { save(); }

QRect Placement::windowGeometry() const {
    return QRect(m_geometry.topLeft(), m_geometry.size().expandedTo(m_windowSize));
}

void Placement::apply() {
    if (m_apply)
        m_apply(windowGeometry(), QRect(QPoint(0, 0), m_geometry.size()));
}

void Placement::resizeTo(qreal x, qreal y) {
    const QPoint delta = m_origin + QPoint(qRound(x), qRound(y)) - m_pressed;
    setGeometry(fit(QRect(m_start.topLeft(), m_start.size() + QSize(delta.x(), delta.y())), screenSize()));
}

void Placement::presented() {
    if (!m_touchDrag)
        m_origin = m_geometry.topLeft();
}

bool Placement::eventFilter(QObject *, QEvent *event) {
    switch (event->type()) {
    case QEvent::TouchBegin:
        m_touch = true;
        break;
    case QEvent::TabletPress:
        m_touch = false;
        break;
    case QEvent::MouseButtonPress:
        // A press Qt made up from a touch or pen keeps what that one said.
        if (static_cast<QMouseEvent *>(event)->source() == Qt::MouseEventNotSynthesized)
            m_touch = false;
        break;
    default:
        break;
    }
    return false;
}

void Placement::setGeometry(const QRect &geometry) {
    if (geometry == m_geometry)
        return;
    m_geometry = geometry;
    m_windowSize = m_windowSize.expandedTo(geometry.size());
    apply();
    emit geometryChanged();
}
