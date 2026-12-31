#include "mathtext.h"

#include <QAbstractTextDocumentLayout>
#include <QApplication>
#include <QHash>
#include <QImage>
#include <QMouseEvent>
#include <QLinearGradient>
#include <QMimeData>
#include <QPainter>
#include <QTextBlock>
#include <QTextCursor>
#include <QRegularExpression>
#include <QTextDocument>
#include <QUrl>
#include <algorithm>
#include <exception>
#include <memory>

#include "latex.h"
#include "ml/plaintext.h"
#include "platform/qt/graphic_qt.h"
#include "speaking.h"
#include "theme.h"

namespace app {
namespace {

QHash<qint64, QString>& sources() {
    static QHash<qint64, QString> map;
    return map;
}

QImage draw(const QString& formula, qreal ratio) {
    std::unique_ptr<tex::TeXRender> render(
        tex::LaTeX::parse(formula.toStdWString(), 720, 22, 7, theme().ink.rgba()));
    QImage image(QSize(render->getWidth() + 2, render->getHeight() + 2) * ratio, QImage::Format_ARGB32_Premultiplied);
    image.setDevicePixelRatio(ratio);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    tex::Graphics2D_qt graphics(&painter);
    render->draw(graphics, 1, 1);
    return image;
}

QString decode(QString s) {
    return s.replace("&lt;", "<").replace("&gt;", ">").replace("&nbsp;", " ").replace("&amp;", "&");
}

/// O marca-texto só na parte de baixo das letras, como na Swift.
void underlineMarks(QTextDocument& document) {
    const QColor marker = theme().marker;
    QColor none = marker;
    none.setAlpha(0);
    QLinearGradient stripe(0, 0, 0, 1);
    stripe.setCoordinateMode(QGradient::ObjectMode);
    stripe.setStops({{0, none}, {.549, none}, {.55, marker}, {.92, marker}, {.921, none}, {1, none}});
    struct Span {
        int from, length;
    };
    QList<Span> spans;
    for (QTextBlock block = document.begin(); block.isValid(); block = block.next())
        for (auto it = block.begin(); !it.atEnd(); ++it) {
            const QBrush back = it.fragment().charFormat().background();
            if (back.style() == Qt::SolidPattern && back.color().rgb() == marker.rgb())
                spans.push_back({it.fragment().position(), it.fragment().length()});
        }
    for (const Span& span : spans) {
        QTextCursor cursor(&document);
        cursor.setPosition(span.from);
        cursor.setPosition(span.from + span.length, QTextCursor::KeepAnchor);
        QTextCharFormat format;
        format.setBackground(QBrush(stripe));
        cursor.mergeCharFormat(format);
    }
}

/// O QTextDocument só entende um subconjunto de HTML: troca-se o que ele ignora.
QString simplify(QString html) {
    const Theme& t = theme();
    static const QRegularExpression theorem(R"(<div class="teorema">(.*?)</div>)",
                                            QRegularExpression::DotMatchesEverythingOption);
    static const QRegularExpression formula(R"(<div class="formula">(.*?)</div>)",
                                            QRegularExpression::DotMatchesEverythingOption);
    // como na Swift: a definição tem a barra vermelha à esquerda, e a fórmula vai numa nota amarela
    html.replace(theorem, QStringLiteral(R"(<table width="100%" cellspacing="0" cellpadding="0" bgcolor="%1"><tr><td width="5" bgcolor="%2"></td>)"
                                          R"(<td style="padding: 8px 14px">\1</td></tr></table>)").arg(t.note.name(), t.coral.name()));
    html.replace(formula, QStringLiteral(R"(<table width="100%" cellspacing="0" cellpadding="12" bgcolor="%1"><tr><td>\1</td></tr></table><p></p>)").arg(t.note.name()));
    html.replace("<table>", QStringLiteral(R"(<table border="1" cellpadding="6" cellspacing="0" bgcolor="%1">)").arg(t.card.name()));
    // o que é importante leva marca-texto
    html.replace("<b>", QStringLiteral(R"(<span style="background-color:%1">)").arg(t.marker.name()));
    html.replace("<strong>", QStringLiteral(R"(<span style="background-color:%1">)").arg(t.marker.name()));
    html.replace("</b>", "</span>").replace("</strong>", "</span>");
    return html;
}

}  // namespace

void MathText::initialise(const QString& resources) { tex::LaTeX::init(resources.toStdString()); }

MathText::MathText(QWidget* parent) : QTextBrowser(parent) {
    QObject::connect(&grow_, &QVariantAnimation::valueChanged, this, [this] { viewport()->update(); });
    setFrameShape(QFrame::NoFrame);
    document()->setDocumentMargin(4);
    viewport()->setAutoFillBackground(false);
    setOpenLinks(false);
}

QPixmap MathText::picture(const QString& html, int width, QStringList* errors) {
    MathText page;
    page.setContent(html, errors);
    QTextDocument* document = page.document();
    document->setDocumentMargin(0);
    document->setTextWidth(width);
    const qreal wide = std::min<qreal>(width, document->idealWidth());
    document->setTextWidth(wide);
    const QSizeF size = document->size();
    const qreal ratio = qApp->devicePixelRatio();
    QPixmap out((size * ratio).toSize() + QSize(1, 1));
    out.setDevicePixelRatio(ratio);
    out.fill(Qt::transparent);
    QPainter painter(&out);
    QAbstractTextDocumentLayout::PaintContext context;
    context.palette.setColor(QPalette::Text, theme().ink);
    document->documentLayout()->draw(&painter, context);
    painter.end();
    if (sources().size() > 4000) sources().clear();
    sources().insert(out.cacheKey(), html);
    return out;
}

QString MathText::sourceOf(const QPixmap& picture) { return sources().value(picture.cacheKey()); }

QString MathText::blockHtml(int number, int from, int to) const {
    QString out;
    const QTextBlock block = document()->findBlockByNumber(number);
    for (auto it = block.begin(); !it.atEnd(); ++it) {
        const QTextFragment piece = it.fragment();
        const int a = std::max(from, piece.position()),
                  b = std::min(to < 0 ? piece.position() + piece.length() : to, piece.position() + piece.length());
        if (a >= b) continue;
        const QString name = piece.charFormat().isImageFormat() ? piece.charFormat().toImageFormat().name() : QString();
        if (name.startsWith("formula:"))
            out += "$" + formulas_.value(name.mid(8).toInt()).toHtmlEscaped() + "$";
        else
            out += piece.text().mid(a - piece.position(), b - a).toHtmlEscaped();
    }
    return out;
}

QString MathText::readingHtml() const {
    const QTextCursor cursor = textCursor();
    const bool chosen = cursor.hasSelection();
    QString out;
    for (QTextBlock block = document()->begin(); block.isValid(); block = block.next()) {
        if (chosen && (block.position() + block.length() <= cursor.selectionStart() || block.position() >= cursor.selectionEnd())) continue;
        const QString html = blockHtml(block.blockNumber(), chosen ? cursor.selectionStart() : 0, chosen ? cursor.selectionEnd() : -1);
        if (!html.trimmed().isEmpty()) out += "<p>" + html + "</p>";  // cada parágrafo acaba com uma pausa
    }
    return out;
}

void MathText::showEvent(QShowEvent* event) {
    QTextBrowser::showEvent(event);
    if (reader_ || objectName() != "sheetText" || !canSpeak()) return;
    reader_ = new QPushButton(this);
    reader_->setFocusPolicy(Qt::NoFocus);
    reader_->setCursor(Qt::PointingHandCursor);
    reader_->setObjectName("primary");
    reader_->setIcon(icon("falar", theme().card));
    connect(reader_, &QPushButton::clicked, this, [this] { speak(readingHtml(), reader_); });
    connect(this, &QTextEdit::selectionChanged, this, [this] { placeReader(); });
    reader_->show();
    placeReader();
}

void MathText::placeReader() {
    if (!reader_) return;
    const QString lang = speakingLanguage();
    const bool chosen = textCursor().hasSelection();
    reader_->setText(lang == "en"   ? chosen ? "Read selection" : "Read all"
                     : lang == "es" ? chosen ? "Leer selección" : "Leer todo"
                                    : chosen ? "Ler seleção" : "Ler tudo");
    reader_->adjustSize();
    reader_->move(width() - reader_->width() - 22, height() - reader_->height() - 10);
}

void MathText::resizeEvent(QResizeEvent* event) {
    QTextBrowser::resizeEvent(event);
    placeReader();
}

void MathText::paintEvent(QPaintEvent* event) {
    QTextBrowser::paintEvent(event);
    speakers_.clear();
    if (!canSpeak()) return;
    static const QRegularExpression words(R"([\p{L}\p{N}\x{FFFC}])");
    QPainter p(viewport());
    p.setRenderHint(QPainter::Antialiasing);
    const QPixmap speaker = icon("falar", theme().blue).pixmap(16, 16);
    for (QTextBlock block = document()->begin(); block.isValid(); block = block.next()) {
        if (!block.text().contains(words)) continue;
        QTextCursor end(block);
        end.movePosition(QTextCursor::EndOfBlock);
        const QRect caret = cursorRect(end);
        const QRect at(std::min(caret.right() + 6, viewport()->width() - 26), caret.center().y() - 12, 24, 24);
        if (at.bottom() < 0 || at.top() > viewport()->height()) continue;
        p.setPen(QPen(theme().line, 1));
        p.setBrush(theme().card);
        const double grown = block.blockNumber() == hovered_ ? grow_.currentValue().toDouble() : 0;
        const QRectF round = QRectF(at).adjusted(-3 * grown, -3 * grown, 3 * grown, 3 * grown);
        if (grown > 0) p.setPen(QPen(theme().blue, 1 + grown));
        p.drawEllipse(round);
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        p.drawPixmap(round.adjusted(4, 4, -4, -4), speaker, QRectF(speaker.rect()));
        speakers_.push_back({at, block.blockNumber()});
    }
}

int MathText::speakerAt(QPoint point) const {
    for (const auto& [at, block] : speakers_)
        if (at.contains(point)) return block;
    return -1;
}

void MathText::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && speakerAt(event->pos()) >= 0) return event->accept();
    QTextBrowser::mousePressEvent(event);
}

