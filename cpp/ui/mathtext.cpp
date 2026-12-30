#include "mathtext.h"

#include <QAbstractTextDocumentLayout>
#include <QApplication>
#include <QHash>
#include <QImage>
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
#include "theme.h"

namespace app {
namespace {

QHash<qint64, QString>& sources() {
    static QHash<qint64, QString> map;
    return map;
}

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
}

}  // namespace app
