#include "speaking.h"

#include <QApplication>
#include <QEvent>
#include <QLabel>
#include <QPointer>
#include <QProcess>
#include <QPushButton>
#include <QRegularExpression>
#include <QStyle>
#include <QToolTip>
#include <algorithm>

#include "mathtext.h"
#include "ml/speech.h"
#include "theme.h"

namespace app {
namespace {

QString& language() {
    static QString code = "pt-PT";
    return code;
}

#ifdef Q_OS_MACOS
/// A voz mais natural instalada para o idioma: premium, depois melhorada; nunca as sintéticas ou de brincadeira.
struct Voice {
    QString name;
    int quality = 0;
};

Voice bestVoice(const QString& code) {
    static QString listing;
    if (listing.isNull()) {
        QProcess say;
        say.start("/usr/bin/say", {"-v", "?"});
        say.waitForFinished(3000);
        listing = QString::fromUtf8(say.readAllStandardOutput());
    }
    static const QRegularExpression line(R"(^(.+?)\s+([a-z]{2})[_-]([A-Z]{2})\s+#)", QRegularExpression::MultilineOption);
    static const QRegularExpression unwanted(
        R"(^(Eddy|Flo|Grandma|Grandpa|Reed|Rocko|Sandy|Shelley|Albert|Bad News|Bahh|Bells|Boing|Bubbles|Cellos|Good News|Jester|Organ|Superstar|Trinoids|Whisper|Wobble|Zarvox|Fred|Junior|Kathy|Ralph)\b)");
    const QString wanted = code == "en" ? "en-US" : code == "es" ? "es-ES" : code;
    Voice best;
    int bestScore = 0;
    for (auto it = line.globalMatch(listing); it.hasNext();) {
        const auto m = it.next();
        const QString name = m.captured(1).trimmed();
        if (m.captured(2) != wanted.left(2) || unwanted.match(name).hasMatch()) continue;
        const int quality = name.contains("premium", Qt::CaseInsensitive) ? 3
                            : name.contains(QRegularExpression("enhanced|melhorad|aprimorad|mejorad", QRegularExpression::CaseInsensitiveOption)) ? 2 : 1;
        // o país certo conta antes da qualidade: pt-PT não se troca por pt-BR
        const int score = (m.captured(3) == wanted.mid(3) ? 10 : 0) + quality;
        if (score > bestScore) bestScore = score, best = {name, quality};
    }
    return best;
}
#endif

/// O programa que fala neste sistema, com o texto a entrar pela entrada padrão.
bool engine(const QString& code, QString& program, QStringList& arguments) {
    const QString custom = qEnvironmentVariable("ML_VOZ");  // para experimentar, ou ligar outra voz (p. ex. piper)
    if (!custom.isEmpty()) {
        arguments = QProcess::splitCommand(custom);
        program = arguments.takeFirst();
        return true;
    }
#if defined(Q_OS_MACOS)
    const Voice voice = bestVoice(code);
    program = "/usr/bin/say";
    arguments = {"-f", "-"};
    if (!voice.name.isEmpty()) arguments = QStringList{"-v", voice.name} + arguments;
    return true;
#elif defined(Q_OS_WIN)
    const QString culture = code == "en" ? "en-US" : code == "es" ? "es-ES" : code;
    program = "powershell";
    arguments = {"-NoProfile", "-NonInteractive", "-Command",
                 QStringLiteral("[Console]::InputEncoding=[Text.Encoding]::UTF8; Add-Type -AssemblyName System.Speech; "
                                "$s=New-Object System.Speech.Synthesis.SpeechSynthesizer; "
                                "try{$s.SelectVoiceByHints('NotSet','NotSet',0,[Globalization.CultureInfo]'%1')}catch{}; "
                                "$s.Speak([Console]::In.ReadToEnd())").arg(culture)};
    return true;
#else
    Q_UNUSED(code)
    return false;  // no Linux as vozes de origem são robóticas: só com ML_VOZ
#endif
}

struct Playing {
    QPointer<QProcess> process;
    QPointer<QWidget> from;
    QString sentence;
};

Playing& playing() {
    static Playing now;
    return now;
}

void mark(QWidget* widget, bool on) {
    if (!widget) return;
    widget->setProperty("speaking", on);
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
    widget->update();
}

/// Junta um altifalante aos rótulos com texto ou fórmulas.
class Speakers : public QObject {
public:
    using QObject::QObject;

