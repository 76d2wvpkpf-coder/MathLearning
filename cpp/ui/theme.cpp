#include "theme.h"

#include "bookmarks.h"
#include "scrolling.h"

#include <QAbstractButton>
#include <QAbstractScrollArea>
#include <QApplication>
#include <QComboBox>
#include <QDate>
#include <QLocale>
#include <QEvent>
#include <QHoverEvent>
#include <QSlider>
#include <QTabBar>
#include <QVariantAnimation>
#include <QMap>
#include <QPainter>
#include <QPalette>
#include <QPushButton>
#include <QSvgRenderer>

namespace app {
namespace {

Theme current;

Theme day() {
    return {false, "#ad8760", "#fdfbf3", "#fffefa", "#1c2a6b", "#646a85", "#b9c3de", "#d3e0ef", "#1f49c7",
            "#e6ecff", "#d5342c", "#1b7a45", "#e3f4e4", "#c4222b", "#ffe7e4", "#ffe45c", "#fff6b8", "#b5322f", "#e8706a"};
}

Theme evening() {
    return {true,      "#34271b", "#d6c7a4", "#ded0ae", "#322a3f", "#5d5344", "#ab9a76", "#c2b595", "#2b468c",
            "#cbc3b0", "#9c332b", "#2b5f3b", "#c5cba0", "#96242a", "#dcb9a0", "#e3c25c", "#dfcb8c", "#713b2c", "#b9786a"};
}

QString styleSheet(const Theme& t) {
    QString css = R"(
QMainWindow { background: @desk; }
QWidget#desk { background-color: @desk; background-image: url(:/texturas/madeira.png); }
QWidget#cover { background-color: @cover; background-image: url(:/texturas/couro.png); border-bottom: 2px dashed rgba(243,220,174,128); }
QWidget#cover QLabel { color: #fff; }
QWidget#cover QComboBox, QWidget#cover QPushButton#letter { font-size: 14px; color: @ink; padding-top: 2px; padding-bottom: 2px; }
QPushButton#burger { margin: 0; background: transparent; border: 1px solid rgba(255,255,255,128); border-radius: 12px; padding: 0; }
QLabel#brand { font-family: Caveat; font-weight: bold; font-size: 35px; color: #fdf3d8; }
QLabel { color: @ink; background: transparent; }
QLabel#lesson, QLabel#sub, QLabel#hint { color: @muted; }
QLabel#title { font-size: 35px; font-weight: bold; color: @coral; border-bottom: 5px double @coral; padding: 0 8px 2px 0; }
QLabel#heading { font-size: 24px; font-weight: bold; color: @coral; }
QLabel#note { background: @note; color: @ink; padding: 10px 14px; border-radius: 3px; }
QWidget#clear, QStackedWidget, QScrollArea, QScrollArea > QWidget > QWidget { background: transparent; border: 0; }
QTextBrowser { background: transparent; border: 0; color: @ink; }
QFrame#card { background: @card; border: 2px solid @line; border-radius: 12px; margin: 0 3px 3px 0; }
QTextBrowser#sheetText { background: @card; border: 2px solid @line; border-radius: 14px; padding: 10px; }
QTabBar { background: transparent; }
QTabBar::tab { background: @card; color: @ink; border: 2px solid @line; border-bottom: 0;
  border-top-left-radius: 12px; border-top-right-radius: 12px; padding: 10px 16px; margin-right: 6px; }
QTabBar::tab:selected { background: @marker; border-color: @ink; }
QFrame#rule { background: @line; max-height: 2px; min-height: 2px; }
QPushButton { background: @card; color: @ink; border: 2px solid @ink; border-top-left-radius: 6px;
  border-bottom-right-radius: 5px; border-top-right-radius: 3px; border-bottom-left-radius: 3px; padding: 6px 14px; margin: 0 2px 2px 0; }
QPushButton:pressed { margin: 1px 1px 1px 1px; }
QLabel#heading { font-size: 21px; color: @coral; }
QLabel#group { font-size: 26px; font-weight: bold; color: @ink; padding-top: 4px; }
QLabel#text { color: @ink; }
QPushButton#calc { margin: 0 3px 3px 0; border: 0; border-radius: 4px; background: @note; }
QLabel#error { color: @red; }
QPushButton:hover { border-color: @blue; }
QPushButton#fold { margin: 0; border: 0; background: transparent; text-align: left; font-size: 23px; color: @coral; padding: 2px; }
QLineEdit#expression { font-size: 22px; }
QPushButton#primary { background: @blue; color: @card; }
QPushButton#falar { margin: 0; padding: 0; border: 1px solid @line; border-radius: 13px; background: @card; }
QPushButton#falar[speaking="true"] { background: @blueSoft; border: 2px solid @blue; }
QPushButton#sug { margin: 0; border: 1px solid @line; border-radius: 14px; padding: 3px 12px; min-width: 24px; }
QPushButton:disabled { color: @muted; border-color: @line; }
QPushButton[state="ok"] { background: @greenSoft; border-color: @green; color: @ink; }
QPushButton[state="no"] { background: @redSoft; border-color: @red; color: @ink; }
QLineEdit { background: transparent; color: @blue; border: 0; border-bottom: 2px solid @ink; padding: 4px; }
QPushButton#letter { background: @card; color: @ink; border: 2px solid @ink; border-radius: 9px; padding: 4px 14px; }
QPushButton#lcard { background: @card; color: @ink; border: 2px solid @line; border-radius: 10px; padding: 6px; }
QPushButton#lcard:checked { background: @marker; border-color: @ink; }
QComboBox { background: @card; color: @ink; border: 2px solid @ink; border-radius: 9px; padding: 4px 10px; }
QComboBox QAbstractItemView { background: @card; color: @ink; selection-background-color: @marker; selection-color: @ink; }
QTableWidget { background: @card; color: @ink; border: 2px solid @line; gridline-color: @line; }
QHeaderView::section { background: @blueSoft; color: @ink; border: 1px solid @line; padding: 4px; }
QSlider::groove:horizontal { height: 6px; background: @grid; border-radius: 3px; }
QSlider::sub-page:horizontal { background: @blue; border-radius: 3px; }
QSlider::handle:horizontal { background: @card; border: 2px solid @ink; width: 16px; height: 16px; margin: -7px 0; border-radius: 10px; }
QSlider::handle:horizontal:hover { background: @marker; border-color: @blue; }
QSlider::handle:horizontal:pressed { background: @marker; }
QSlider:horizontal { min-height: 26px; }
QScrollBar:vertical { background: transparent; width: 9px; margin: 0; }
QScrollBar::handle:vertical { background: @line; border-radius: 4px; min-height: 30px; }
QScrollBar:horizontal { background: transparent; height: 9px; margin: 0; }
QScrollBar::handle:horizontal { background: @line; border-radius: 4px; min-width: 30px; }
QScrollBar::add-line, QScrollBar::sub-line, QScrollBar::add-page, QScrollBar::sub-page { background: transparent; height: 0; width: 0; }
)";
    // os nomes mais compridos primeiro, para @green não apanhar @greenSoft
    const std::pair<const char*, QColor> colours[] = {
        {"@greenSoft", t.greenSoft}, {"@blueSoft", t.blueSoft}, {"@redSoft", t.redSoft}, {"@desk", t.desk},
        {"@card", t.card}, {"@ink", t.ink}, {"@muted", t.muted}, {"@line", t.line}, {"@grid", t.grid},
        {"@blue", t.blue}, {"@coral", t.coral}, {"@green", t.green}, {"@red", t.red}, {"@marker", t.marker},
        {"@note", t.note}, {"@cover", t.cover}};
    for (const auto& [name, colour] : colours) css.replace(name, colour.name());
    return css;
}

/// As sombras da versão em Swift (box-shadow), que as folhas de estilo do Qt não sabem fazer:
/// desenham-se na margem deixada à volta, antes de o botão ou o cartão se pintarem.
class Shadows : public QObject {
public:
    using QObject::QObject;

