#include "mathedit.h"

#include <QClipboard>
#include <QHelpEvent>
#include <QGuiApplication>
#include <QInputMethodEvent>
#include <QKeyEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QGraphicsOpacityEffect>
#include <QLabel>
#include <QRegularExpression>
#include <QVariantAnimation>
#include <QToolTip>
#include <algorithm>
#include <cmath>

#include "ml/cas.h"
#include "ml/plaintext.h"
#include "ml/speech.h"
#include "speaking.h"
#include "theme.h"

namespace app {
namespace {

using Kind = ml::MathItem::Kind;

constexpr double base = 22;     // letra das expressões, em píxeis
constexpr double margin = 10;

double smaller(double pixels) { return std::max(13.0, pixels * .72); }

QString shown(const std::string& c) {
    if (c == "-") return QString(QChar(0x2212));
    if (c == "*") return QString(QChar(0x00B7));
    return QString::fromStdString(c);
}

bool spaced(const std::string& c) {
    return c == "+" || c == "-" || c == "−" || c == "=" || c == "<" || c == ">" || c == "≤" || c == "≥";
}

}  // namespace

MathEdit::MathEdit(const QString& text, QWidget* parent) : QWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_InputMethodEnabled);  // para o ^ dos teclados portugueses
    setCursor(Qt::IBeamCursor);
    blink_.setInterval(530);
    connect(&blink_, &QTimer::timeout, this, [this] {
        lit_ = !lit_;
        update();
    });
    setText(text);
    if (canSpeak()) {
        auto* say = new QPushButton(this);
        say->setObjectName("falar");
        say->setIcon(icon("falar", theme().blue));
        say->setIconSize({16, 16});
        say->setFixedSize(26, 26);
        say->setCursor(Qt::PointingHandCursor);
        say->setFocusPolicy(Qt::NoFocus);
        connect(say, &QPushButton::clicked, this, [this, say] {
            const std::string written = this->text().toStdString(), code = speakingLanguage().toStdString();
            std::string said;
            try {
                said = ml::speakMath(ml::previewLatex(written, ml::Lang{}), code);
            } catch (const std::exception&) {  // ainda a meio: lê-se como está
                said = ml::speakText(written, code);
            }
            speakSentence(QString::fromStdString(said), say);
        });
    }
}

void MathEdit::setText(const QString& text) {
    typed_.reset();
    editor_.set(text.toStdString());
    edited();
}

void MathEdit::setTyped(const QString& written) {
    typed_ = written;
    render();
}

QString MathEdit::written() const {
    if (typed_ && editor_.path() == typedPath_ && editor_.position() == typedPosition_) return *typed_;
    return text();
}

bool MathEdit::typing() {
    if (all_ || editor_.empty()) {
        if (all_) editor_.clear();
        typed_ = QString();
        return true;
    }
    if (typed_ && editor_.path() == typedPath_ && editor_.position() == typedPosition_) return true;
    // no fim de tudo, continua-se a escrever a partir do que lá está
    if (editor_.path().empty() && editor_.position() == editor_.root().size()) {
        typed_ = text();
        return true;
    }
    typed_.reset();
    return false;
}

void MathEdit::render(const QString& pending) {
    editor_.clear();
    const QString written = *typed_ + pending;
    if (!written.isEmpty()) editor_.insert(ml::fromPlainText(written.toStdString() + "¦"));
    typedPath_ = editor_.path();
    typedPosition_ = editor_.position();
    all_ = false;
    edited();
}

