#include "sheet.h"

#include <QPainter>
#include <QPainterPath>

#include "theme.h"

namespace app {

Sheet::Sheet(QWidget* parent) : QWidget(parent) {}

void Sheet::paintEvent(QPaintEvent*) {
    const Theme& t = theme();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF page = QRectF(rect()).adjusted(14, 6, -10, -10);

    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, 40));
    p.drawRoundedRect(page.translated(3, 4), 10, 10);
    p.setBrush(t.card);
    p.drawRoundedRect(page.translated(5, 5), 10, 10);  // a folha de baixo
    p.setBrush(t.paper);
    p.drawRoundedRect(page, 10, 10);

    p.save();
    QPainterPath clip;
    clip.addRoundedRect(page, 10, 10);
    p.setClipPath(clip);
    p.setPen(QPen(t.grid, 1));
    for (int y = int(page.top()) + 22; y < page.bottom(); y += 22) p.drawLine(int(page.left()), y, int(page.right()), y);
    for (int x = int(page.left()) + 22; x < page.right(); x += 22) p.drawLine(x, int(page.top()), x, int(page.bottom()));
    p.setPen(QPen(t.margin, 2));
    p.drawLine(int(page.left()) + 52, int(page.top()), int(page.left()) + 52, int(page.bottom()));
    p.restore();

    // argolas
    for (double y = page.top() + 24; y < page.bottom() - 20; y += 44) {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, 90));
        p.drawEllipse(QPointF(page.left() + 16, y + 6), 6, 6);
        QPainterPath ring(QPointF(page.left() + 16, y + 5));
        ring.cubicTo(page.left() + 5, y - 7, page.left() - 12, y - 4, page.left() - 10, y + 5);
        ring.cubicTo(page.left() - 8, y + 12, page.left() + 4, y + 14, page.left() + 14, y + 8);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor("#858b96"), 4, Qt::SolidLine, Qt::RoundCap));
        p.drawPath(ring);
        p.setPen(QPen(QColor("#eef0f4"), 1.3, Qt::SolidLine, Qt::RoundCap));
        p.drawPath(ring.translated(0.5, -0.5));
    }
}

}  // namespace app