    bool eventFilter(QObject* object, QEvent* event) override {
        if (event->type() != QEvent::Paint) return false;
        auto* widget = static_cast<QWidget*>(object->isWidgetType() ? object : nullptr);
        if (!widget) return false;
        const auto* button = qobject_cast<QPushButton*>(widget);
        const QString name = widget->objectName();
        const bool card = name == QLatin1String("card");
        if (!card && (!button || button->isFlat() || button->isDown() || !button->isEnabled() || name == QLatin1String("sug") || name == QLatin1String("falar") ||
                      name == QLatin1String("burger") || name == QLatin1String("fold")))
            return false;
        QPainter p(widget);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, card ? 16 : 34));
        const int offset = card ? 3 : 2;
        p.drawRoundedRect(QRectF(widget->rect()).adjusted(offset, offset, 0, 0), card ? 12 : 5, card ? 12 : 5);
        return false;
    }
};

/// O brilho que aparece por cima do que se pode clicar quando o rato lá passa: uma tinta leve
/// que surge aos poucos e um traço que cresce do meio. Não mexe na disposição nem apanha o rato.
class Glow : public QWidget {
public:
    explicit Glow(QWidget* host) : QWidget(host) {
        setObjectName("glow");
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setAttribute(Qt::WA_NoSystemBackground);
        fade_.setDuration(190);
        fade_.setEasingCurve(QEasingCurve::OutCubic);
        QObject::connect(&fade_, &QVariantAnimation::valueChanged, this, [this] { update(); });
        slide_.setDuration(220);
        slide_.setEasingCurve(QEasingCurve::OutCubic);
        QObject::connect(&slide_, &QVariantAnimation::valueChanged, this,
                         [this](const QVariant& area) { setGeometry(area.toRect()); });
        QObject::connect(&fade_, &QVariantAnimation::finished, this, [this] {
            if (fade_.endValue().toDouble() == 0) deleteLater();
        });
    }

