#include "mathtext.h"

#include <QAbstractTextDocumentLayout>
#include <QApplication>
#include <QImage>
#include <QMouseEvent>
#include <QPainter>
#include <QTextBlock>
#include <QTextCursor>
#include <QRegularExpression>
#include <QTextDocument>
#include <QUrl>
#include <algorithm>
#include <cmath>
#include <exception>
#include <memory>

#include "latex.h"
#include "platform/qt/graphic_qt.h"
#include "theme.h"
#include "writing.h"

namespace app {
namespace {

QImage draw(const QString& formula, qreal ratio) {
    std::unique_ptr<tex::TeXRender> render(
        tex::LaTeX::parse(formula.toStdWString(), 720, 19, 6, theme().ink.rgba()));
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

/// O QTextDocument só entende um subconjunto de HTML: troca-se o que ele ignora.
QString simplify(QString html) {
    const Theme& t = theme();
    static const QRegularExpression theorem(R"(<div class="teorema">(.*?)</div>)",
                                            QRegularExpression::DotMatchesEverythingOption);
    static const QRegularExpression formula(R"(<div class="formula">(.*?)</div>)",
                                            QRegularExpression::DotMatchesEverythingOption);
    html.replace(theorem, QStringLiteral(R"(<table width="100%" cellpadding="10" bgcolor="%1"><tr><td>\1</td></tr></table>)").arg(t.note.name()));
    html.replace(formula, R"(<p align="center">\1</p>)");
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
    setFrameShape(QFrame::NoFrame);
    document()->setDocumentMargin(4);
    viewport()->setAutoFillBackground(false);
    setOpenLinks(false);
    ticking_.setInterval(16);
    connect(&ticking_, &QTimer::timeout, this, [this] { step(); });
}

void MathText::write() {
    ticking_.stop();
    writing_ = -1;
    formulas_.clear();
    for (QTextBlock block = document()->begin(); block.isValid(); block = block.next()) {
        if (!(block.blockFormat().alignment() & Qt::AlignHCenter)) continue;
        for (auto it = block.begin(); !it.atEnd(); ++it) {
            const QString name = it.fragment().charFormat().toImageFormat().name();
            if (!name.startsWith("formula:")) continue;
            const QImage image = document()->resource(QTextDocument::ImageResource, QUrl(name)).value<QImage>();
            formulas_.push_back({name, image, it.fragment().position(), 0});
            reveal(formulas_.back());
        }
    }
    if (!formulas_.isEmpty()) ticking_.start();
}

QRectF MathText::area(const Formula& formula) const {
    QTextCursor cursor(document());
    cursor.setPosition(formula.position);
    const QRect line = cursorRect(cursor);
    const QSizeF size = formula.image.deviceIndependentSize();
    return QRectF(line.left(), line.center().y() - size.height() / 2, size.width(), size.height());
}

void MathText::reveal(const Formula& formula) {
    QImage part(formula.image.size(), QImage::Format_ARGB32_Premultiplied);
    part.setDevicePixelRatio(formula.image.devicePixelRatio());
    part.fill(Qt::transparent);
    if (formula.progress > 0) {
        QPainter p(&part);
        const QSizeF size = formula.image.deviceIndependentSize();
        p.setClipRect(QRectF(0, 0, size.width() * formula.progress, size.height()));
        p.drawImage(0, 0, formula.image);
    }
    document()->addResource(QTextDocument::ImageResource, QUrl(formula.name), part);
    viewport()->update();
}

void MathText::step() {
    if (!isVisible()) return;
    if (writing_ < 0) {  // a próxima que esteja à vista
        bool waiting = false;
        for (int i = 0; i < formulas_.size() && writing_ < 0; ++i) {
            if (formulas_[i].progress >= 1) continue;
            waiting = true;
            if (area(formulas_[i]).intersects(viewport()->rect())) writing_ = i;
        }
        if (!waiting) ticking_.stop();
        if (writing_ < 0) return;
    }
    Formula& formula = formulas_[writing_];
    const double time = pencilSlow() * std::clamp(formula.image.deviceIndependentSize().width() * 4, 700.0, 2200.0);
    formula.progress = std::min(1.0, formula.progress + ticking_.interval() / time);
    reveal(formula);
    if (formula.progress >= 1) writing_ = -1;
}

void MathText::paintEvent(QPaintEvent* event) {
    QTextBrowser::paintEvent(event);
    if (writing_ < 0 || writing_ >= formulas_.size()) return;
    const Formula& formula = formulas_[writing_];
    const QRectF box = area(formula);
    const double across = box.width() * formula.progress, wave = std::abs(std::fmod(across / 9, 2.0) - 1);
    QPainter p(viewport());
    p.setRenderHint(QPainter::Antialiasing);
    drawPencil(p, {box.left() + across, box.top() + box.height() * (.35 + .4 * wave)});
}

void MathText::mousePressEvent(QMouseEvent* event) {
    for (Formula& formula : formulas_)  // um toque salta a animação
        if (formula.progress < 1) {
            formula.progress = 1;
            reveal(formula);
        }
    writing_ = -1;
    ticking_.stop();
    QTextBrowser::mousePressEvent(event);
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
    return out;
}

void MathText::redraw() {
    const QString source = source_;
    setContent(source);
}

void MathText::setContent(const QString& source, QStringList* errors) {
    static const QRegularExpression dollars(R"(\$([^$]+)\$)");
    source_ = source;
    ticking_.stop();
    writing_ = -1;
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
}

}  // namespace app
