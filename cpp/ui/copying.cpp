#include "copying.h"

#include <QAbstractButton>
#include <QApplication>
#include <QClipboard>
#include <QContextMenuEvent>
#include <QLabel>
#include <QMenu>
#include <QRegularExpression>

#include "content.h"
#include "mathedit.h"
#include "mathtext.h"
#include "ml/plaintext.h"

namespace app {
namespace {

class Copying : public QObject {
public:
    Copying(const Content& content, QObject* parent) : QObject(parent), content_(content) {}

    bool eventFilter(QObject* object, QEvent* event) override {
        if (event->type() != QEvent::ContextMenu) return false;
        QString source, typed;
        if (const auto* label = qobject_cast<QLabel*>(object)) {
            source = label->pixmap().isNull() ? label->text() : MathText::sourceOf(label->pixmap());
        } else if (const auto* button = qobject_cast<QAbstractButton*>(object)) {
            source = button->property("copiar").toString();
        } else if (const auto* box = dynamic_cast<MathEdit*>(object)) {
            typed = box->text();  // já está escrita numa linha
        }
        const QString text = typed.isEmpty() ? QString::fromStdString(ml::readableText(source.toStdString())) : typed;
        if (text.isEmpty()) return false;
        const auto say = [this](const char* pt, const char* en, const char* es) {
            return QString::fromStdString(content_.lang().L(pt, en, es));
        };
        QMenu menu;
        menu.addAction(say("Copiar", "Copy", "Copiar"), [text] { QApplication::clipboard()->setText(text); });
        static const QRegularExpression dollars(R"(\$([^$]+)\$)");
        QStringList latex;
        for (auto it = dollars.globalMatch(source); it.hasNext();) latex << it.next().captured(1);
        if (!latex.isEmpty())
            menu.addAction(say("Copiar LaTeX", "Copy LaTeX", "Copiar LaTeX"),
                           [all = latex.join('\n')] { QApplication::clipboard()->setText(all); });
        menu.exec(static_cast<QContextMenuEvent*>(event)->globalPos());
        return true;
    }

private:
    const Content& content_;
};

}  // namespace

void installCopying(const Content& content) { qApp->installEventFilter(new Copying(content, qApp)); }

}  // namespace app
