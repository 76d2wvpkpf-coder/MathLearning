#include "scrolling.h"

#include <QAbstractScrollArea>
#include <QApplication>
#include <QComboBox>
#include <QEvent>
#include <QGraphicsOpacityEffect>
#include <QPointer>
#include <QScrollBar>
#include <QTimer>
#include <QVariantAnimation>
#include <QWheelEvent>
#include <cmath>

namespace app {
namespace {

/// O elástico de uma área: quanto mais se puxa para lá do limite, mais custa.
class Bounce : public QObject {
public:
    explicit Bounce(QAbstractScrollArea* area) : QObject(area), area_(area) {
        setObjectName("bounce");
        // o tempo, em segundos, desde que a mola foi largada
        back_.setStartValue(0.0);
        back_.setEndValue(seconds);
        back_.setDuration(int(seconds * 1000));
        connect(&back_, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
            if (back_.state() != QAbstractAnimation::Running) return;
            const double t = v.toDouble();
            show(t >= seconds ? 0 : (from_ + (speed_ + stiffness * from_) * t) * std::exp(-stiffness * t));
        });
        // um rato sem "largar os dedos": volta sozinho
        release_.setSingleShot(true);
        connect(&release_, &QTimer::timeout, this, [this] { settle(); });
    }

    bool active() const { return offset_ != 0; }

    /// `delta` é o que se puxou para lá do limite (positivo = para baixo).
    void pull(double delta, Qt::ScrollPhase phase) {
        if (phase == Qt::ScrollMomentum) {  // o embalo dá um só toque no fim
            if (spent_ || std::fabs(delta) < 1) return;
            spent_ = true;
            raw_ = 0;
            // bate no limite com a velocidade que trazia: avança um pouco e volta, sem solavanco
            spring(std::clamp(delta * 45, -1100.0, 1100.0));
            return;
        }
        spent_ = false;
        if (back_.state() == QAbstractAnimation::Running) {
            back_.stop();
            raw_ = unstretch(offset_);
        }
        raw_ += delta;
        show(stretch(raw_));
        if (phase == Qt::NoScrollPhase) release_.start(90);
        else release_.start(600);  // se o fim do gesto se perder
    }

    /// Deslizar no sentido contrário, ainda esticado: primeiro encolhe.
    void relax(double delta, Qt::ScrollPhase phase) {
        const double before = raw_;
        pull(delta, phase);
        if (before * raw_ < 0) {
            raw_ = 0;
            show(0);
        }
    }

    void settle() {
        release_.stop();
        raw_ = 0;
        if (offset_ == 0 || back_.state() == QAbstractAnimation::Running) return;
        spring(0);
    }

private:
    static constexpr double stiffness = 10.5;  // quanto maior, mais depressa volta
    static constexpr double seconds = .75;

    /// Uma mola que não passa do sítio (amortecimento crítico), a partir de onde a folha está.
    void spring(double speed) {
        back_.stop();
        from_ = offset_;
        speed_ = speed;
        back_.start();
    }

    double room() const { return std::max(160, area_->viewport()->height()); }
    double stretch(double raw) const {
        const double h = room(), x = std::fabs(raw);
        return std::copysign((1 - 1 / (x * .46 / h + 1)) * h, raw);
    }
    double unstretch(double offset) const {
        const double h = room(), y = std::min(std::fabs(offset), h * .9);
        return std::copysign((1 / (1 - y / h) - 1) * h / .46, offset);
    }
    void show(double offset) {
        QWidget* view = area_->viewport();
        if (offset_ == 0) home_ = view->pos();
        offset_ = std::fabs(offset) < .5 ? 0 : offset;
        view->move(home_.x(), home_.y() + qRound(offset_));
    }

    QAbstractScrollArea* area_;
    QVariantAnimation back_;
    QTimer release_;
    QPoint home_;
    double raw_ = 0, offset_ = 0;
    double from_ = 0, speed_ = 0;  // a mola: posição e velocidade ao ser largada
    bool spent_ = false;
};

/// A barra de deslocamento: invisível, aparece enquanto se desliza (ou com o rato em cima).
class Fading : public QObject {
public:
    explicit Fading(QScrollBar* bar) : QObject(bar), bar_(bar), effect_(new QGraphicsOpacityEffect(bar)) {
        effect_->setOpacity(0);
        bar->setGraphicsEffect(effect_);
        fade_.setDuration(280);
        connect(&fade_, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
            if (fade_.state() == QAbstractAnimation::Running) effect_->setOpacity(v.toDouble());
        });
        wait_.setSingleShot(true);
        wait_.setInterval(900);
        connect(&wait_, &QTimer::timeout, this, [this] {
            if (bar_->underMouse() || bar_->isSliderDown()) return wait_.start();
            fade_.stop();
            fade_.setStartValue(effect_->opacity());
            fade_.setEndValue(0.0);
            fade_.start();
        });
        connect(bar, &QScrollBar::valueChanged, this, [this] { wake(); });
    }