    /// Nos separadores o brilho desliza até ao novo, em vez de saltar; apagado, aparece logo lá.
    void moveTo(const QRect& area) {
        if (area == target_) return;
        target_ = area;
        slide_.stop();
        if (value() < .05 || geometry().isEmpty()) return setGeometry(area);
        slide_.setStartValue(geometry());
        slide_.setEndValue(area);
        slide_.start();
    }

    const QRect& target() const { return target_; }

    void go(double to) {
        if (wanted_ == to) return;  // o rato a mexer no mesmo sítio não recomeça o brilho
        wanted_ = to;
        const double from = value();
        fade_.stop();
        fade_.setStartValue(from);
        fade_.setEndValue(to);
        fade_.start();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        const double v = value();
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        QColor tint = current.night ? QColor("#2b468c") : QColor("#1f49c7");
        tint.setAlphaF(.10 * v);
        p.setBrush(tint);
        p.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -2, -2), 8, 8);
        tint.setAlphaF(.85 * v);
        p.setBrush(tint);
        const double half = std::max(0.0, width() / 2.0 - 7) * v;
        p.drawRoundedRect(QRectF(width() / 2.0 - half, height() - 5, half * 2, 2.6), 1.3, 1.3);
    }

private:
    double value() const { return fade_.currentValue().isValid() ? fade_.currentValue().toDouble() : 0; }

    QVariantAnimation fade_, slide_;
    QRect target_;
    double wanted_ = -1;
};

class Hovering : public QObject {
public:
    using QObject::QObject;

    bool eventFilter(QObject* object, QEvent* event) override {
        const auto type = event->type();
        if (type != QEvent::Enter && type != QEvent::Leave && type != QEvent::HoverMove && type != QEvent::Resize &&
            type != QEvent::MouseButtonRelease) return false;
        if (!object->isWidgetType()) return false;
        auto* widget = static_cast<QWidget*>(object);
        if (!clickable(widget)) return false;
        // (sem Q_OBJECT, findChild<Glow*> devolvia qualquer outro filho)
        Glow* glow = nullptr;
        for (QObject* child : widget->children())
            if (auto* found = dynamic_cast<Glow*>(child)) glow = found;
        if (type == QEvent::Leave) {
            if (glow) glow->go(0);
            return false;
        }
        if (type == QEvent::Resize) {
            // nos separadores que mudaram de largura o brilho ficava no sítio antigo: apaga-se
            if (glow && qobject_cast<QTabBar*>(widget)) glow->go(0);
            else if (glow) glow->moveTo(widget->rect());
            return false;
        }
        // sem isto o QTabBar não avisa quando o rato passa de um separador para outro
        if (type == QEvent::Enter && qobject_cast<QTabBar*>(widget)) widget->setAttribute(Qt::WA_Hover);
        QRect area = widget->rect();
        // nos separadores, só o que está debaixo do rato
        if (auto* tabs = qobject_cast<QTabBar*>(widget)) {
            const QPoint at = tabs->mapFromGlobal(QCursor::pos());
            const int index = tabs->tabAt(type == QEvent::HoverMove ? static_cast<QHoverEvent*>(event)->position().toPoint() : at);
            if (index < 0 || index == tabs->currentIndex()) {
                if (glow) glow->go(0);
                return false;
            }
            area = tabs->tabRect(index).adjusted(0, 0, -5, 0);
        } else if (type == QEvent::HoverMove || type == QEvent::MouseButtonRelease) {
            return false;
        }
        if (!glow) {
            glow = new Glow(widget);
            glow->moveTo(area);
            glow->show();
        } else {
            glow->moveTo(area);
        }
        glow->raise();
        glow->go(1);
        return false;
    }

private:
    static bool clickable(QWidget* widget) {
        if (!widget->isEnabled() || widget->objectName() == QLatin1String("glow") || widget->objectName() == QLatin1String("tile")) return false;
        if (qobject_cast<QAbstractButton*>(widget) || qobject_cast<QComboBox*>(widget) || qobject_cast<QTabBar*>(widget))
            return true;
        // títulos e cartões que também abrem com um clique (não o texto, que muda de cursor sozinho)
        return widget->testAttribute(Qt::WA_SetCursor) && widget->cursor().shape() == Qt::PointingHandCursor &&
               !qobject_cast<QAbstractScrollArea*>(widget->parentWidget()) && !dynamic_cast<Bookmarks*>(widget);
    }
};

}  // namespace

