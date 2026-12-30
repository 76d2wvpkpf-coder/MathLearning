#include "graph.h"

#include <QCheckBox>
#include <QLabel>
#include <QLocale>
#include <QVBoxLayout>
#include <QMouseEvent>
#include <QNativeGestureEvent>
#include <QPainter>
#include <QPainterPath>
#include <QWheelEvent>
#include <cmath>
#include <vector>

#include "theme.h"
#include "writing.h"

namespace app {
namespace {

double niceStep(double span, double pixels) {
    const double raw = span / std::max(2.0, pixels / 60), power = std::pow(10, std::floor(std::log10(raw))), r = raw / power;
    return (r < 1.5 ? 1 : r < 3.5 ? 2 : r < 7.5 ? 5 : 10) * power;
}

QString number(double v) {
    if (std::fabs(v) < 1e-9) v = 0;
    return QString::number(std::round(v * 100) / 100).replace('.', QLocale().decimalPoint()).replace('-', QChar(0x2212));
}

/// Texto sobre um fundo de papel, para se ler por cima da grelha.
void tag(QPainter& p, QPointF at, const QString& text, const QColor& colour) {
    const QRectF box = p.fontMetrics().boundingRect(text).translated(at.toPoint()).adjusted(-3, -1, 3, 1);
    QColor back = theme().card;
    back.setAlpha(230);
    p.fillRect(box, back);
    p.setPen(colour);
    p.drawText(at, text);
}

}  // namespace

Graph::Graph(QWidget* parent) : QWidget(parent) {
    setMinimumSize(360, 300);
    setMouseTracking(true);
    setCursor(Qt::OpenHandCursor);
    pencil_.setStartValue(0.0);
    pencil_.setEndValue(1.0);
    pencil_.setDuration(2200);
    connect(&pencil_, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
        progress_ = v.toDouble();
        update();
    });
}

void Graph::plot(const ml::Expression& function, const ml::Variables& parameters) {
    sketch_ = {{[function, parameters](double x) {
                    ml::Variables variables = parameters;
                    variables["x"] = x;
                    return function.evaluate(variables);
                }},
               {},
               0};
    marks_ = true;
    ratio_ = 1;
    pencil_.stop();
    progress_ = 1;
    findBranch();
    update();
}

void Graph::draw(const ml::Sketch& sketch) {
    sketch_ = sketch;
    marks_ = sketch.marks;
    vertex_.reset();
    if (sketch.vertex) vertex_ = QPointF(sketch.vertex->first, sketch.vertex->second);
    // o «span» é a largura visível pedida
    home_ = span_ = sketch.span / 2 * std::min(width(), height()) / std::max(1, width());
    centre_ = start_ = {sketch.cx, sketch.cy};
    ratio_ = sketch.spanY > 0 ? height() / sketch.spanY / unit() : 1;
    findBranch();
    if (branch_ && sketch.spanY <= 0) {  // com a inversa, a vista tem de apanhar os pontos e os seus reflexos
        double low = 0, high = 0;
        for (const auto& [x, y] : sketch.points)
            for (const double v : {x, y})
                if (std::fabs(v) < 40) low = std::min(low, v), high = std::max(high, v);
        centre_ = start_ = {(low + high) / 2, (low + high) / 2};
        home_ = span_ = std::max(span_, (high - low) * 1.3 * std::min(width(), height()) / (2.0 * std::max(1, height())));
    }
    update();
}

void Graph::setInverse(ml::Branch mode, int colour) {
    inverse_ = mode;
    inverseColour_ = colour;
    findBranch();
    update();
}

void Graph::findBranch() {
    branch_.reset();
    if (inverse_ != ml::Branch::None && !sketch_.functions.empty()) branch_ = ml::invertibleBranch(sketch_.functions.front(), inverse_);
    if (changed) changed();
}

QString Graph::inverseNote(const ml::Lang& lang) const {
    if (inverse_ == ml::Branch::None || sketch_.functions.empty()) return {};
    if (!branch_) return QString::fromStdString(lang.tr("Uma função constante não tem inversa."));
    if (!std::isfinite(branch_->first) && !std::isfinite(branch_->second)) return {};
    return QString::fromStdString(lang.tr("A parte clara não pertence à inversa: só se inverte o ramo desenhado a cheio."));
}

