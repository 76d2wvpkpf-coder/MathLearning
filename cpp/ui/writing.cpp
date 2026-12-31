#include <QElapsedTimer>
#include <QEvent>
#include <QTimer>
#include <QApplication>
#include "writing.h"
#ifdef ML_GPU
#include "gputurn.h"
#endif

#include <QImage>
#include <QLinearGradient>
#include <QPainter>
#include <cmath>
#include <QPainterPath>
#include <QRegion>
#include <QSettings>
#include <numeric>
#include <QPointer>
#include <QScrollArea>
#include <QScrollBar>
#include <QVariantAnimation>
#include <algorithm>
#include <memory>

#include "sheet.h"
#include "theme.h"

namespace app {
namespace {
double slow = 1.8;
int strikes = 0;
}

int motionMode() { return std::clamp(QSettings().value("anim", 0).toInt(), 0, 2); }

void setMotion(int mode) {
    strikes = 0;
    QSettings().setValue("anim", mode);
    QSettings().remove("lento");  // em «automáticas» volta a medir-se
}

bool lightMotion() { return motionMode() == 2 || (motionMode() == 0 && QSettings().value("lento", false).toBool()); }

void judgeTurn(const std::vector<double>& gaps) {
    const double total = std::accumulate(gaps.begin(), gaps.end(), 0.0);
    if (motionMode() != 0 || total < 400) return;
    const bool bad = total / gaps.size() > 38 || std::count_if(gaps.begin(), gaps.end(), [](double g) { return g > 45; }) >= 3;
    strikes = bad ? strikes + 1 : 0;
    if (strikes >= 2) QSettings().setValue("lento", true);
}

double pencilSlow() { return slow; }
void setPencilSpeed(int choice) { slow = choice == 0 ? 3.0 : choice == 2 ? 1.0 : 1.8; }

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

namespace {

void drawMarker(QPainter& p, QPointF tip) {
    p.save();
    p.translate(tip);
    p.rotate(45);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#f2d000"));
    p.drawPolygon(QPolygonF({{0, 0}, {-6, -10}, {6, -10}}));
    p.setBrush(QColor("#454a5c"));
    p.drawRect(QRectF(-8, -22, 16, 12));
    p.setBrush(QColor("#ffe14a"));
    p.drawRect(QRectF(-9, -54, 18, 32));
    p.setBrush(QColor("#454a5c"));
    p.drawRoundedRect(QRectF(-9, -66, 18, 14), 3, 3);
    p.restore();
}

/// O lápis (ou o marcador) por cima da janela: só ele se mexe, e não fica cortado pelo rótulo.
class Nib : public QWidget {
public:
    static constexpr int left = 18, up = 70;
    explicit Nib(QWidget* window) : QWidget(window) {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        resize(90, 90);
    }
    void at(QPointF tip, bool marker) {
        marker_ = marker;
        const QPoint corner(static_cast<int>(std::floor(tip.x())) - left, static_cast<int>(std::floor(tip.y())) - up);
        part_ = tip - QPointF(corner) - QPointF(left, up);
        move(corner);
        raise();
        show();
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const QPointF tip = QPointF(left, up) + part_;
        if (marker_) drawMarker(p, tip);
        else drawPencil(p, tip);
    }

private:
    QPointF part_;
    bool marker_ = false;
};

/// A borracha, por cima da folha, a comer o que está em `target`.
class Eraser : public QWidget {
public:
    Eraser(QScrollArea* page, const QList<QWidget*>& targets, QRect seen, std::function<void()> done)
        : QWidget(page->viewport()), seen_(seen), done_(std::move(done)) {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setGeometry(parentWidget()->rect());
        for (QWidget* target : targets) targets_ << target;
        const int passes = std::clamp(seen_.height() / 110, 2, 6);
        auto* animation = new QVariantAnimation(this);
        animation->setStartValue(0.0);
        animation->setEndValue(1.0);
        animation->setDuration(260 + passes * 90);
        connect(animation, &QVariantAnimation::valueChanged, this, [this, passes](const QVariant& v) {
            const double done = v.toDouble(), lane = done * passes, part = std::fmod(lane, 1.0);
            at_ = {seen_.left() + (static_cast<int>(lane) % 2 ? 1 - part : part) * (seen_.width() - 40),
                   seen_.top() + seen_.height() * done};
            // o que fica acima da borracha já desapareceu
            const int rubbed = seen_.top() + static_cast<int>(seen_.height() * done);
            for (const auto& target : targets_) {
                if (!target) continue;
                const int gone = std::clamp(rubbed - target->mapTo(parentWidget(), QPoint(0, 0)).y(), 0, target->height());
                if (gone >= target->height()) target->setMask(QRegion(-1, -1, 1, 1));
                else if (gone > 0) target->setMask(QRegion(0, gone, target->width(), target->height() - gone));
            }
            update();
        });
        connect(animation, &QVariantAnimation::finished, this, [this] {
            for (const auto& target : targets_)
                if (target) target->clearMask();
            hide();
            deleteLater();
            if (done_) done_();
        });
        animation->start();
        show();
        raise();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.translate(at_ + QPointF(20, 0));
        p.rotate(-28);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#f08a86"));
        p.drawRoundedRect(QRectF(-22, -12, 44, 24), 5, 5);
        p.setBrush(QColor("#3f66c4"));
        p.drawRoundedRect(QRectF(-2, -12, 24, 24), 3, 3);
    }

private:
    QList<QPointer<QWidget>> targets_;
    QRect seen_;
    std::function<void()> done_;
    QPointF at_;
};

}  // namespace

void erase(QScrollArea* page, const QList<QWidget*>& targets, std::function<void()> done) {
    QRect whole;
    for (QWidget* target : targets)
        if (target && target->isVisible()) whole |= QRect(target->mapTo(page->viewport(), QPoint(0, 0)), target->size());
    const QRect seen = whole.intersected(page->viewport()->rect());
    if (seen.height() < 20 || seen.width() < 20) {
        if (done) done();
        return;
    }
    new Eraser(page, targets, seen, std::move(done));
}

Written::Written(const QPixmap& ink, QWidget* parent) : QLabel(parent), ink_(ink) {
    setPixmap(ink);
    // o que o texto marcou como importante tem o fundo da cor do marca-texto
    {
        QImage clean = ink.toImage().convertToFormat(QImage::Format_ARGB32);
        const QColor marker = theme().marker;
        const double ratio = ink.devicePixelRatio();
        QRegion found;
        for (int y = 0; y < clean.height(); ++y) {
            auto* row = reinterpret_cast<QRgb*>(clean.scanLine(y));
            int from = -1;
            for (int x = 0; x <= clean.width(); ++x) {
                const bool yellow = x < clean.width() && qAlpha(row[x]) > 250 && std::abs(qRed(row[x]) - marker.red()) < 4 &&
                                    std::abs(qGreen(row[x]) - marker.green()) < 4 && std::abs(qBlue(row[x]) - marker.blue()) < 4;
                if (yellow) {
                    if (from < 0) from = x;
                    row[x] = 0;
                } else if (from >= 0) {
                    if (x - from > 1) found += QRect(from, y, x - from, 1);
                    from = -1;
                }
            }
        }
        if (!found.isEmpty()) {
            // junta as tiras: os buracos das letras não partem o sublinhado
            QList<QRect> boxes;
            for (const QRect& part : found) {
                QRect box = part.adjusted(-12, -2, 12, 2);
                for (int i = boxes.size() - 1; i >= 0; --i)
                    if (boxes[i].intersects(box)) box |= boxes.takeAt(i);
                boxes << box;
            }
            for (const QRect& box : boxes)
                marks_.push_back(QRectF(box.x() / ratio + 6, box.y() / ratio, box.width() / ratio - 12, box.height() / ratio).toAlignedRect());
        }
        plain_ = QPixmap::fromImage(clean);
        plain_.setDevicePixelRatio(ratio);
    }
    // as linhas do texto são as faixas com tinta, separadas por filas em branco
    const QImage image = ink.toImage().convertToFormat(QImage::Format_ARGB32);
    int from = -1, first = image.width(), last = 0;
    for (int y = 0; y <= image.height(); ++y) {
        bool inked = false;
        if (y < image.height()) {
            const auto* row = reinterpret_cast<const QRgb*>(image.constScanLine(y));
            for (int x = 0; x < image.width(); ++x)
                if (qAlpha(row[x]) > 40) inked = true, first = std::min(first, x), last = std::max(last, x + 1);
        }
        if (inked && from < 0) from = y;
        if (!inked && from >= 0) {
            const double ratio = ink.devicePixelRatio();
            const Line line{static_cast<int>(from / ratio), static_cast<int>(y / ratio) + 1, static_cast<int>(first / ratio),
                            static_cast<int>(last / ratio) + 1};
            first = image.width(), last = 0;
            // pedaços pequenos (o ponto de um i, um traço de fração) ficam com a linha anterior
            if (!lines_.empty() && (line.top - lines_.back().bottom < 3 || line.bottom - line.top < 8)) {
                lines_.back().bottom = line.bottom;
                lines_.back().left = std::min(lines_.back().left, line.left);
                lines_.back().right = std::max(lines_.back().right, line.right);
            }
            else lines_.push_back(line);
            from = -1;
        }
    }
}

// quanto de cada linha tem mesmo tinta: o lápis anda à mesma velocidade em todas
double Written::inked() const {
    double total = 0;
    for (const Line& line : lines_) total += line.right - line.left;
    return total;
}

double Written::length() const {
    double marked = 0;
    for (const QRect& mark : marks_) marked += mark.width();
    return inked() + marked;
}

double Written::writingShare() const {
    double marked = 0;
    for (const QRect& mark : marks_) marked += mark.width();
    return marked > 0 ? 1 - marked / length() : 1;
}

std::size_t Written::lineAt(double progress, double& x) const {
    double left = std::min(1.0, progress / writingShare()) * inked();
    std::size_t i = 0;
    while (i + 1 < lines_.size() && left > lines_[i].right - lines_[i].left) left -= lines_[i].right - lines_[i].left, ++i;
    x = std::min<double>(lines_[i].right, lines_[i].left + left);
    return i;
}

double Written::inkTop() const { return (height() - ink_.height() / ink_.devicePixelRatio()) / 2; }  // o QLabel centra o desenho

void Written::setProgress(double progress) {
    const double before = progress_;
    progress_ = progress;
    if (progress <= 0 || progress >= 1 || lines_.empty() || !isVisible()) {
        delete nib_;
        update();
        return;
    }
    const double top = inkTop(), share = writingShare();
    const auto band = [&](std::size_t i) {
        return QRect(0, static_cast<int>(top) + lines_[i].top - 1, width(), lines_[i].bottom - lines_[i].top + 2);
    };
    QPointF tip;
    if (progress > share) {
        // o marca-texto, mancha a mancha
        double total = 0;
        for (const QRect& mark : marks_) total += mark.width();
        double left = (progress - share) / (1 - share) * total;
        for (const QRect& mark : marks_) {
            const double across = std::clamp(left, 0.0, static_cast<double>(mark.width()));
            left -= across;
            if (across <= 0) break;
            tip = {mark.x() + across, top + mark.y() + mark.height() * .75};
        }
        update();
    } else {
        double x = 0, old = 0;
        const std::size_t i = lineAt(progress, x);
        // só se volta a pintar a linha onde o lápis anda (e a anterior, ao mudar de linha)
        if (before > 0 && before <= share) {
            for (std::size_t k = lineAt(before, old); k <= i; ++k) update(band(k));
        } else {
            update();
        }
        const double wave = std::abs(std::fmod(x / 9, 2.0) - 1);
        const Line& line = lines_[i];
        tip = {x, top + line.top + (line.bottom - line.top) * (.35 + .4 * wave)};
    }
    // fora da parte visível da folha, o lápis não aparece
    const QRect seen = visibleRegion().boundingRect();
    if (!seen.adjusted(-4, -8, 4, 8).contains(tip.toPoint())) {
        delete nib_;
        return;
    }
    if (!nib_) nib_ = new Nib(window());
    static_cast<Nib*>(nib_.data())->at(QPointF(mapTo(window(), QPoint(0, 0))) + tip, progress > share);
}

void Written::hideEvent(QHideEvent* event) {
    // o lápis é filho da janela: apagá-lo já, enquanto o Qt esconde os filhos um a um
    // (ao fechar um diálogo a meio da escrita), deitava a aplicação abaixo
    if (nib_) {
        nib_->hide();
        nib_->deleteLater();
        nib_ = nullptr;
    }
    QLabel::hideEvent(event);
}

Written::~Written() { delete nib_; }

void Written::paintEvent(QPaintEvent* event) {
    if (progress_ >= 1 || lines_.empty()) return QLabel::paintEvent(event);
    if (progress_ <= 0) return;
    const double width = ink_.width() / ink_.devicePixelRatio();
    const double top = inkTop(), share = writingShare();
    QPainter p(this);
    if (progress_ > share) {
        double total = 0;
        for (const QRect& mark : marks_) total += mark.width();
        double left = (progress_ - share) / (1 - share) * total;
        for (const QRect& mark : marks_) {
            const double across = std::clamp(left, 0.0, static_cast<double>(mark.width()));
            left -= across;
            if (across <= 0) break;
            p.fillRect(QRectF(mark.x(), top + mark.y(), across, mark.height()), theme().marker);
        }
        p.drawPixmap(QPointF(0, top), plain_);
        return;
    }
    double x = 0;
    const std::size_t current = lineAt(progress_, x);
    QRegion seen;
    for (std::size_t i = 0; i < current; ++i)
        seen += QRect(0, static_cast<int>(top) + lines_[i].top, static_cast<int>(width) + 1, lines_[i].bottom - lines_[i].top);
    seen += QRect(0, static_cast<int>(top) + lines_[current].top, static_cast<int>(x), lines_[current].bottom - lines_[current].top);
    p.setClipRegion(seen);
    p.drawPixmap(QPointF(0, top), plain_);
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
            animation->setDuration(static_cast<int>(pencilSlow() * std::clamp(label->length() * 6.0, 300.0, 3400.0)));
            animation->start();
            return;
        }
        animation->deleteLater();
    };
    QObject::connect(animation, &QVariantAnimation::valueChanged, animation, [queue, next](const QVariant& v) {
        if (*next >= 0 && *next < queue->size() && (*queue)[*next]) (*queue)[*next]->setProgress(v.toDouble());
    });
    QObject::connect(animation, &QVariantAnimation::finished, animation, [animation, advance] {
        QTimer::singleShot(static_cast<int>(120 * pencilSlow()), animation, advance);
    });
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