    bool eventFilter(QObject* object, QEvent* event) override {
        const auto type = event->type();
        if (type != QEvent::Show && type != QEvent::Resize && type != QEvent::Paint) return false;
        auto* label = qobject_cast<QLabel*>(object);
        if (!label || label->window() == label) return false;
        auto* button = label->findChild<QPushButton*>("falar", Qt::FindDirectChildrenOnly);
        if (!button) {
            if (type != QEvent::Show || !wanted(label)) return false;
            label->setContentsMargins(label->contentsMargins() + QMargins(0, 0, 32, 0));
            button = new QPushButton(label);
            button->setObjectName("falar");
            button->setIcon(icon("falar", theme().blue));
            button->setIconSize({16, 16});
            button->setFixedSize(26, 26);
            button->setCursor(Qt::PointingHandCursor);
            button->setFocusPolicy(Qt::NoFocus);
            QObject::connect(button, &QPushButton::clicked, label, [label, button] {
                const QString source = MathText::sourceOf(label->pixmap());
                speak(source.isEmpty() ? label->text() : source, button);
            });
            button->show();
        }
        place(label, button);
        return false;
    }

private:
    static bool wanted(const QLabel* label) {
        if (!MathText::sourceOf(label->pixmap()).isEmpty()) return true;
        if (label->objectName() == "lesson") return false;  // a linha da data
        static const QStringList names{"title", "heading", "note", "hint", "sub"};
        return !label->text().isEmpty() && (names.contains(label->objectName()) || (label->wordWrap() && label->text().size() > 30));
    }

    /// Logo a seguir ao fim do que lá está, sem sair do rótulo.
    static void place(const QLabel* label, QPushButton* button) {
        int wide = 0, tall = 26;
        const QPixmap picture = label->pixmap();
        if (!picture.isNull()) {
            wide = static_cast<int>(picture.deviceIndependentSize().width());
        } else {
            const int room = std::max(1, label->contentsRect().width());
            wide = label->fontMetrics()
                       .boundingRect(QRect(0, 0, room, 10000), label->wordWrap() ? Qt::TextWordWrap : Qt::AlignLeft, label->text())
                       .width();
        }
        // o título e a nota têm espaço à volta (moldura e margens da folha de estilo)
        const int around = label->objectName() == "note" ? 18 : label->objectName() == "title" ? 8 : 0;
        const QPoint at(std::min(wide + around + 4, std::max(0, label->width() - 28)), std::max(0, (label->height() - tall) / 2));
        if (button->pos() != at) button->move(at);
    }
};

}  // namespace

void installSpeaking(const QString& code) {
    language() = code;
    if (canSpeak()) qApp->installEventFilter(new Speakers(qApp));
    QObject::connect(qApp, &QCoreApplication::aboutToQuit, qApp, [] { stopSpeaking(); });
}

void setSpeakingLanguage(const QString& code) {
    stopSpeaking();
    language() = code;
}

QString speakingLanguage() { return language(); }

bool canSpeak() {
#if defined(Q_OS_MACOS) || defined(Q_OS_WIN)
    return true;
#else
    return !qEnvironmentVariableIsEmpty("ML_VOZ");
#endif
}

void stopSpeaking() {
    Playing& now = playing();
    mark(now.from, false);
    if (now.process) {
        now.process->disconnect();
        QObject::connect(now.process, &QProcess::finished, now.process, &QObject::deleteLater);
        now.process->kill();
    }
    now = {};
}

void speakSentence(const QString& sentence, QWidget* from) {
    const bool same = playing().process && playing().from == from && playing().sentence == sentence;
    stopSpeaking();
    QString program;
    QStringList arguments;
    if (same || sentence.isEmpty() || !engine(language(), program, arguments)) return;
#ifdef Q_OS_MACOS
    // uma vez: como ter uma voz mais natural
    static bool told = false;
    if (!told && from && bestVoice(language()).quality < 2) {
        told = true;
        QToolTip::showText(from->mapToGlobal(QPoint(0, from->height())),
                           "Para uma voz mais natural, descarrega uma voz melhorada ou premium:\n"
                           "Definições do Sistema → Acessibilidade → Conteúdo falado → Voz do sistema. É gratuito.",
                           from, {}, 12000);
    }
#endif
    auto* process = new QProcess(qApp);
    playing() = {process, from, sentence};
    mark(from, true);
    QObject::connect(process, &QProcess::finished, process, [process] {
        if (playing().process == process) stopSpeaking();
    });
    QObject::connect(process, &QProcess::errorOccurred, process, [process](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart && playing().process == process) stopSpeaking();
    });
    process->start(program, arguments);
    process->write(sentence.toUtf8());
    process->closeWriteChannel();
}

void speak(const QString& html, QWidget* from) {
    speakSentence(QString::fromStdString(ml::speakText(html.toStdString(), language().toStdString())), from);
}

}  // namespace app
