#include "sheet.h"

#include <QPainter>
#include <QPainterPath>
#include <QPixmap>

#include "theme.h"

namespace app {

Sheet::Sheet(QWidget* parent) : QWidget(parent) {}

namespace {

void drawSheet(QPainter& p, const QRectF& area) {
    const Theme& t = theme();
    static const QPixmap grain(":/texturas/papel.png"), ring(":/texturas/argola.png"), leather(":/texturas/couro.png");
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    const QRectF page = sheetPage(area);
    p.setPen(Qt::NoPen);

    // a contracapa, com a sombra que deita na secretária
    const QRectF cover = page.adjusted(-8, -7, 13, 13);
    for (int i = 6; i > 0; --i) {
        p.setBrush(QColor(0, 0, 0, 16));
        p.drawRoundedRect(cover.adjusted(-i, -i, i, i).translated(3, 5), 10 + i, 10 + i);
    }
    p.setBrush(t.cover);
    p.drawRoundedRect(cover, 10, 10);
    p.setBrush(QBrush(leather));
    p.drawRoundedRect(cover, 10, 10);
    // o maço de folhas por baixo da que se lê
    for (int i = 6; i > 0; --i) {
        p.setBrush(i % 2 ? QColor(0xb9, 0xae, 0x98) : t.card);
        p.drawRoundedRect(page.translated(i, i), 7, 7);
    }
    p.setBrush(t.paper);
    p.drawRoundedRect(page, 7, 7);

    p.save();
    QPainterPath clip;
    clip.addRoundedRect(page, 7, 7);
    p.setClipPath(clip);
    p.setPen(QPen(t.grid, 1));
    for (int y = int(page.top()) + 22; y < page.bottom(); y += 22) p.drawLine(int(page.left()), y, int(page.right()), y);
    for (int x = int(page.left()) + 22; x < page.right(); x += 22) p.drawLine(x, int(page.top()), x, int(page.bottom()));
    p.setPen(QPen(t.margin, 2));
    p.drawLine(int(page.left()) + 52, int(page.top()), int(page.left()) + 52, int(page.bottom()));
    // a folha curva-se junto às argolas: sombra, depois um reflexo
    QLinearGradient spine(page.left(), 0, page.left() + 66, 0);
    spine.setColorAt(0, QColor(74, 50, 24, 48));
    spine.setColorAt(.25, QColor(74, 50, 24, 18));
    spine.setColorAt(.52, QColor(255, 255, 255, 95));
    spine.setColorAt(1, QColor(255, 255, 255, 0));
    p.fillRect(QRectF(page.left(), page.top(), 66, page.height()), spine);
    p.drawTiledPixmap(page, grain);
    p.restore();

    // argolas de arame duplo
    for (double y = page.top() + 12; y + 44 < page.bottom(); y += 44)
        p.drawPixmap(QRectF(page.left() - 17, y, 48, 44), ring, QRectF(ring.rect()));
}

}  // namespace

// a folha só muda com o tamanho, o ecrã ou o dia/noite: desenha-se uma vez e depois é só copiar
void Sheet::paintEvent(QPaintEvent*) {
    const qreal scale = devicePixelRatioF();
    if (cache_.size() != size() * scale || night_ != theme().night) {
        night_ = theme().night;
        cache_ = QPixmap(size() * scale);
        cache_.setDevicePixelRatio(scale);
        cache_.fill(Qt::transparent);
        QPainter into(&cache_);
        drawSheet(into, rect());
    }
    QPainter(this).drawPixmap(0, 0, cache_);
}

}  // namespace app