void Graph::paintInverse(QPainter& p, double x0, double x1, double y0, double y1) {
    const Theme& t = theme();
    p.save();
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(t.muted, 1.6, Qt::DashLine));
    const double a = std::min(x0, y0), b = std::max(x1, y1);
    p.drawLine(screen(a, a), screen(b, b));
    const QColor colours[] = {t.coral, t.blue, t.green, t.muted};
    p.setPen(QPen(colours[inverseColour_ % 4], 2.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    // na inversa é a entrada de f que sobe na vertical; o que não pertence ao ramo vai esbatido
    const double step = (y1 - y0) / height() / 2;
    for (const bool solid : {false, true}) {
        p.setOpacity(solid ? 1 : .25);
        QPainterPath path;
        std::optional<double> previous;
        for (double v = y0; v <= y1; v += step) {
            const double x = sketch_.functions.front()(v);
            if (!std::isfinite(x) || (v >= branch_->first && v <= branch_->second) != solid) {
                previous.reset();
                continue;
            }
            const double px = std::clamp(screen(x, v).x(), -1.0 * width(), 2.0 * width()), py = screen(x, v).y();
            if (!previous || std::fabs(px - *previous) > width() / 2.0) path.moveTo(px, py);
            else path.lineTo(px, py);
            previous = px;
        }
        p.drawPath(path);
    }
    p.restore();
}

void Graph::setVertex(std::optional<QPointF> vertex) {
    vertex_ = vertex;
    update();
}

void Graph::showEvent(QShowEvent*) {
    if (traced_) return;
    traced_ = true;
    progress_ = 0;
    // primeiro escreve-se a página; só depois o gráfico
    whenPageWritten(this, [this] {
        if (progress_ >= 1) return;
        pencil_.setDuration(static_cast<int>((sketch_.functions.empty() ? 1800 : 3600) * pencilSlow()));
        pencil_.start();
    });
}

QPointF Graph::screen(double x, double y) const {
    return QPointF(width() / 2.0 + (x - centre_.x()) * unit(), height() / 2.0 - (y - centre_.y()) * unitY());
}

double Graph::value(double x) const { return sketch_.functions.front()(x); }

void Graph::zoom(double factor) {
    span_ = std::clamp(span_ * factor, 0.05, 1000.0);
    update();
}

void Graph::wheelEvent(QWheelEvent* event) {
    // sem Ctrl/Cmd, a roda continua a deslizar a folha
    if (!(event->modifiers() & Qt::ControlModifier)) return event->ignore();
    zoom(event->angleDelta().y() > 0 ? 0.9 : 1.1);
}

bool Graph::event(QEvent* event) {
    if (event->type() == QEvent::NativeGesture) {
        auto* gesture = static_cast<QNativeGestureEvent*>(event);
        if (gesture->gestureType() == Qt::ZoomNativeGesture) {
            zoom(1 / (1 + gesture->value()));
            return true;
        }
    }
    return QWidget::event(event);
}

void Graph::mousePressEvent(QMouseEvent* event) {
    drag_ = event->position().toPoint();
    pencil_.stop();
    progress_ = 1;
    update();
}

void Graph::mouseMoveEvent(QMouseEvent* event) {
    const QPoint at = event->position().toPoint();
    if (event->buttons() & Qt::LeftButton) {
        centre_ += QPointF((drag_.x() - at.x()) / unit(), (at.y() - drag_.y()) / unitY());
        drag_ = at;
    }
    read_ = centre_.x() + (at.x() - width() / 2.0) / unit();
    update();
}

void Graph::mouseDoubleClickEvent(QMouseEvent*) {  // repõe a vista
    span_ = home_;
    centre_ = start_;
    update();
}

void Graph::leaveEvent(QEvent*) {
    read_.reset();
    update();
}

void Graph::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const Theme& t = theme();
    p.fillRect(rect(), t.card);
    QFont small = font();
    small.setPixelSize(12);
    p.setFont(small);

    const double x0 = centre_.x() - width() / 2.0 / unit(), x1 = centre_.x() + width() / 2.0 / unit();
    const double y0 = centre_.y() - height() / 2.0 / unitY(), y1 = centre_.y() + height() / 2.0 / unitY();
    const double step = niceStep(x1 - x0, width()), stepY = niceStep(y1 - y0, height());
    p.setPen(QPen(t.grid, 1));
    for (double k = std::ceil(x0 / step); k * step <= x1; ++k) p.drawLine(screen(k * step, y0), screen(k * step, y1));
    for (double k = std::ceil(y0 / stepY); k * stepY <= y1; ++k) p.drawLine(screen(x0, k * stepY), screen(x1, k * stepY));
    // primeiro os eixos, traçados à régua; só depois a curva
    const bool curves = !sketch_.functions.empty();
    const bool ruled = curves && progress_ < .2;
    const double axes = ruled ? progress_ / .2 : 1.0;
    const double curveDone = std::clamp((progress_ - .2) / .45, 0.0, 1.0);
    // depois das curvas o lápis faz os tracejados e marca os pontos
    const double when = curves ? progress_ : .65 + .35 * progress_;
    const auto phase = [when](double from, double to) { return std::clamp((when - from) / (to - from), 0.0, 1.0); };
    const double lines = phase(.65, .79), guide = phase(.79, .895), dots = phase(.895, 1);
    const auto upTo = [dots](std::size_t n) { return static_cast<std::size_t>(std::ceil(dots * n)); };
    QPointF tip(-100, -100);
    p.setPen(QPen(t.muted, 1.4));
    const double acrossX = std::min(1.0, axes * 2), upY = std::max(0.0, axes * 2 - 1);
    p.drawLine(screen(x0, 0), screen(x0 + (x1 - x0) * acrossX, 0));
    if (upY > 0) p.drawLine(screen(0, y0), screen(0, y0 + (y1 - y0) * upY));
    for (double k = std::ceil(x0 / step); k * step <= x1; ++k)
        if (k != 0) p.drawText(screen(k * step, 0) + QPointF(-6, 15), number(k * step));
    for (double k = std::ceil(y0 / stepY); k * stepY <= y1; ++k)
        if (k != 0) p.drawText(screen(0, k * stepY) + QPointF(6, 4), number(k * stepY));

    const QColor colours[] = {t.coral, t.blue, t.green, t.muted};
    if (lines > 0 && !sketch_.area.empty()) {
        QPolygonF shape;
        for (const auto& [x, y] : sketch_.area) shape << screen(x, y);
        QColor fill = t.blue;
        fill.setAlpha(static_cast<int>(46 * lines));
        p.setPen(Qt::NoPen);
        p.setBrush(fill);
        p.drawPolygon(shape);
    }
    if (lines > 0) {
        for (const ml::Segment& s : sketch_.segments) {
            const QPointF a = screen(s.x0, s.y0), b = a + (screen(s.x1, s.y1) - a) * lines;
            if (lines < 1) tip = b;
            if (s.width > 0) {
                QColor fill = colours[s.colour % 4];
                fill.setAlpha(70);
                p.setPen(QPen(colours[s.colour % 4], 1));
                p.setBrush(fill);
                p.drawRect(QRectF(screen(s.x0 - s.width / 2, s.y0), screen(s.x0 + s.width / 2, s.y0 + (s.y1 - s.y0) * lines)).normalized());
                continue;
            }
            p.setPen(QPen(colours[s.colour % 4], s.pen > 0 ? s.pen : s.arrow ? 3 : 2.2, s.dashed ? Qt::DashLine : Qt::SolidLine, Qt::RoundCap));
            p.drawLine(a, b);
            if (!s.arrow || a == b) continue;
            const double angle = std::atan2(b.y() - a.y(), b.x() - a.x());
            const auto wing = [&](double turn) { return b - QPointF(std::cos(angle + turn), std::sin(angle + turn)) * 12; };
            p.setBrush(colours[s.colour % 4]);
            p.setPen(Qt::NoPen);
            p.drawPolygon(QPolygonF({b, wing(0.4), wing(-0.4)}));
        }
    }
    for (const auto& line : sketch_.dashed) {
        QPainterPath path;
        bool started = false;  // isEmpty() continua verdadeiro depois do primeiro moveTo
        for (int px = 0; lines > 0 && px <= width() * lines; ++px) {
            const double y = line(x0 + px / unit());
            if (!std::isfinite(y)) {
                started = false;
                continue;
            }
            if (!started) path.moveTo(screen(x0 + px / unit(), y));
            else path.lineTo(screen(x0 + px / unit(), y));
            started = true;
            if (lines < 1 && rect().contains(path.currentPosition().toPoint())) tip = path.currentPosition();
        }
        p.setPen(QPen(t.muted, 1.6, Qt::DashLine));
        p.setBrush(Qt::NoBrush);
        p.drawPath(path);
    }
    if (curves && !ruled) {
        for (std::size_t curve = 0; curve < sketch_.functions.size(); ++curve) {
        QPainterPath path;
        bool drawing = false;
        double previous = 0;
        const int end = static_cast<int>(width() * curveDone);
        for (int px = 0; px <= end; ++px) {
            const double x = x0 + px / unit(), y = sketch_.functions[curve](x), tall = y1 - y0;
            // interrompe a linha onde a função não existe ou salta (assíntotas)
            if (!std::isfinite(y) || y > y1 + tall || y < y0 - tall) {
                drawing = false;
                continue;
            }
            const QPointF at = screen(x, y);
            if (drawing && std::fabs(y - previous) < tall) path.lineTo(at);
            else path.moveTo(at);
            drawing = true;
            previous = y;
            if (curveDone < 1 && rect().contains(at.toPoint())) tip = at;
        }
        p.setPen(QPen(colours[curve % 4], 2.6, curve >= sketch_.dashFrom ? Qt::DashLine : Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        p.drawPath(path);
        }
        if (branch_ && lines > 0) {
            p.save();
            p.setClipRect(QRectF(0, 0, width() * lines, height()));
            paintInverse(p, x0, x1, y0, y1);
            p.restore();
        }

        if (vertex_ && guide > 0) {
            const QPointF v = screen(vertex_->x(), vertex_->y()), onX = screen(vertex_->x(), 0), onY = screen(0, vertex_->y());
            const QPointF down = v + (onX - v) * std::min(1.0, guide * 2), across = v + (onY - v) * std::max(0.0, guide * 2 - 1);
            p.setPen(QPen(t.blue, 1.8, Qt::DashLine));
            p.drawLine(v, down);
            if (guide > .5) p.drawLine(v, across);
            if (guide < 1) tip = guide > .5 ? across : down;
            else {
                p.setPen(Qt::NoPen);
                p.setBrush(t.blue);
                for (const QPointF& dot : {v, onX, onY}) p.drawEllipse(dot, 4.5, 4.5);
                tag(p, onX + QPointF(-10, vertex_->y() < 0 ? -8 : 20), number(vertex_->x()), t.blue);
                tag(p, onY + QPointF(vertex_->x() < 0 ? 8 : -34, 4), number(vertex_->y()), t.blue);
            }
        }

        // onde a curva toca nos eixos: mudanças de sinal (e não os saltos) e x = 0
        std::vector<QPointF> marks;
        const double d = 2 / unit();
        for (double a = x0; marks_ && a < x1 && marks.size() < 16; a += d) {
            double low = a, high = a + d, fl = value(low);
            const double fh = value(high);
            if (!std::isfinite(fl) || !std::isfinite(fh) || (fl > 0) == (fh > 0)) continue;
            for (int i = 0; i < 40; ++i) {
                const double mid = (low + high) / 2, fm = value(mid);
                if ((fm > 0) == (fl > 0)) low = mid, fl = fm;
                else high = mid;
            }
            if (std::fabs(value(low)) < 1e-5) marks.push_back({low, 0});
        }
        if (const double b = value(0); marks_ && std::isfinite(b)) marks.push_back({0, b});
        for (std::size_t i = 0; i < upTo(marks.size()); ++i) {
            const QPointF mark = marks[i], at = screen(mark.x(), mark.y());
            if (dots < 1) tip = at;
            QColor halo = t.green;
            halo.setAlpha(64);
            p.setPen(Qt::NoPen);
            p.setBrush(halo);
            p.drawEllipse(at, 10, 10);
            p.setPen(QPen(t.card, 1.5));
            p.setBrush(t.green);
            p.drawEllipse(at, 5.5, 5.5);
            if (marks.size() <= 4) tag(p, at + QPointF(9, 16), QString("(%1; %2)").arg(number(mark.x()), number(mark.y())), t.green);
        }
        if (marks_ && read_ && progress_ >= 1)
            tag(p, {10, height() - 10.0}, QString("x = %1   f(x) = %2").arg(number(*read_), number(value(*read_))), t.ink);
    }
    for (std::size_t i = 0; i < upTo(sketch_.points.size()); ++i) {
        const QPointF at = screen(sketch_.points[i].first, sketch_.points[i].second);
        if (dots < 1) tip = at;
        p.setPen(QPen(t.card, 1.5));
        p.setBrush(t.blue);
        p.drawEllipse(at, 5.5, 5.5);
        if (i < sketch_.labels.size()) tag(p, at + QPointF(8, -8), QString::fromStdString(sketch_.labels[i]), t.ink);
    }
    for (std::size_t i = 0; i < upTo(sketch_.holes.size()); ++i) {
        const QPointF at = screen(sketch_.holes[i].first, sketch_.holes[i].second);
        if (dots < 1) tip = at;
        p.setPen(QPen(t.coral, 2));
        p.setBrush(t.card);
        p.drawEllipse(at, 5, 5);
    }
    // o lápis (e a régua, enquanto traça os eixos) ficam por cima de tudo
    // à espera de que a página acabe de ser escrita, o gráfico é só a quadrícula
    if (progress_ > 0 && progress_ < 1) {
        if (ruled) {
            const bool vertical = axes >= .5;
            const QPointF at = vertical ? screen(0, y0 + (y1 - y0) * upY) : screen(x0 + (x1 - x0) * acrossX, 0);
            p.save();
            p.translate(vertical ? QPointF(screen(0, 0).x(), height()) : QPointF(0, screen(0, 0).y()));
            if (vertical) p.rotate(-90);
            const double length = vertical ? height() : width();
            p.setPen(QPen(QColor(120, 90, 30, 150), 1));
            p.setBrush(QColor(240, 205, 110, 120));
            p.drawRoundedRect(QRectF(4, 3, length - 8, 24), 3, 3);
            for (int mark = 12; mark < length - 8; mark += 8) p.drawLine(QPointF(mark, 3), QPointF(mark, mark % 40 == 12 ? 13 : 8));
            p.restore();
            tip = at;
        }
        drawPencil(p, tip);
    }
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(t.line, 2));
    p.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), 6, 6);
}

QWidget* inverseSwitch(Graph* graph, const std::string& topic, const ml::Lang& lang) {
    const ml::Branch mode = ml::inverseBranch(topic);
    if (mode == ml::Branch::None) return nullptr;
    auto* box = new QWidget;
    auto* layout = new QVBoxLayout(box);
    layout->setContentsMargins(0, 0, 0, 0);
    auto* check = new QCheckBox(QString::fromStdString(lang.tr("Mostrar a função inversa (verde) e a reta y = x")));
    check->setChecked(true);
    auto* note = new QLabel;
    note->setWordWrap(true);
    layout->addWidget(check);
    layout->addWidget(note);
    // o idioma é copiado: a página é refeita quando ele muda
    const auto write = [graph, note, lang] {
        const QString text = graph->inverseNote(lang);
        note->setText(text);
        note->setVisible(!text.isEmpty());
    };
    graph->changed = write;
    QObject::connect(check, &QCheckBox::toggled, box, [graph, mode](bool on) { graph->setInverse(on ? mode : ml::Branch::None); });
    graph->setInverse(mode);
    return box;
}

}  // namespace app
