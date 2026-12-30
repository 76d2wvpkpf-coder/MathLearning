#include "home.h"

#include <QAbstractButton>
#include <QGridLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QResizeEvent>
#include <QScrollArea>
#include <QVariantAnimation>
#include <QVBoxLayout>
#include <cmath>

#include "quizview.h"
#include "theme.h"

namespace app {
namespace {

class Tile : public QAbstractButton {
public:
    explicit Tile(const Topic& topic) : topic_(topic) {
        setFixedHeight(158);
        setMinimumWidth(180);
        setCursor(Qt::PointingHandCursor);
        setAttribute(Qt::WA_Hover);
        setObjectName("tile");
        lift_.setDuration(180);
        lift_.setEasingCurve(QEasingCurve::OutCubic);
        QObject::connect(&lift_, &QVariantAnimation::valueChanged, this, [this] { update(); });
    }

protected:
    void enterEvent(QEnterEvent*) override { lift(1); }
    void leaveEvent(QEvent*) override { lift(0); }

    void paintEvent(QPaintEvent*) override {
        const Theme& t = theme();
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const bool over = underMouse();
        const double up = lift_.currentValue().isValid() ? lift_.currentValue().toDouble() : 0;
        const QRectF book = QRectF(rect()).adjusted(1, 5 - 4 * up, -5, -4 - 4 * up);
        QPainterPath shape;
        shape.addRoundedRect(book, 8, 8);
        p.fillPath(shape.translated(3, 4 + 3 * up), QColor(0, 0, 0, 30 + int(14 * up)));
        p.fillPath(shape, t.card);
        p.save();
        p.setClipPath(shape);
        const QRectF picture(book.left() + 9, book.top(), book.width() - 9, 90);
        if (topic_.thumb.isEmpty()) {
            p.fillRect(picture, t.note);
            QFont f = font();
            f.setPixelSize(36);
            f.setBold(true);
            p.setFont(f);
            p.setPen(t.blue);
            p.drawText(picture, Qt::AlignCenter, topic_.sym);
        } else {
            p.fillRect(picture, t.paper);
            const double unit = picture.width() / 12;
            p.save();
            p.setClipRect(picture, Qt::IntersectClip);
            p.setPen(QPen(t.grid, 1));
            for (double x = picture.center().x(); x < picture.right(); x += unit) p.drawLine(QPointF(x, picture.top()), QPointF(x, picture.bottom()));
            for (double x = picture.center().x(); x > picture.left(); x -= unit) p.drawLine(QPointF(x, picture.top()), QPointF(x, picture.bottom()));
            p.setPen(QPen(t.line, 1.4));
            p.drawLine(QPointF(picture.left(), picture.center().y()), QPointF(picture.right(), picture.center().y()));
            QPainterPath curve;
            bool drawing = false;
            for (int i = 0; i < topic_.thumb.size(); ++i) {
                const double y = topic_.thumb[i];
                if (!std::isfinite(y) || std::fabs(y) > 8) {
                    drawing = false;
                    continue;
                }
                const QPointF point(picture.center().x() + (-6 + i * .2) * unit, picture.center().y() - y * unit);
                if (drawing) curve.lineTo(point);
                else curve.moveTo(point);
                drawing = true;
            }
            p.setPen(QPen(t.coral, 2.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawPath(curve);
            p.restore();
        }
        p.fillRect(QRectF(book.left(), book.top(), 9, book.height()), over ? t.coral : t.cover);  // a lombada
        p.restore();
        p.setPen(QPen(over ? t.blue : t.ink, 2));
        p.drawPath(shape);
        p.drawLine(QPointF(book.left() + 9, picture.bottom()), QPointF(book.right(), picture.bottom()));
        QFont f = font();
        f.setPixelSize(15);
        p.setFont(f);
        p.setPen(t.ink);
        p.drawText(QRectF(book.left() + 18, picture.bottom() + 4, book.width() - 24, 24), Qt::AlignVCenter,
                   QFontMetrics(f).elidedText(topic_.title, Qt::ElideRight, int(book.width()) - 24));
        f.setPixelSize(12);
        p.setFont(f);
        p.setPen(t.muted);
        p.drawText(QRectF(book.left() + 18, picture.bottom() + 28, book.width() - 24, 20), Qt::AlignVCenter,
                   QFontMetrics(f).elidedText(bestScore(topic_.id) < 0 ? topic_.sub : QString("%1% · %2").arg(bestScore(topic_.id)).arg(topic_.sub),
                                             Qt::ElideRight, int(book.width()) - 24));
    }

private:
    void lift(double to) {
        const double from = lift_.currentValue().isValid() ? lift_.currentValue().toDouble() : 0;
        lift_.stop();
        lift_.setStartValue(from);
        lift_.setEndValue(to);
        lift_.start();
    }

    Topic topic_;
    QVariantAnimation lift_;
};

/// Uma grelha que muda o número de colunas com a largura.
class Tiles : public QWidget {
public:
    explicit Tiles(QWidget* parent = nullptr) : QWidget(parent), layout_(new QGridLayout(this)) {
        layout_->setContentsMargins(0, 0, 0, 0);
        layout_->setSpacing(10);
    }
    void add(QWidget* tile) {
        tiles_.push_back(tile);
        place();
    }

protected:
    void resizeEvent(QResizeEvent*) override { place(); }

private:
    void place() {
        const int columns = std::max(1, width() / 200);
        for (int i = 0; i < tiles_.size(); ++i) layout_->addWidget(tiles_[i], i / columns, i % columns);
        for (int i = 0; i < 8; ++i) layout_->setColumnStretch(i, i < columns);
    }
    QGridLayout* layout_;
    QVector<QWidget*> tiles_;
};

QLabel* label(const QString& text, const char* name) {
    auto* l = new QLabel(text);
    l->setObjectName(name);
    l->setWordWrap(true);
    return l;
}

}  // namespace

QWidget* makeHome(const Content& content, std::function<void(const QString&)> chosen) {
    auto* area = new QScrollArea;
    area->setWidgetResizable(true);
    area->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 14, 20);
    layout->addWidget(label(content.text("notebook"), "lesson"));
    auto* title = label(content.text("homeTitle"), "title");
    title->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
    title->setWordWrap(false);
    layout->addWidget(title, 0, Qt::AlignLeft);
    layout->addWidget(label(content.text("homeText"), "sub"));
    int done = 0;
    for (const Topic& topic : content.topics()) done += bestScore(topic.id) >= 70;
    const std::string passed = content.lang().L("Testes concluídos com 70% ou mais:", "Tests passed with 70% or more:", "Tests superados con 70% o más:");
    const std::string of = content.lang().L("de", "of", "de");
    layout->addWidget(label(QString("%1 %2 %3 %4.").arg(QString::fromStdString(passed)).arg(done).arg(QString::fromStdString(of)).arg(content.topics().size()), "sub"));
    QString group;
    Tiles* tiles = nullptr;
    for (const Topic& topic : content.topics()) {
        if (topic.group != group) {
            group = topic.group;
            layout->addSpacing(10);
            layout->addWidget(label(group, "heading"));
            layout->addWidget(tiles = new Tiles);
        }
        auto* tile = new Tile(topic);
        QObject::connect(tile, &QAbstractButton::clicked, area, [chosen, id = topic.id] { chosen(id); }, Qt::QueuedConnection);
        tiles->add(tile);
    }
    layout->addStretch();
    area->setWidget(page);
    return area;
}

}  // namespace app