void MathText::mouseReleaseEvent(QMouseEvent* event) {
    const int block = event->button() == Qt::LeftButton ? speakerAt(event->pos()) : -1;
    if (block >= 0) return speak(blockHtml(block), this);
    QTextBrowser::mouseReleaseEvent(event);
}

void MathText::mouseMoveEvent(QMouseEvent* event) {
    QTextBrowser::mouseMoveEvent(event);
    const int over = speakerAt(event->pos());
    viewport()->setCursor(over >= 0 ? Qt::PointingHandCursor : Qt::IBeamCursor);
    if (over != hovered_) {
        hovered_ = over;
        grow_.stop();
        if (over >= 0) {
            grow_.setStartValue(0.0);
            grow_.setEndValue(1.0);
            grow_.setDuration(180);
            grow_.start();
        }
        viewport()->update();
    }
}

QMimeData* MathText::createMimeDataFromSelection() const {
    const int from = textCursor().selectionStart(), to = textCursor().selectionEnd();
    QString out;
    for (QTextBlock block = document()->findBlock(from); block.isValid() && block.position() <= to; block = block.next()) {
        if (!out.isEmpty()) out += '\n';
        for (auto it = block.begin(); !it.atEnd(); ++it) {
            const QTextFragment piece = it.fragment();
            const int a = std::max(from, piece.position()), b = std::min(to, piece.position() + piece.length());
            if (a >= b) continue;
            const QString name = piece.charFormat().isImageFormat() ? piece.charFormat().toImageFormat().name() : QString();
            if (name.startsWith("formula:"))
                out += QString::fromStdString(ml::latexToPlain(formulas_.value(name.mid(8).toInt()).toStdString()));
            else
                out += piece.text().mid(a - piece.position(), b - a);
        }
    }
    auto* data = new QMimeData;
    data->setText(out.replace(QChar(0x2028), '\n').replace(QChar(0xA0), ' '));
    return data;
}