void MathEdit::flash() {
    static const std::pair<const char*, const char*> swaps[] = {
        {"(raiz|sqrt)\\($", "√"}, {"cbrt\\($", "∛"}, {"abs\\($", "|x|"}, {"derivada\\($", "d⁄dx"}, {"(integral|primitiva)\\($", "int"},
        {"limite\\($", "lim"}, {"somat[óo]rio\\($", "sum"}, {"(infinito|inf)$", "∞"}, {"pi$", "π"}, {"<=$", "≤"}, {">=$", "≥"}, {"->$", "→"},
        {"ao quadrado$", "x²"}, {"ao cubo$", "x³"}, {"(sobre|dividido por)$", "a⁄b"}, {"(vezes|\\*)$", "·"}, {"\\bmais$", "+"},
        {"\\bmenos$", "−"}, {"\\^-?[\\dxn]$", "xⁿ"}, {"/$", "a⁄b"}};
    for (const auto& [pattern, symbol] : swaps) {
        const auto found = QRegularExpression(QString::fromUtf8(pattern), QRegularExpression::CaseInsensitiveOption).match(*typed_);
        if (!found.hasMatch()) continue;
        QString from = found.captured();
        if (from.endsWith('(')) from.chop(1);
        auto* fade = new QVariantAnimation(this);
        fade->setStartValue(1.0);
        fade->setEndValue(0.0);
        fade->setDuration(900);
        connect(fade, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) { swap_ = v.toDouble(), update(); });
        fade->start(QAbstractAnimation::DeleteWhenStopped);
        // o balão com o antes e o depois, por cima da caixa
        QWidget* top = window();
        for (QLabel* old : top->findChildren<QLabel*>("troca")) delete old;
        auto* chip = new QLabel(top);
        chip->setObjectName("troca");
        chip->setAttribute(Qt::WA_TransparentForMouseEvents);
        chip->setText(QStringLiteral("<s>%1</s>&nbsp;&nbsp;<span style='color:#0a60d0'><b>%2</b></span>")
                          .arg(from.toHtmlEscaped(), QString::fromUtf8(symbol).toHtmlEscaped()));
        chip->setStyleSheet(QString("background:%1; color:%2; border:1px solid %3; border-radius:9px; padding:3px 10px;")
                                .arg(theme().card.name(), theme().ink.name(), theme().line.name()));
        chip->adjustSize();
        chip->move(mapTo(top, QPoint(12, -chip->height() - 2)));
        auto* veil = new QGraphicsOpacityEffect(chip);
        chip->setGraphicsEffect(veil);
        auto* life = new QVariantAnimation(chip);
        life->setStartValue(0.0);
        life->setKeyValueAt(.12, 1.0);
        life->setKeyValueAt(.75, 1.0);
        life->setEndValue(0.0);
        life->setDuration(1300);
        connect(life, &QVariantAnimation::valueChanged, veil, [veil](const QVariant& v) { veil->setOpacity(v.toDouble()); });
        connect(life, &QVariantAnimation::finished, chip, &QObject::deleteLater);
        life->start();
        chip->show();
        return;
    }
}

void MathEdit::insert(const QString& piece) {
    // as teclas do ecrã também contam como escrita, menos as que abrem várias caixas
    const qsizetype mark = piece.indexOf(QStringLiteral("¦"));
    const bool simple = mark < 0 || QStringLiteral("¦)¦|").contains(piece.mid(mark));
    if (simple && typing()) {
        *typed_ += mark < 0 ? piece : piece.left(mark);
        render();
        flash();
        return;
    }
    typed_.reset();
    if (all_) editor_.clear();
    editor_.insert(piece.toStdString());
    edited();
}

void MathEdit::edited() {
    all_ = false;
    lit_ = true;
    const Size size = measure(editor_.root(), base);
    setFixedHeight(static_cast<int>(std::ceil(std::max(size.ascent + size.descent, base * 1.4) + 2 * margin)));
    update();
    if (changed) changed();
}

QFont MathEdit::sized(double pixels) const {
    QFont f = font();
    f.setPixelSize(static_cast<int>(std::lround(pixels)));
    return f;
}

MathEdit::Size MathEdit::measure(const ml::MathRow& row, double pixels) const {
    const QFontMetricsF m(sized(pixels));
    Size out{0, pixels * .78, pixels * .28};
    if (row.empty()) out.width = pixels * .6;  // o quadradinho de uma caixa vazia
    for (const ml::MathItem& item : row) {
        const Size s = measure(item, pixels);
        out.width += s.width;
        out.ascent = std::max(out.ascent, s.ascent);
        out.descent = std::max(out.descent, s.descent);
    }
    return out;
}

MathEdit::Size MathEdit::measure(const ml::MathItem& item, double pixels) const {
    const QFontMetricsF m(sized(pixels));
    switch (item.kind) {
        case Kind::Text:
            return {m.horizontalAdvance(shown(item.text)) + (spaced(item.text) ? pixels * .4 : 0), pixels * .78, pixels * .28};
        case Kind::Fraction: {
            const Size a = measure(item.first, pixels * .9), b = measure(item.second, pixels * .9);
            const double axis = pixels * .3;
            return {std::max(a.width, b.width) + 10, axis + 5 + a.descent + a.ascent, b.ascent + b.descent + 6 - axis};
        }
        case Kind::Power: {
            const Size a = measure(item.first, smaller(pixels));
            return {a.width + 1, pixels * .45 + a.ascent, pixels * .28};
        }
        case Kind::Sub: {
            const Size a = measure(item.first, smaller(pixels));
            return {a.width + 1, pixels * .78, pixels * .2 + a.descent};
        }
        case Kind::Root:
        case Kind::CubeRoot: {
            const Size a = measure(item.first, pixels);
            return {a.width + pixels * .75, a.ascent + 5, a.descent};
        }
        case Kind::Abs:
        case Kind::Group: {
            const Size a = measure(item.first, pixels);
            return {a.width + pixels * .6, a.ascent + 1, a.descent + 1};
        }
        case Kind::Mark: break;
    }
    return {};
}