/// A página antiga a enrolar-se, como nos livros da Apple: a folha dá a volta a um cilindro cuja
/// dobra atravessa a página da direita para a esquerda, e deixa ver a nova por baixo.
class PageTurn : public QWidget {
public:
    PageTurn(QWidget* sheet, const QPixmap& before) : QWidget(sheet), before_(before) {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setGeometry(sheet->rect());
        behind_ = before;  // o verso calcula-se uma só vez: o que está escrito só transparece
        {
            QColor blank = theme().card;
            blank.setAlpha(226);
            QPainter veil(&behind_);
            veil.fillRect(QRectF(QPointF(), behind_.deviceIndependentSize()), blank);
        }
        auto* animation = new QVariantAnimation(this);
        animation->setStartValue(0.0);
        animation->setEndValue(1.0);
        animation->setDuration(850);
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

    ~PageTurn() override { judgeTurn(gaps_); }

protected:
    void paintEvent(QPaintEvent*) override {
        if (turned_ > 0 && turned_ < 1) {
            if (frame_.isValid()) gaps_.push_back(frame_.nsecsElapsed() / 1e6);
            frame_.start();
        }
        const Theme& t = theme();
        const QRectF page = sheetPage(rect());  // o papel, como o desenha a folha
        const double w = page.width(), h = page.height(), e = turned_;
        const double r = std::max(1.0, std::min(90.0, std::max(28.0, w * .09)) * std::min(1.0, e * 6));
        const double tilt = std::min(150.0, w * .16) * std::sin(M_PI * e);
        const double bottom = w - (w + r + 40) * e, top = std::min(w, bottom + tilt);
        const double lean = (bottom - top) / h;  // a dobra é a reta x = top + lean·y
        const auto edge = [&](double f) { return f + r * std::sin(std::min(M_PI / 2, std::max(0.0, w - f) / r)); };
        const auto back = [&](double f) { return f - std::max(0.0, w - f - M_PI * r); };
        const auto band = [h](double l1, double r1, double l2, double r2) {
            return QPolygonF({{l1, 0}, {r1, 0}, {r2, h}, {l2, h}});
        };
        const auto shade = [h](double from, double to, double a0, double a1) {
            QLinearGradient g(from, h / 2, to, h / 2);
            g.setColorAt(0, QColor(0, 0, 0, static_cast<int>(a0)));
            g.setColorAt(1, QColor(0, 0, 0, static_cast<int>(a1)));
            return g;
        };

        QPainter p(this);
        p.setClipRect(page.adjusted(0, 3, -3, -3));  // um retângulo recorta muito mais depressa do que um contorno
        p.translate(page.topLeft());
        p.setPen(Qt::NoPen);

        // a sombra que o rolo deita na folha de baixo
        const double fade = std::min(1.0, (1 - e) * 4), right = (edge(top) + edge(bottom)) / 2;
        p.setBrush(shade(right, right + 2.2 * r, 80 * fade, 0));
        p.drawPolygon(band(edge(top), edge(top) + 2.2 * r, edge(bottom), edge(bottom) + 2.2 * r));

        // o que ainda está deitado: cópia direta, sem transformar nada
        const QRegion flat(QPolygon({QPoint(0, 0), QPoint(qRound(top), 0), QPoint(qRound(bottom), qRound(h)), QPoint(0, qRound(h))}));
        p.save();
        p.setClipRegion(flat, Qt::IntersectClip);
        p.drawPixmap(QPointF(-page.left(), -page.top()), before_);
        p.restore();

        const auto draw = [&](const QPolygonF& source, const QTransform& warp, double theta) {
            const QPolygonF shape = warp.map(source.intersected(QPolygonF(QRectF(0, 0, w, h))));
            if (shape.isEmpty()) return;
            if (theta >= M_PI) {  // a ponta já deitada: só o papel, que é grande demais para copiar a cada quadro
                p.setBrush(t.card.darker(105));
                p.drawPolygon(shape);
                return;
            }
            p.save();
            p.setClipRegion(QRegion(shape.toPolygon()), Qt::IntersectClip);
            p.setTransform(warp, true);
            p.drawPixmap(QPointF(-page.left(), -page.top()), theta > M_PI / 2 ? behind_ : before_);
            p.restore();
        };
        // um degradé ao longo da dobra (constante nas retas paralelas a ela), de `from` a `to` em x
        const auto along = [lean, h](double from, double to) {
            const double k = (to - from) / (1 + lean * lean);
            return QLinearGradient(from, h / 2, from + k, h / 2 - lean * k);
        };

        // a sombra da ponta virada sobre a própria folha
        if (w - (top + bottom) / 2 > M_PI * r) {
            const double x = (back(top) + back(bottom)) / 2;
            p.setBrush(shade(x - r, x, 0, 56));
            p.drawPolygon(band(back(top) - r, back(top), back(bottom) - r, back(bottom)));
        }

        // o rolo, às tiras finas: cada uma é o papel a uma distância d da dobra
        const double rest = w - std::min(top, bottom), curved = std::min(rest, M_PI * r), step = 5;
        const auto at = [r](double d) { return d < M_PI * r ? r * std::sin(d / r) : M_PI * r - d; };
        const auto strip = [&](double d, double width, double scale) {
            // x' = dobra + at(d) + (x − dobra − d)·escala: uma transformação afim, mesmo com a dobra inclinada
            const QTransform warp(scale, 0, lean * (1 - scale), 1, top * (1 - scale) + at(d) - d * scale, 0);
            const double over = d + width + .7;
            draw(band(top + d, top + over, bottom + d, bottom + over), warp, (d + width / 2) / r);
        };
        const auto strips = [&](double from, double to) {
            for (double d = from; d < to; d += step) {
                const double width = std::min(step, to - d);
                if (width > .01) strip(d, width, (at(d + width) - at(d)) / width);
            }
        };
        const double middle = (top + bottom) / 2, rising = std::min(curved, M_PI * r / 2);
        // a metade do rolo que sobe, com a sombra a crescer até ao bordo
        strips(0, rising);
        const auto rim = [&](double f) { return f + r * std::sin(std::min(rising, std::max(0.0, w - f)) / r); };
        QLinearGradient up = along(middle, middle + r);
        up.setColorAt(0, QColor(0, 0, 0, 0));
        up.setColorAt(1, QColor(0, 0, 0, 70));
        p.setBrush(up);
        p.drawPolygon(band(top, rim(top), bottom, rim(bottom)));
        if (curved <= rising) return;
        // e a que volta por cima, já do verso, com o brilho do papel enrolado
        strips(rising, curved);
        if (rest > M_PI * r) strip(M_PI * r, rest - M_PI * r, -1);
        const auto lip = [&](double f) {
            const double left = w - f;
            return left <= M_PI * r / 2 ? edge(f) : left < M_PI * r ? f + r * std::sin(left / r) : f;
        };
        QLinearGradient over = along(middle - .6 * r, middle + r);
        over.setColorAt(0, QColor(0, 0, 0, 8));
        over.setColorAt(.45, QColor(255, 255, 255, t.night ? 30 : 110));
        over.setColorAt(.6, QColor(255, 255, 255, t.night ? 40 : 140));
        over.setColorAt(.85, QColor(0, 0, 0, 22));
        over.setColorAt(1, QColor(0, 0, 0, 75));
        p.setBrush(over);
        p.drawPolygon(band(lip(top), edge(top), lip(bottom), edge(bottom)));
    }


private:
    QElapsedTimer frame_;
    std::vector<double> gaps_;
    QPixmap before_, behind_;
    double turned_ = 0;
};

}  // namespace

