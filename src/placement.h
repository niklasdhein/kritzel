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
    // Puts the window at a rectangle in screen coordinates; the pad covers
    // the given part of it, in window coordinates, and only that takes input.
    using Apply = std::function<void(const QRect &window, const QRect &pad)>;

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
    // The compositor shows the pad at its new place: pointer positions from
    // now on are relative to it. Until then they still refer to the old place,
    // and reading them against the new one would move the pad twice as far.
    void presented();
    // Whether the pointer that holds the pad is a finger. Hyprland reports a
    // touch relative to where the pad was when the finger came down, for the
    // whole drag, so for touch the pad's later moves must not be added in.
    void setTouch(bool touch) { m_touch = touch; }
    // Ends a resize: the window shrinks to the pad, and the size is saved.
    Q_INVOKABLE void endResize();
    // Remembers where the pad is now.
    Q_INVOKABLE void save();
    // The window holding the pad. It never shrinks while the pad is open:
    // a smaller surface flickers in Hyprland, so the pad shrinks inside it
    // and the space it leaves is see-through and lets input pass.
    QRect windowGeometry() const;

    // Keeps a rectangle inside the screen and no smaller than the minimum.
    static QRect fit(QRect wanted, const QSize &screen);
    static QRect centered(const QSize &size, const QSize &screen);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void geometryChanged();

private:
    bool m_touch = false;
    bool m_touchDrag = false;
    QSize m_windowSize;
    QSize screenSize() const;
    void setGeometry(const QRect &geometry);
    void apply();

    QPointer<QWindow> m_window;
    Apply m_apply;
    QString m_settingsFile;
    QRect m_geometry;
    QPoint m_origin; // where the pad was shown when the pointer was read
    QRect m_start;
    QPoint m_pressed;
};
