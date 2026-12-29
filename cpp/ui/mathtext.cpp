#include "mathtext.h"

#include <QImage>
#include <QPainter>
#include <QRegularExpression>
#include <QTextDocument>
#include <QUrl>
#include <exception>
#include <memory>

#include "latex.h"
#include "platform/qt/graphic_qt.h"

namespace app {
namespace {

QImage draw(const QString& formula, qreal ratio) {
    std::unique_ptr<tex::TeXRender> render(
        tex::LaTeX::parse(formula.toStdWString(), 720, 19, 6, 0xff1d2b53));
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
    static const QRegularExpression theorem(R"(<div class="teorema">(.*?)</div>)",
                                            QRegularExpression::DotMatchesEverythingOption);
    static const QRegularExpression formula(R"(<div class="formula">(.*?)</div>)",
                                            QRegularExpression::DotMatchesEverythingOption);
    html.replace(theorem, R"(<table class="box" width="100%" cellpadding="10" bgcolor="#fff3b0"><tr><td>\1</td></tr></table>)");
    html.replace(formula, R"(<p align="center">\1</p>)");
    html.replace("<table>", R"(<table border="1" cellpadding="6" cellspacing="0" bgcolor="#fffdf7">)");
    return html;
}

}  // namespace

void MathText::initialise(const QString& resources) { tex::LaTeX::init(resources.toStdString()); }

MathText::MathText(QWidget* parent) : QTextBrowser(parent) {
    setFrameShape(QFrame::NoFrame);
    document()->setDocumentMargin(24);
    QFont body = font();
    body.setPixelSize(18);  // ao tamanho das fórmulas
    document()->setDefaultFont(body);
    document()->setDefaultStyleSheet(
        "h3 { color: #c8322f; } li { margin-bottom: 6px; } p { line-height: 130%; }"
        "pre { background-color: #fffdf7; font-family: 'DejaVu Sans Mono'; } code { font-family: 'DejaVu Sans Mono'; }");
}

void MathText::setContent(const QString& source, QStringList* errors) {
    static const QRegularExpression dollars(R"(\$([^$]+)\$)");
    document()->clear();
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