namespace {

/// A viragem leve: a folha velha sai inteira, a deslizar. É só copiar uma imagem por fotograma.
class PageSlide : public QWidget {
public:
    PageSlide(QWidget* sheet, const QPixmap& before) : QWidget(sheet), before_(before) {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setGeometry(sheet->rect());
        show();
        raise();
        auto* animation = new QVariantAnimation(this);
        animation->setStartValue(0.0);
        animation->setEndValue(1.0);
        animation->setDuration(450);
        animation->setEasingCurve(QEasingCurve::InQuad);
        connect(animation, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
            gone_ = v.toDouble();
            update();
        });
        connect(animation, &QVariantAnimation::finished, this, &QObject::deleteLater);
        animation->start();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        const QRectF page = sheetPage(rect());
        QPainter p(this);
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        const QPointF middle = page.center();
        p.translate(middle.x() - (page.right() + 40) * gone_, middle.y());
        p.rotate(-3 * gone_);
        p.translate(-middle);
        p.setClipRect(page);
        p.drawPixmap(0, 0, before_);
    }

private:
    QPixmap before_;
    double gone_ = 0;
};

}  // namespace

void turnPage(QWidget* sheet, const QPixmap& before) {
    if (lightMotion()) {
        new PageSlide(sheet, before);
        return;
    }
#ifdef ML_GPU
    if (turnPageOnGpu(sheet, before, sheetPage(sheet->rect()), theme().card, theme().night)) return;
#endif
    new PageTurn(sheet, before);
}