void MathText::redraw() {
    const QString source = source_;
    setContent(source);
}

void MathText::setContent(const QString& source, QStringList* errors) {
    static const QRegularExpression dollars(R"(\$([^$]+)\$)");
    source_ = source;
    formulas_.clear();
    document()->clear();
    QFont body = QApplication::font();
    body.setPixelSize(18);  // ao tamanho das fórmulas
    document()->setDefaultFont(body);
    document()->setDefaultStyleSheet(QStringLiteral(
        "h3 { color: %1; } li { margin-bottom: 6px; } p { line-height: 130%; }"
        "pre { background-color: %2; font-family: 'DejaVu Sans Mono'; } code { font-family: 'DejaVu Sans Mono'; }")
        .arg(theme().coral.name(), theme().card.name()));
    const QString html = simplify(source);
    QString out;
    qsizetype done = 0;
    int number = 0;
    for (auto it = dollars.globalMatch(html); it.hasNext();) {
        const auto match = it.next();
        out += html.mid(done, match.capturedStart() - done);
        done = match.capturedEnd();
        const QString formula = decode(match.captured(1));
        try {
            const QImage image = draw(formula, devicePixelRatioF());
            const QString name = QStringLiteral("formula:%1").arg(number++);
            formulas_ << formula;
            document()->addResource(QTextDocument::ImageResource, QUrl(name), image);
            const QSizeF size = image.deviceIndependentSize();
            out += QStringLiteral(R"(<img src="%1" width="%2" height="%3" style="vertical-align: middle">)")
                       .arg(name).arg(qRound(size.width())).arg(qRound(size.height()));
        } catch (const std::exception&) {
            if (errors) errors->push_back(formula);
            out += match.captured(0);  // mostra o código em vez de nada
        }
    }
    out += html.mid(done);
    setHtml(out);
    underlineMarks(*document());
    placeReader();
    if (canSpeak())
        for (QTextBlock block = document()->begin(); block.isValid(); block = block.next()) {
            if (block.text().trimmed().isEmpty()) continue;  // a barra vermelha da definição é uma célula vazia
            QTextBlockFormat format;
            format.setRightMargin(block.blockFormat().rightMargin() + 32);
            QTextCursor(block).mergeBlockFormat(format);
        }
}

}  // namespace app