void MathEdit::paint(QPainter& p, const ml::MathRow& row, double x, double baseline, double pixels, std::vector<ml::MathStep>& path) {
    const Theme& t = theme();
    const QPen ink(t.blue, std::max(1.2, pixels / 15), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    const auto caret = [&](std::size_t position) { carets_.push_back({path, position, x, baseline - pixels * .8, baseline + pixels * .25}); };
    if (row.empty() && !path.empty()) {
        p.setPen(QPen(t.muted, 1, Qt::DashLine));
        p.setBrush(Qt::NoBrush);
        p.drawRect(QRectF(x + 1, baseline - pixels * .7, pixels * .6 - 2, pixels * .8));
    }
    for (std::size_t i = 0; i < row.size(); ++i) {
        const ml::MathItem& item = row[i];
        const Size s = measure(item, pixels);
        caret(i);
        symbols_.push_back({QRectF(x, baseline - s.ascent, s.width, s.ascent + s.descent), path, i});
        const auto inside = [&](int slot, double at, double line, double size) {
            path.push_back({i, slot});
            paint(p, item.slot(slot), at, line, size, path);
            path.pop_back();
        };
        switch (item.kind) {
            case Kind::Text:
                p.setPen(t.blue);
                p.setFont(sized(pixels));
                p.drawText(QPointF(x + (spaced(item.text) ? pixels * .2 : 0), baseline), shown(item.text));
                break;
            case Kind::Fraction: {
                const Size a = measure(item.first, pixels * .9), b = measure(item.second, pixels * .9);
                const double bar = baseline - pixels * .3;
                p.setPen(ink);
                p.drawLine(QPointF(x + 2, bar), QPointF(x + s.width - 2, bar));
                inside(0, x + (s.width - a.width) / 2, bar - 4 - a.descent, pixels * .9);
                inside(1, x + (s.width - b.width) / 2, bar + 5 + b.ascent, pixels * .9);
                break;
            }
            case Kind::Power: inside(0, x, baseline - pixels * .45, smaller(pixels)); break;
            case Kind::Sub: inside(0, x, baseline + pixels * .2, smaller(pixels)); break;
            case Kind::Root:
            case Kind::CubeRoot: {
                const double top = baseline - s.ascent + 2, low = baseline + s.descent - 1, w = pixels * .65;
                QPainterPath sign;
                sign.moveTo(x + 1, baseline - pixels * .25);
                sign.lineTo(x + w * .3, baseline - pixels * .3);
                sign.lineTo(x + w * .55, low);
                sign.lineTo(x + w, top);
                sign.lineTo(x + s.width - 1, top);
                p.setPen(ink);
                p.setBrush(Qt::NoBrush);
                p.drawPath(sign);
                if (item.kind == Kind::CubeRoot) {
                    p.setFont(sized(pixels * .5));
                    p.drawText(QPointF(x + 1, baseline - pixels * .42), "3");
                }
                inside(0, x + w + 1, baseline, pixels);
                break;
            }
            case Kind::Abs:
            case Kind::Group: {
                const double top = baseline - s.ascent + 2, low = baseline + s.descent - 2, w = pixels * .3;
                p.setPen(ink);
                p.setBrush(Qt::NoBrush);
                if (item.kind == Kind::Abs) {
                    p.drawLine(QPointF(x + w / 2, top), QPointF(x + w / 2, low));
                    p.drawLine(QPointF(x + s.width - w / 2, top), QPointF(x + s.width - w / 2, low));
                } else {
                    for (const bool closing : {false, true}) {
                        const double edge = closing ? x + s.width - w * .8 : x + w * .8, bulge = closing ? x + s.width - w * .1 : x + w * .1;
                        QPainterPath arc;
                        arc.moveTo(edge, top);
                        arc.quadTo(bulge - (edge - bulge) * .4, (top + low) / 2, edge, low);
                        p.drawPath(arc);
                    }
                }
                inside(0, x + w, baseline, pixels);
                break;
            }
            case Kind::Mark: break;
        }
        x += s.width;
    }
    caret(row.size());
}

void MathEdit::paintEvent(QPaintEvent*) {
    if (auto* say = findChild<QPushButton*>("falar", Qt::FindDirectChildrenOnly)) {
        const QPoint at(width() - 32, (height() - 26) / 2);
        if (say->pos() != at) say->move(at);
    }
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const Theme& t = theme();
    const Size size = measure(editor_.root(), base);
    const double baseline = margin + std::max(size.ascent, base * .9);
    carets_.clear();
    symbols_.clear();
    std::vector<ml::MathStep> path;
    // a caixa, como na Swift
    p.setPen(QPen(hasFocus() ? t.blue : t.line, 2));
    p.setBrush(t.card);
    p.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), 6, 6);
    p.setBrush(Qt::NoBrush);
    p.translate(6, 0);
    if (all_) {
        QColor mark = t.blue;
        mark.setAlpha(45);
        p.fillRect(QRectF(2, 2, size.width + 8, height() - 6), mark);
    }
    if (editor_.empty()) {
        p.setPen(t.muted);
        p.setFont(sized(base));
        p.drawText(QPointF(8, baseline), "x² − 4");
    }
    if (swap_ > 0) {  // o sublinhado azul da troca
        QColor blue("#0a7aff");
        blue.setAlphaF(.14 * swap_);
        p.fillRect(QRectF(2, 2, size.width + 8, height() - 6), blue);
        blue.setAlphaF(swap_);
        p.fillRect(QRectF(2, height() - 5, size.width + 8, 3), blue);
    }
    paint(p, editor_.root(), 4 - scroll_, baseline, base, path);

    const auto here = std::find_if(carets_.begin(), carets_.end(),
                                   [this](const Caret& c) { return c.position == editor_.position() && c.path == editor_.path(); });
    if (here != carets_.end()) {
        // se o cursor saiu da caixa, desliza a expressão
        const double wanted = here->x > width() - 8 ? scroll_ + here->x - (width() - 8) : here->x < 4 ? std::max(0.0, scroll_ + here->x - 4) : scroll_;
        if (std::fabs(wanted - scroll_) > .5) {
            scroll_ = wanted;
            update();
        }
        if (hasFocus() && lit_) {
            p.setPen(QPen(t.coral, 2.6));
            p.drawLine(QPointF(here->x, here->top), QPointF(here->x, here->bottom));
        }
    }
}