namespace {

class PageWriting;
QPointer<PageWriting> writingNow;
std::vector<std::pair<QPointer<QObject>, std::function<void()>>> waiting;

/// Tapa a folha com papel em branco e vai destapando o que o lápis já escreveu.
class PageWriting : public QWidget {
public:
    PageWriting(QWidget* sheet, QWidget* region, int delay) : QWidget(sheet), sheet_(sheet), region_(region) {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setGeometry(sheet->rect());
        show();
        raise();
        qApp->installEventFilter(this);
        animation_.setStartValue(0.0);
        animation_.setEndValue(1.0);
        connect(&animation_, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
            const QRect before = touched();
            progress_ = v.toDouble();
            update(before | touched());
        });
        connect(&animation_, &QVariantAnimation::finished, this, [this] { finish(); });
        QTimer::singleShot(delay, this, [this] { start(); });
    }

    /// Mostra tudo e deixa avançar quem estava à espera.
    void finish() {
        if (done_) return;
        done_ = true;
        qApp->removeEventFilter(this);
        animation_.stop();
        hide();
        deleteLater();
        if (writingNow == this) writingNow = nullptr;
        const auto list = std::move(waiting);
        waiting.clear();
        for (const auto& [context, then] : list)
            if (context) then();
    }

    /// Deixa de tapar sem avisar ninguém: vem aí outra página.
    void abandon() {
        done_ = true;
        qApp->removeEventFilter(this);
        animation_.stop();
        hide();
        deleteLater();
    }

protected:
    bool eventFilter(QObject* watched, QEvent* event) override {
        const QEvent::Type type = event->type();
        if (type == QEvent::MouseButtonPress || type == QEvent::Wheel || type == QEvent::KeyPress ||
            (type == QEvent::Resize && watched == sheet_ && started_))
            finish();
        return false;
    }

    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        if (!started_) {  // ainda nada escrito: só o papel
            if (blank_.isNull() || blank_.deviceIndependentSize().toSize() != sheet_->size()) blank_ = paper();
            p.setClipRect(area());
            p.drawPixmap(0, 0, blank_);
            return;
        }
        const double at = progress_ * lines_.size();
        const int i = std::min(static_cast<int>(lines_.size()) - 1, static_cast<int>(at));
        const Line& line = lines_[i];
        const double across = std::min(1.0, at - i);
        const int top = i ? lines_[i - 1].bottom : area().top();
        const double x = line.left + (line.right - line.left) * across;
        QRegion hidden = area();
        hidden -= QRect(area().left(), area().top(), area().width(), top - area().top());
        hidden -= QRect(area().left(), top, static_cast<int>(x) - area().left(), line.bottom - top);
        p.save();
        p.setClipRegion(hidden);
        p.drawPixmap(0, 0, blank_);
        p.restore();
        const double wave = std::abs(std::fmod(x / 9, 2.0) - 1);
        p.setRenderHint(QPainter::Antialiasing);
        drawPencil(p, {x, line.top + (line.bottom - line.top) * (.35 + .4 * wave)});
    }

