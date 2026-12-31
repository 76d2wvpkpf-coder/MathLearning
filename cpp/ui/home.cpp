#include "home.h"

#include <QAbstractButton>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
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
        setFixedHeight(236);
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
        const QRectF picture(book.left() + 9, book.top(), book.width() - 9, 97);
        if (topic_.thumb.isEmpty()) {
            p.fillRect(picture, t.note);
            QFont f = font();
            f.setPixelSize(48);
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
        // o nome e a descrição, até duas linhas cada, como na versão Swift
        QFont f = font();
        p.setFont(f);
        p.setPen(t.ink);
        const QRectF name(book.left() + 21, picture.bottom() + 8, book.width() - 30, 62);
        QRectF used;
        p.drawText(name, Qt::TextWordWrap | Qt::AlignTop | Qt::AlignLeft, topic_.title, &used);
        f.setPixelSize(std::max(11, f.pixelSize() - 3));
        p.setFont(f);
        p.setPen(t.muted);
        const double from = std::min(used.bottom(), name.bottom()) + 2;
        p.drawText(QRectF(name.left(), from, name.width(), book.bottom() - from - 4), Qt::TextWordWrap | Qt::AlignTop | Qt::AlignLeft,
                   bestScore(topic_.id) < 0 ? topic_.sub : QString("%1% · %2").arg(bestScore(topic_.id)).arg(topic_.sub));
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
        layout_->setSpacing(12);
    }
    void add(QWidget* tile) {
        tiles_.push_back(tile);
        place();
    }

protected:
    void resizeEvent(QResizeEvent*) override { place(); }

private:
    void place() {
        const int columns = std::max(1, (width() + 12) / 202);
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
    auto* top = new QHBoxLayout;
    top->addWidget(label(content.text("notebook"), "lesson"), 1);
    top->addWidget(new QLabel(longDate(QString::fromStdString(content.lang().code))));
    top->itemAt(1)->widget()->setObjectName("lesson");
    layout->addLayout(top);
    auto* title = label(content.text("homeTitle"), "title");
    title->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
    title->setWordWrap(false);
    layout->addWidget(title, 0, Qt::AlignLeft);
    int done = 0;
    for (const Topic& topic : content.topics()) done += bestScore(topic.id) >= 70;
    const std::string passed = content.lang().L("Testes concluídos com 70% ou mais:", "Tests passed with 70% or more:", "Tests superados con 70% o más:");
    const std::string of = content.lang().L("de", "of", "de");
    auto* about = label(content.text("homeText") + " " + QString("%1 %2 %3 %4.").arg(QString::fromStdString(passed)).arg(done).arg(QString::fromStdString(of)).arg(content.topics().size()), "text");
    about->setMaximumWidth(840);  // a mesma medida de linha da versão Swift
    layout->addWidget(about);
    // o cartão amarelo que leva à calculadora, como na versão Swift
    auto* calc = new QPushButton;
    calc->setObjectName("calc");
    calc->setCursor(Qt::PointingHandCursor);
    calc->setMinimumHeight(112);
    auto* inside = new QVBoxLayout(calc);
    inside->setContentsMargins(18, 14, 18, 14);
    for (const auto& [text, name] : {std::pair{content.lang().L("Calcular expressão", "Calculate expression", "Calcular expresión"), "heading"},
                                     std::pair{content.lang().L("Escreve uma função ou equação e vê a resolução passo a passo e o gráfico.",
                                                                "Write a function or equation and see the step-by-step solution and the graph.",
                                                                "Escribe una función o ecuación y mira la resolución paso a paso y el gráfico."), "text"}}) {
        QLabel* line = label(QString::fromStdString(text), name);
        line->setAttribute(Qt::WA_TransparentForMouseEvents);
        inside->addWidget(line);
    }
    QObject::connect(calc, &QPushButton::clicked, area, [chosen] { chosen("laboratorio"); }, Qt::QueuedConnection);
    layout->addSpacing(6);
    layout->addWidget(calc);
    QString group;
    Tiles* tiles = nullptr;
    for (const Topic& topic : content.topics()) {
        if (topic.group != group) {
            group = topic.group;
            layout->addSpacing(10);
            layout->addWidget(label(group, "group"));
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