const Theme& theme() { return current; }

void applyTheme(bool night) {
    current = night ? evening() : day();
    // paleta própria: sem ela, o modo escuro do sistema pinta o texto de branco sobre o papel
    QPalette palette;
    for (const auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText, QPalette::ToolTipText})
        palette.setColor(role, current.ink);
    for (const auto role : {QPalette::Window, QPalette::Base, QPalette::Button, QPalette::ToolTipBase})
        palette.setColor(role, current.card);
    palette.setColor(QPalette::AlternateBase, current.paper);
    palette.setColor(QPalette::PlaceholderText, current.muted);
    palette.setColor(QPalette::Highlight, current.marker);
    palette.setColor(QPalette::HighlightedText, current.ink);
    QApplication::setPalette(palette);
    static Shadows* shadows = nullptr;
    if (!shadows) qApp->installEventFilter(shadows = new Shadows(qApp));
    static Hovering* hovering = nullptr;
    if (!hovering) qApp->installEventFilter(hovering = new Hovering(qApp));
    installNativeScrolling();
    qApp->setStyleSheet(styleSheet(current));
}

QString longDate(const QString& language) {
    const QString format = language.startsWith("en") ? "MMMM d, yyyy" : "d 'de' MMMM 'de' yyyy";
    return QLocale(language).toString(QDate::currentDate(), format);
}

QIcon icon(const QString& name, const QColor& colour) {
    static const QMap<QString, QString> shapes{
        {"perceber", "M9 18h6M10 21h4M12 3a6 6 0 0 0-4 10.5c.8.8 1 1.6 1 2.5h6c0-.9.2-1.7 1-2.5A6 6 0 0 0 12 3Z"},
        {"teoria", "M12 6C10 4.5 7 4 3 4.5v14c4-.5 7 0 9 1.5 2-1.5 5-2 9-1.5v-14c-4-.5-7 0-9 1.5Zm0 0v14"},
        {"explorar", "M4 3v17h17M7 16c3-1 3-9 6-9s2 6 6 4"},
        {"exemplo", "m4 20 1-4L16 5l3 3L8 19Zm10-13 3 3"},
        {"animacoes", "M9 5l10 7-10 7ZM3 8h3M2 12h4M3 16h3"},
        {"teste", "M9 4h6v3H9zM9 5.5H5V21h14V5.5h-4M8.5 14l2.5 2.5 4.5-5"},
        {"menu", "M4 7h16M4 12h16M4 17h16"},
        {"falar", "M4 9.5h3.5L12 5.5v13l-4.5-4H4zM15.5 9c1.3 1.6 1.3 4.4 0 6M18 6.5c2.8 3 2.8 8 0 11"},
        {"seguinte", "M4 12h15M13 6l6 6-6 6"},
        {"matriz", "M8 4H4v16h4M16 4h4v16h-4M9 9h.01M15 9h.01M9 15h.01M15 15h.01"},
        {"resolver", "M4 13l5 5L20 6"},
        {"dado", "M7 4h10a3 3 0 0 1 3 3v10a3 3 0 0 1-3 3H7a3 3 0 0 1-3-3V7a3 3 0 0 1 3-3ZM8.5 8.5h.01M15.5 8.5h.01M12 12h.01M8.5 15.5h.01M15.5 15.5h.01"},
        {"mais", "M3 17c4 0 4-10 8-10M18 12v8M14 16h8"},
        {"borracha", "m8 20-4.5-4.5L14 5l6 6-9 9Zm0 0h12M9 10l6 6"},
        {"comecar", "M7 4l13 8-13 8Z"},
        {"area", "M4 3v17h17M7 20v-7c4-6 7 2 11-5v12"},
        {"idioma", "M3 12a9 9 0 1 0 18 0a9 9 0 1 0-18 0M3 12h18M12 3c3 3 3 15 0 18M12 3c-3 3-3 15 0 18"},
        {"letra", "M3 19 8.5 5 14 19M5 14h7M21 12v7M21 14c-4-3-6 1-5 3s4 2 5-1"},
        {"noite", "M20 14.5A8.5 8.5 0 1 1 9.5 4a7 7 0 0 0 10.500 10.500Z"}};
    const QString svg = QStringLiteral(
        "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24' fill='none' stroke='%1' stroke-width='1.8' "
        "stroke-linecap='round' stroke-linejoin='round'><path d='%2'/></svg>").arg(colour.name(), shapes.value(name));
    QSvgRenderer renderer(svg.toUtf8());
    QPixmap pixmap(64, 64);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    renderer.render(&painter);
    return QIcon(pixmap);
}

}  // namespace app