void MathEdit::type(const QString& characters) {
    if (characters.isEmpty()) return;
    if (typing()) {
        *typed_ += characters;
        render();
        flash();
        return;
    }
    for (const uint point : characters.toUcs4()) editor_.type(QString::fromUcs4(reinterpret_cast<const char32_t*>(&point), 1).toStdString());
    edited();
}

void MathEdit::keyPressEvent(QKeyEvent* event) {
    const auto moved = [this] {
        all_ = false;
        lit_ = true;
        update();
    };
    if (event->matches(QKeySequence::Paste)) {
        insert(QGuiApplication::clipboard()->text().simplified());
    } else if (event->matches(QKeySequence::Copy) || event->matches(QKeySequence::Cut)) {
        QGuiApplication::clipboard()->setText(text());
        if (event->matches(QKeySequence::Cut)) setText({});
    } else if (event->matches(QKeySequence::SelectAll)) {
        all_ = true;
        update();
    } else {
        // as setas, o apagar e o Enter fecham o acento que estava à espera
        if (event->key() >= Qt::Key_Escape && event->key() <= Qt::Key_PageDown) hat_ = false;
        switch (event->key()) {
            case Qt::Key_Return:
            case Qt::Key_Enter:
                if (returned) returned();
                break;
            case Qt::Key_Left: editor_.left(), moved(); break;
            case Qt::Key_Right: editor_.right(), moved(); break;
            case Qt::Key_Up: editor_.up(), moved(); break;
            case Qt::Key_Down: editor_.down(), moved(); break;
            case Qt::Key_Home: editor_.home(), moved(); break;
            case Qt::Key_End: editor_.end(), moved(); break;
            case Qt::Key_Backspace:
                if (all_) editor_.clear(), typed_.reset();
                else if (typed_ && !typed_->isEmpty() && typing()) {
                    typed_->chop(typed_->back().isLowSurrogate() ? 2 : 1);
                    render();
                    break;
                } else
                    editor_.backspace(), typed_.reset();
                edited();
                break;
            case Qt::Key_Delete:
                if (all_) editor_.clear();
                else editor_.forwardDelete();
                edited();
                break;
            case Qt::Key_Dead_Circumflex: circumflex(); break;
            default:
                if (!event->text().isEmpty() && event->text().at(0).isPrint() && !(event->modifiers() & Qt::ControlModifier)) commit(event->text());
                else QWidget::keyPressEvent(event);
        }
    }
}