    void wake() {
        fade_.stop();
        effect_->setOpacity(1);
        wait_.start();
    }

private:
    QScrollBar* bar_;
    QGraphicsOpacityEffect* effect_;
    QVariantAnimation fade_;
    QTimer wait_;
};

template <class T>
T* helper(QObject* owner) {
    for (QObject* child : owner->children())
        if (auto* found = dynamic_cast<T*>(child)) return found;
    return nullptr;
}

bool canScroll(const QAbstractScrollArea* area, double delta) {
    const QScrollBar* bar = area->verticalScrollBar();
    return delta > 0 ? bar->value() > bar->minimum() : bar->value() < bar->maximum();
}

class Scrolling : public QObject {
public:
    using QObject::QObject;

    bool eventFilter(QObject* object, QEvent* event) override {
        const auto type = event->type();
        if (type != QEvent::Wheel && type != QEvent::Polish && type != QEvent::Enter) return false;
        if (!object->isWidgetType()) return false;
        if (type == QEvent::Wheel && qEnvironmentVariableIsSet("DBG")) qWarning() << "W" << object->metaObject()->className() << object->objectName() << object->parent()->metaObject()->className() << static_cast<QWheelEvent*>(event)->isAccepted() << static_cast<QWheelEvent*>(event)->phase();
        if (auto* bar = qobject_cast<QScrollBar*>(object)) {
            auto* fading = helper<Fading>(bar);
            if (type == QEvent::Polish && !fading) new Fading(bar);
            else if (type == QEvent::Enter && fading) fading->wake();
            return false;
        }
        if (type != QEvent::Wheel) return false;
        auto* wheel = static_cast<QWheelEvent*>(event);
        if (wheel->modifiers() & (Qt::ControlModifier | Qt::MetaModifier)) return false;
        // as áreas que se deslizam à volta do que recebeu o gesto, de dentro para fora (o Qt só mostra
        // o gesto a este filtro no primeiro elemento, por isso é daqui que se olha para cima)
        auto* widget = static_cast<QWidget*>(object);
        if (widget->window()->windowType() == Qt::Popup) return false;
        QList<QAbstractScrollArea*> areas;
        for (QWidget* w = widget; w; w = w->parentWidget()) {
            if (qobject_cast<QAbstractSlider*>(w) || qobject_cast<QComboBox*>(w)) return false;  // usam eles o gesto
            if (auto* area = qobject_cast<QAbstractScrollArea*>(w->parentWidget()); area && area->viewport() == w) areas.push_back(area);
        }
        if (areas.isEmpty()) return false;
        const auto phase = wheel->phase();
        if (phase == Qt::ScrollEnd || phase == Qt::ScrollBegin) {
            if (phase == Qt::ScrollEnd)
                for (auto* area : areas)
                    if (auto* bounce = helper<Bounce>(area)) bounce->settle();
            return false;
        }
        const QPoint pixels = wheel->pixelDelta(), angle = wheel->angleDelta();
        const double dy = !pixels.isNull() ? pixels.y() : angle.y() / 120.0 * 40;
        const double dx = !pixels.isNull() ? pixels.x() : angle.x() / 120.0 * 40;
        if (dy == 0 || std::fabs(dx) > std::fabs(dy)) return false;
        for (auto* area : areas) {
            auto* bounce = helper<Bounce>(area);
            if (bounce && bounce->active() && canScroll(area, dy)) {
                bounce->relax(dy, phase);
                wheel->accept();
                return true;
            }
        }
        for (auto* area : areas)
            if (canScroll(area, dy)) return false;
        // estica a folha que se estava a ler; se nenhuma tem para onde andar, a página toda
        QAbstractScrollArea* stretched = areas.last();
        for (auto* area : areas)
            if (area->verticalScrollBar()->maximum() > area->verticalScrollBar()->minimum()) {
                stretched = area;
                break;
            }
        auto* bounce = helper<Bounce>(stretched);
        if (!bounce) bounce = new Bounce(stretched);
        bounce->pull(dy, phase);
        wheel->accept();
        return true;
    }
};

}  // namespace

void installNativeScrolling() {
    static Scrolling* scrolling = nullptr;
    if (!scrolling) qApp->installEventFilter(scrolling = new Scrolling(qApp));
}

}  // namespace app
