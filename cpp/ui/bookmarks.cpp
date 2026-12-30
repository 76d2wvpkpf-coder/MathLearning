#include "bookmarks.h"

#include <QEasingCurve>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>

#include "theme.h"

namespace app {

Bookmarks::Bookmarks(QWidget* parent) : QWidget(parent) {
    setMouseTracking(true);
    slide_.setStartValue(0.0);
    slide_.setEndValue(1.0);
    slide_.setDuration(220);
    slide_.setEasingCurve(QEasingCurve::OutBack);
    connect(&slide_, &QVariantAnimation::valueChanged, this, [this] { update(); });
}

void Bookmarks::setItems(QVector<Item> items) {
    items_ = std::move(items);
    tops_.clear();
    int top = 4;
    for (int i = 0; i < items_.size(); ++i) {
        tops_.push_back(top);
        top += heightOf(i) + 4;
    }
    hovered_ = -1;
    setMinimumHeight(top + 16);
    update();
}

void Bookmarks::setCurrent(const QString& id) {
    current_ = id;
    update();
}

int Bookmarks::currentTop() const {
    for (int i = 0; i < items_.size(); ++i)
        if (items_[i].id == current_) return tops_[i];
    return 0;
}

int Bookmarks::at(const QPoint& point) const {
    for (int i = 0; i < items_.size(); ++i)
        if (!items_[i].id.isEmpty() && rectOf(i).contains(point)) return i;
    return -1;
}

void Bookmarks::hover(int index) {
    if (index == hovered_) return;
    hovered_ = index;
    setCursor(index < 0 ? Qt::ArrowCursor : Qt::PointingHandCursor);
    slide_.stop();
    slide_.start();
}

void Bookmarks::mouseMoveEvent(QMouseEvent* event) { hover(at(event->position().toPoint())); }
void Bookmarks::leaveEvent(QEvent*) { hover(-1); }
void Bookmarks::mousePressEvent(QMouseEvent* event) {
    const int index = at(event->position().toPoint());
    if (index >= 0 && chosen) chosen(items_[index].id);
}

void Bookmarks::paintEvent(QPaintEvent* event) {
    const Theme& t = theme();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    for (int i = 0; i < items_.size(); ++i) {
        const Item& item = items_[i];
        const QRect row = rectOf(i);
        if (!row.intersects(event->rect())) continue;
        QFont f = font();
        if (item.id.isEmpty()) {
            f.setPixelSize(17);
            f.setBold(true);
            // encolhe os títulos compridos até caberem
            while (f.pixelSize() > 12 && QFontMetrics(f).horizontalAdvance(item.label) > row.width() - 22) f.setPixelSize(f.pixelSize() - 1);
            p.setFont(f);
            const QColor ink = t.night ? QColor("#e2d3ac") : t.ink;
            p.setPen(ink);
            p.drawText(row.adjusted(14, 8, -8, -6), Qt::AlignLeft | Qt::AlignBottom, item.label);
            QColor dash = ink;
            dash.setAlpha(100);
            p.setPen(QPen(dash, 2, Qt::DashLine));
            p.drawLine(row.left() + 12, row.bottom() - 2, row.right() - 10, row.bottom() - 2);
            continue;
        }
        const bool current = item.id == current_;
        const double shift = current ? 0 : i == hovered_ ? 14 - 9 * slide_.currentValue().toDouble() : 14;
        const QRectF r = QRectF(row).adjusted(6 + shift, 0, shift, 0);
        QPainterPath ribbon(r.topLeft());
        ribbon.lineTo(r.topRight());
        ribbon.lineTo(r.bottomRight());
        ribbon.lineTo(r.bottomLeft());
        ribbon.lineTo(r.left() + 13, r.center().y());
        ribbon.closeSubpath();
        const QColor base = current ? QColor::fromHslF(item.hue / 360.0, t.night ? .40 : .62, t.night ? .34 : .40)
                                    : QColor::fromHslF(item.hue / 360.0, t.night ? .38 : .78, t.night ? .68 : .84);
        QLinearGradient shine(r.topLeft(), r.bottomLeft());
        shine.setColorAt(0, base.lighter(108));
        shine.setColorAt(.45, base);
        shine.setColorAt(1, base.darker(current ? 118 : 106));
        p.fillPath(ribbon.translated(1, 2), QColor(0, 0, 0, 35));
        p.fillPath(ribbon, shine);
        // o pesponto da fita
        p.setPen(QPen(current ? QColor(255, 255, 255, 170) : QColor::fromHslF(item.hue / 360.0, .55, .45, .55), 1, Qt::DashLine));
        p.drawLine(QPointF(r.left() + 20, r.top() + 3), QPointF(r.right(), r.top() + 3));
        p.drawLine(QPointF(r.left() + 20, r.bottom() - 3), QPointF(r.right(), r.bottom() - 3));
        f.setPixelSize(15);
        p.setFont(f);
        p.setPen(current ? QColor(Qt::white) : t.ink);
        QRectF text = r.adjusted(24, 0, -6 - shift, 0);
        if (!item.score.isEmpty()) {
            QFont tiny = f;
            tiny.setPixelSize(11);
            p.setFont(tiny);
            p.drawText(text, Qt::AlignRight | Qt::AlignVCenter, item.score);
            text.setRight(text.right() - QFontMetrics(tiny).horizontalAdvance(item.score) - 6);
            p.setFont(f);
        }
        p.drawText(text, Qt::AlignLeft | Qt::AlignVCenter,
                   QFontMetrics(f).elidedText(item.label, Qt::ElideRight, int(text.width())));
    }
}

}  // namespace app