// O ^ dos teclados portugueses é uma tecla morta: o sistema só o entrega com a letra seguinte.
// Aqui aparece logo, como na aplicação em Swift; quando chega o texto, não se repete.
void MathEdit::circumflex() {
    if (hat_) return;
    type(QStringLiteral("^"));
    hat_ = true;
}

void MathEdit::commit(QString characters) {
    if (hat_ && !characters.isEmpty()) {
        hat_ = false;
        if (characters.front() == u'^' || characters.front() == QChar(0x02C6))
            characters.remove(0, 1);
        else
            characters = characters.normalized(QString::NormalizationForm_D).remove(QChar(0x0302)).normalized(QString::NormalizationForm_C);
    }
    type(characters);
}

void MathEdit::inputMethodEvent(QInputMethodEvent* event) {
    const QString pending = event->preeditString(), done = event->commitString();
    const bool hat = pending == QLatin1String("^") || pending == QString(QChar(0x02C6));
    if (!done.isEmpty()) {
        commit(done);
    } else if (pending.isEmpty() && hat_) {  // desistiu do acento
        hat_ = false;
        if (typed_ && !typed_->isEmpty() && typing()) typed_->chop(1), render();
        else editor_.backspace(), edited();
    }
    if (hat)
        circumflex();
    else if (typed_ && typing())  // os outros acentos veem-se enquanto esperam pela letra
        render(pending);
    event->accept();
}

QVariant MathEdit::inputMethodQuery(Qt::InputMethodQuery query) const {
    if (query == Qt::ImEnabled) return true;
    if (query == Qt::ImCursorRectangle) return QRect(0, 0, 2, height());
    return QWidget::inputMethodQuery(query);
}

QString MathEdit::nameAt(const QPointF& point) const {
    // o símbolo mais pequeno que apanha o ponto: o algarismo ganha à fração que o tem dentro
    const Symbol* found = nullptr;
    double smallest = 1e18;
    for (const Symbol& s : symbols_)
        if (s.box.contains(point) && s.box.width() * s.box.height() < smallest) smallest = s.box.width() * s.box.height(), found = &s;
    if (!found || !describe) return {};
    const ml::MathRow* row = &editor_.root();
    for (const ml::MathStep& step : found->path) {
        if (step.item >= row->size()) return {};
        row = &(*row)[step.item].slot(step.slot);
    }
    return describe(*row, found->at);
}

bool MathEdit::event(QEvent* event) {
    if (event->type() == QEvent::ToolTip) {
        const auto* help = static_cast<QHelpEvent*>(event);
        const QString name = nameAt(help->pos());
        if (name.isEmpty()) QToolTip::hideText();
        else QToolTip::showText(help->globalPos(), name, this);
        return true;
    }
    return QWidget::event(event);
}

void MathEdit::mousePressEvent(QMouseEvent* event) {
    setFocus();
    const QPointF at = event->position();
    // ao tocar, a legenda aparece logo
    if (const QString name = nameAt(at); !name.isEmpty()) QToolTip::showText(event->globalPosition().toPoint(), name, this, {}, 1800);
    const Caret* best = nullptr;
    double nearest = 1e18;
    for (const Caret& c : carets_) {
        const double dy = at.y() < c.top ? c.top - at.y() : at.y() > c.bottom ? at.y() - c.bottom : 0;
        const double distance = std::fabs(at.x() - c.x) + 3 * dy;
        if (distance < nearest) nearest = distance, best = &c;
    }
    if (best) editor_.place(best->path, best->position);
    all_ = false;
    lit_ = true;
    update();
}

void MathEdit::focusInEvent(QFocusEvent*) {
    lit_ = true;
    blink_.start();
    if (focused) focused();
    update();
}

void MathEdit::focusOutEvent(QFocusEvent*) {
    blink_.stop();
    all_ = false;
    update();
}

}  // namespace app