private:
    struct Line {
        int top, bottom, left, right;
    };

    /// A linha onde o lápis anda, com o espaço que ele ocupa.
    QRect touched() const {
        if (!started_ || lines_.empty()) return rect();
        const double at = progress_ * lines_.size();
        const int i = std::min(static_cast<int>(lines_.size()) - 1, static_cast<int>(at));
        const int top = i ? lines_[i - 1].bottom : area().top();
        return QRect(0, std::min(top, lines_[i].top - 76), width(), lines_[i].bottom + 8 - std::min(top, lines_[i].top - 76));
    }

    QRect area() const {
        if (!region_ || !sheet_->isAncestorOf(region_)) return sheet_->rect();
        return QRect(region_->mapTo(sheet_, QPoint(0, 0)), region_->size());
    }

    QPixmap paper() const {
        const double ratio = sheet_->devicePixelRatioF();
        QPixmap pixmap(sheet_->size() * ratio);
        pixmap.setDevicePixelRatio(ratio);
        pixmap.fill(theme().card);
        sheet_->render(&pixmap, QPoint(), QRegion(), QWidget::DrawWindowBackground);
        return pixmap;
    }

    void start() {
        if (done_) return;
        setGeometry(sheet_->rect());
        raise();
        // uma volta de página em curso continua por cima
        for (QObject* child : sheet_->children())
            if (auto* other = qobject_cast<QWidget*>(child); other && other != this && other->geometry() == sheet_->rect() &&
                                                             other->testAttribute(Qt::WA_TransparentForMouseEvents))
                other->raise();
        hide();
        blank_ = paper();
        const QImage page = sheet_->grab().toImage().scaled(sheet_->size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        show();
        findLines(page.convertToFormat(QImage::Format_RGB32));
        if (lines_.empty()) return finish();
        started_ = true;
        const double ms = std::clamp(lines_.size() * 150.0, 700.0, 3600.0) * pencilSlow() / 1.8;
        animation_.setDuration(static_cast<int>(ms));
        animation_.start();
    }

    /// As linhas de texto são as filas de píxeis com contrastes fortes (a tinta).
    void findLines(const QImage& page) {
        lines_.clear();
        const QRect box = area().intersected(page.rect());
        Line line{0, 0, 0, 0};
        bool open = false;
        int empty = 0;
        const auto close = [&] {
            if (!open) return;
            open = false;
            // um desenho alto é feito em várias passagens
            const int parts = std::max(1, (line.bottom - line.top) / 34);
            const int tall = (line.bottom - line.top) / parts;
            for (int k = 0; k < parts; ++k)
                lines_.push_back({line.top + k * tall, k == parts - 1 ? line.bottom : line.top + (k + 1) * tall, line.left, line.right});
        };
        for (int y = box.top(); y <= box.bottom(); ++y) {
            const auto* row = reinterpret_cast<const QRgb*>(page.constScanLine(y));
            int edges = 0, first = box.right(), last = box.left();
            for (int x = box.left() + 1; x <= box.right(); ++x)
                if (std::abs(qGray(row[x]) - qGray(row[x - 1])) > 55) {
                    ++edges;
                    first = std::min(first, x);
                    last = std::max(last, x);
                }
            if (edges >= 6) {
                if (!open) line = {y, y + 1, first, last}, open = true;
                line.bottom = y + 2;
                line.left = std::min(line.left, first);
                line.right = std::max(line.right, last + 2);
                empty = 0;
            } else if (open && ++empty > 2) {
                close();
            }
        }
        close();
        if (!lines_.empty()) lines_.back().bottom = std::max(lines_.back().bottom, box.bottom());
    }

    QWidget* sheet_;
    QPointer<QWidget> region_;
    QPixmap blank_;
    std::vector<Line> lines_;
    QVariantAnimation animation_;
    double progress_ = 0;
    bool started_ = false, done_ = false;
};

}  // namespace

void writePage(QWidget* sheet, QWidget* region, int delay) {
    if (writingNow) writingNow->abandon();
    writingNow = new PageWriting(sheet, region, delay);
}

void whenPageWritten(QObject* context, std::function<void()> then) {
    if (!writingNow) return then();
    waiting.emplace_back(context, std::move(then));
}

}  // namespace app
