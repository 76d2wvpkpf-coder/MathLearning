#include "writing.h"

#include <QImage>
#include <QLinearGradient>
#include <QPainter>
#include <QPointer>
#include <QVariantAnimation>
#include <algorithm>
#include <memory>

namespace app {
namespace {
double slow = 1;
}

double pencilSlow() { return slow; }
void setPencilSpeed(int choice) { slow = choice == 0 ? 1.8 : choice == 2 ? .5 : 1; }

void drawPencil(QPainter& p, QPointF tip) {
    p.save();
    p.translate(tip);
    p.rotate(45);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#ecd0a4"));
    p.drawPolygon(QPolygonF({{0, 0}, {-7, -15}, {7, -15}}));
    p.setBrush(QColor("#2b2b33"));
    p.drawPolygon(QPolygonF({{0, 0}, {-3, -6}, {3, -6}}));
    p.setBrush(QColor("#f4b71f"));
    p.drawRect(QRectF(-7, -55, 14, 40));
    p.setBrush(QColor("#ffd04a"));
    p.drawRect(QRectF(-7, -55, 5, 40));
    p.setBrush(QColor("#b9bfca"));
    p.drawRect(QRectF(-7, -61, 14, 6));
    p.setBrush(QColor("#e8807d"));
    p.drawRoundedRect(QRectF(-7, -71, 14, 11), 4, 4);
    p.restore();
}

Written::Written(const QPixmap& ink, QWidget* parent) : QLabel(parent), ink_(ink) {
    setPixmap(ink);
    // as linhas do texto são as faixas com tinta, separadas por filas em branco
    const QImage image = ink.toImage().convertToFormat(QImage::Format_ARGB32);
    int from = -1;
    for (int y = 0; y <= image.height(); ++y) {
        bool inked = false;
        if (y < image.height()) {
            const auto* row = reinterpret_cast<const QRgb*>(image.constScanLine(y));
            for (int x = 0; x < image.width() && !inked; ++x) inked = qAlpha(row[x]) > 40;
        }
        if (inked && from < 0) from = y;
        if (!inked && from >= 0) {
            const double ratio = ink.devicePixelRatio();
            const Line line{static_cast<int>(from / ratio), static_cast<int>(y / ratio) + 1};
            // pedaços pequenos (o ponto de um i, um traço de fração) ficam com a linha anterior
            if (!lines_.empty() && (line.top - lines_.back().bottom < 3 || line.bottom - line.top < 8)) lines_.back().bottom = line.bottom;
            else lines_.push_back(line);
            from = -1;
        }
    }
}

double Written::length() const { return static_cast<double>(lines_.size()) * ink_.width() / ink_.devicePixelRatio(); }

void Written::setProgress(double progress) {
    progress_ = progress;
    update();
}

void Written::paintEvent(QPaintEvent* event) {
    if (progress_ >= 1 || lines_.empty()) return QLabel::paintEvent(event);
    if (progress_ <= 0) return;
    const double width = ink_.width() / ink_.devicePixelRatio(), height = ink_.height() / ink_.devicePixelRatio();
    const double top = (this->height() - height) / 2;  // o QLabel centra o desenho na vertical
    const double done = progress_ * static_cast<double>(lines_.size());
    const std::size_t current = std::min(lines_.size() - 1, static_cast<std::size_t>(done));
    const double across = (done - static_cast<double>(current)) * width;
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    QRegion seen;
    for (std::size_t i = 0; i < current; ++i)
        seen += QRect(0, static_cast<int>(top) + lines_[i].top, static_cast<int>(width) + 1, lines_[i].bottom - lines_[i].top);
    seen += QRect(0, static_cast<int>(top) + lines_[current].top, static_cast<int>(across), lines_[current].bottom - lines_[current].top);
    p.setClipRegion(seen);
    p.drawPixmap(QPointF(0, top), ink_);
    p.setClipping(false);
    // a ponta treme um pouco para cima e para baixo, como quem faz as letras
    const Line& line = lines_[current];
    const double wave = std::abs(std::fmod(across / 9, 2.0) - 1);
    drawPencil(p, {across, top + line.top + (line.bottom - line.top) * (.35 + .4 * wave)});
}

void Written::mousePressEvent(QMouseEvent*) {
    if (clicked) clicked();
}

void writeInOrder(QObject* owner, const QList<Written*>& labels, std::function<void(Written*)> starting) {
    if (labels.isEmpty()) return;
    auto queue = std::make_shared<QList<QPointer<Written>>>();
    for (Written* label : labels) {
        label->setProgress(0);
        queue->push_back(label);
    }
    auto* animation = new QVariantAnimation(owner);
    animation->setStartValue(0.0);
    animation->setEndValue(1.0);
    auto next = std::make_shared<int>(-1);
    const auto advance = [animation, queue, next, starting] {
        while (++*next < queue->size()) {
            Written* label = (*queue)[*next];
            if (!label) continue;
            if (starting) starting(label);
            animation->setDuration(static_cast<int>(pencilSlow() * std::clamp(label->length() / 1.6, 160.0, 1100.0)));
            animation->start();
            return;
        }
        animation->deleteLater();
    };
    QObject::connect(animation, &QVariantAnimation::valueChanged, animation, [queue, next](const QVariant& v) {
        if (*next >= 0 && *next < queue->size() && (*queue)[*next]) (*queue)[*next]->setProgress(v.toDouble());
    });
    QObject::connect(animation, &QVariantAnimation::finished, animation, advance);
    const auto skip = [animation, queue, next, starting] {
        for (int i = std::max(0, *next); i < queue->size(); ++i)
            if (Written* label = (*queue)[i]) {
                if (starting && i > *next) starting(label);
                label->setProgress(1);
            }
        *next = static_cast<int>(queue->size());
        animation->stop();
        animation->deleteLater();
    };
    const QPointer<QVariantAnimation> alive(animation);
    for (Written* label : labels)
        label->clicked = [alive, skip] {
            if (alive) skip();
        };
    advance();
}

namespace {

/// A página antiga a virar-se sobre as argolas, por cima da nova.
class PageTurn : public QWidget {
public:
    PageTurn(QWidget* sheet, const QPixmap& before) : QWidget(sheet), before_(before) {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setGeometry(sheet->rect());
        auto* animation = new QVariantAnimation(this);
        animation->setStartValue(0.0);
        animation->setEndValue(1.0);
        animation->setDuration(460);
        animation->setEasingCurve(QEasingCurve::InOutSine);
        connect(animation, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
            turned_ = v.toDouble();
            update();
        });
        connect(animation, &QVariantAnimation::finished, this, &QObject::deleteLater);
        animation->start();
        show();
        raise();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        const double edge = width() * (1 - turned_);
        // a sombra que a folha deita na de baixo
        QLinearGradient shadow(edge, 0, edge + 60, 0);
        shadow.setColorAt(0, QColor(0, 0, 0, static_cast<int>(90 * (1 - turned_ * turned_))));
        shadow.setColorAt(1, QColor(0, 0, 0, 0));
        p.fillRect(QRectF(edge, 0, 60, height()), shadow);
        if (edge < 1) return;
        const QRectF page(0, 0, edge, height());
        p.drawPixmap(page, before_, QRectF(before_.rect()));
        QLinearGradient bend(0, 0, edge, 0);
        bend.setColorAt(0, QColor(0, 0, 0, static_cast<int>(20 * turned_)));
        bend.setColorAt(.85, QColor(0, 0, 0, static_cast<int>(80 * turned_)));
        bend.setColorAt(1, QColor(255, 255, 255, static_cast<int>(120 * turned_)));
        p.fillRect(page, bend);
    }

private:
    QPixmap before_;
    double turned_ = 0;
};

}  // namespace

void turnPage(QWidget* sheet, const QPixmap& before) { new PageTurn(sheet, before); }

}  // namespace app
