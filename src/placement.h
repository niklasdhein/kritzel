#pragma once

#include <QObject>
#include <QPointer>
#include <QRect>
#include <QSize>
#include <functional>

class QWindow;

// Where the floating writing pad sits on the screen and how big it is. The
// pad is a layer-shell surface (so it never takes keyboard focus), which the
// compositor cannot move or resize for us: the pad drags and resizes itself
// through this object, and the last place is remembered for the next time.
class Placement : public QObject {
    Q_OBJECT
    Q_PROPERTY(QRect geometry READ geometry NOTIFY geometryChanged)

public:
    // Puts the window at a rectangle in screen coordinates.
    using Apply = std::function<void(const QRect &)>;

    static constexpr QSize DefaultSize{900, 300};
    static constexpr QSize MinimumSize{460, 200};

    explicit Placement(const QString &settingsFile = {}, QObject *parent = nullptr);

    QRect geometry() const { return m_geometry; }
    // The window to place, and how to put it somewhere.
    void setWindow(QWindow *window, Apply apply);

    // Restores the remembered place, or centers the pad on first use.
    void restore();

    // Called while dragging: the pointer is given in window coordinates, and
    // the pad follows it by the distance moved since begin().
    Q_INVOKABLE void beginMove(qreal x, qreal y);
    Q_INVOKABLE void moveTo(qreal x, qreal y);
    Q_INVOKABLE void beginResize(qreal x, qreal y);
    Q_INVOKABLE void resizeTo(qreal x, qreal y);
    // Remembers where the pad is now.
    Q_INVOKABLE void save();

    // Keeps a rectangle inside the screen and no smaller than the minimum.
    static QRect fit(QRect wanted, const QSize &screen);
    static QRect centered(const QSize &size, const QSize &screen);

signals:
    void geometryChanged();

private:
    QSize screenSize() const;
    void setGeometry(const QRect &geometry);

    QPointer<QWindow> m_window;
    Apply m_apply;
    QString m_settingsFile;
    QRect m_geometry;
    QRect m_start;
    QPoint m_pressed;
};
