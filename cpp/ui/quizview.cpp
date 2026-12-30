#include "quizview.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QSettings>
#include <QStyle>
#include <QVBoxLayout>
#include <memory>

#include "graph.h"
#include "mathtext.h"
#include "theme.h"
#include "ml/quiz.h"

namespace app {
namespace {

constexpr int questions = 6;

struct State {
    std::vector<ml::Question> list;
    int at = 0, right = 0;
    bool answered = false;
};

QString html(const std::string& s) { return QString::fromStdString(s); }

void show(QLabel* label, const QString& text) {
    const QPixmap picture = MathText::picture(text, 640);
    label->setPixmap(picture);
}

void mark(QPushButton* button, const char* state) {
    button->setProperty("state", state);
    button->style()->unpolish(button);
    button->style()->polish(button);
}

}  // namespace

int bestScore(const QString& topic) { return QSettings().value("best/" + topic, -1).toInt(); }

QWidget* makeQuiz(const Content& content, const QString& topic, std::mt19937& random, std::function<void()> recorded) {
    auto* scroll = new QScrollArea;
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->viewport()->setAutoFillBackground(false);
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setSpacing(10);
    scroll->setWidget(page);
    page->setAutoFillBackground(false);

    // antes de começar: o que é o teste e o melhor resultado até agora
    auto* title = new QLabel;
    title->setObjectName("heading");
    auto* about = new QLabel;
    about->setWordWrap(true);
    auto* begin = new QPushButton;
    begin->setObjectName("primary");
    begin->setIcon(icon("comecar", Qt::white));
    layout->addWidget(title);
    layout->addWidget(about);
    layout->addWidget(begin, 0, Qt::AlignLeft);
    auto* progress = new QLabel;
    progress->setObjectName("note");
    auto* question = new QLabel;
    auto* graph = new Graph;
    graph->setQuiet();
    graph->setFixedSize(520, 300);
    layout->addWidget(progress);
    layout->addWidget(question);
    layout->addWidget(graph);

    QVector<QPushButton*> buttons;
    for (int i = 0; i < 4; ++i) {
        buttons.push_back(new QPushButton);
        layout->addWidget(buttons.back(), 0, Qt::AlignLeft);
    }
    auto* feedback = new QLabel;
    auto* why = new QLabel;
    auto* next = new QPushButton;
    next->setObjectName("primary");
    next->setIcon(icon("seguinte", Qt::white));
    layout->addWidget(feedback);
    layout->addWidget(why);
    layout->addWidget(next, 0, Qt::AlignLeft);
    layout->addStretch();

    auto state = std::make_shared<State>();
    const Content* texts = &content;  // vive mais do que as páginas
    const auto L = [texts](const char* pt, const char* en, const char* es) { return QString::fromStdString(texts->lang().L(pt, en, es)); };
    const auto ask = [=] {
        const ml::Question& q = state->list[state->at];
        state->answered = false;
        progress->setText(texts->text("question", {{"n", QString::number(state->at + 1)},
                                                   {"total", QString::number(state->list.size())}}));
        show(question, html(q.text));
        question->show();
        graph->setVisible(q.graph.has_value());
        if (q.graph) graph->draw(*q.graph);
        for (int i = 0; i < 4; ++i) {
            buttons[i]->setVisible(i < static_cast<int>(q.options.size()));
            if (!buttons[i]->isVisibleTo(page)) continue;
            const QPixmap picture = MathText::picture(html(q.options[i]), 600);
            buttons[i]->setIcon(QIcon(picture));
            buttons[i]->setProperty("copiar", html(q.options[i]));
            buttons[i]->setIconSize(picture.deviceIndependentSize().toSize());
            buttons[i]->setMinimumSize(std::max(220, buttons[i]->iconSize().width() + 40), buttons[i]->iconSize().height() + 18);
            mark(buttons[i], "");
        }
        feedback->hide();
        why->hide();
        next->hide();
    };
    const auto start = [=, &random] {
        if (topic == "teste-geral") {
            std::vector<std::string> ids;
            for (const Topic& t : texts->topics()) ids.push_back(t.id.toStdString());
            state->list = ml::makeGeneralTest(12, ids, random, texts->lang());
        } else {
            state->list = ml::makeTest(topic.toStdString(), questions, random, texts->lang());
        }
        state->at = state->right = 0;
        title->hide();
        about->hide();
        begin->hide();
        progress->show();
        ask();
    };
    for (int i = 0; i < 4; ++i)
        QObject::connect(buttons[i], &QPushButton::clicked, page, [=] {
            if (state->answered) return;
            state->answered = true;
            const ml::Question& q = state->list[state->at];
            const bool right = i == q.correct;
            state->right += right;
            mark(buttons[q.correct], "ok");
            if (!right) mark(buttons[i], "no");
            feedback->setText(texts->text(right ? "right" : "incorrect"));
            feedback->show();
            show(why, html(q.why));
            why->show();
            next->setText(texts->text(state->at + 1 < static_cast<int>(state->list.size()) ? "next" : "finish"));
            next->show();
        });
    QObject::connect(next, &QPushButton::clicked, page, [=] {
        if (state->at >= static_cast<int>(state->list.size())) return start();
        if (++state->at < static_cast<int>(state->list.size())) return ask();
        // resultado
        progress->setText(texts->text("result", {{"right", QString::number(state->right)},
                                                 {"total", QString::number(state->list.size())}}));
        question->hide();
        graph->hide();
        for (auto* button : buttons) button->hide();
        feedback->hide();
        why->hide();
        next->setText(texts->text("again"));
        const int percent = static_cast<int>(std::lround(100.0 * state->right / std::max<std::size_t>(1, state->list.size())));
        feedback->setText(percent >= 85   ? L("Excelente, dominas este teste.", "Excellent, you have mastered this test.", "Excelente, dominas este test.")
                          : percent >= 50 ? L("Bom caminho. Revê as explicações das que falhaste e tenta outra vez.",
                                              "Good progress. Review the explanations of the ones you missed and try again.",
                                              "Buen camino. Repasa las explicaciones de las que fallaste y prueba otra vez.")
                                          : L("Volta à Introdução e a «Explorar», depois tenta de novo. É assim que se aprende.",
                                              "Go back to the Introduction and to “Explore”, then try again. That is how we learn.",
                                              "Vuelve a la Introducción y a «Explorar», y prueba de nuevo. Así se aprende."));
        feedback->show();
        if (percent > bestScore(topic)) {
            QSettings().setValue("best/" + topic, percent);
            if (recorded) recorded();
        }
    });

    question->setWordWrap(true);
    feedback->setWordWrap(true);
    if (topic == "teste-geral" || ml::hasQuiz(topic.toStdString())) {
        title->setText(L("Testa o que aprendeste", "Test what you have learned", "Pon a prueba lo que has aprendido"));
        QString text = QString("%1 %2").arg(topic == "teste-geral" ? 12 : questions)
                           .arg(L("perguntas com números gerados na hora, por isso cada teste é diferente.",
                                  "questions with numbers generated on the spot, so every test is different.",
                                  "preguntas con números generados al momento, así que cada test es distinto."));
        if (bestScore(topic) >= 0)
            text += QString(" %1 %2%.").arg(L("O teu melhor resultado:", "Your best result:", "Tu mejor resultado:")).arg(bestScore(topic));
        about->setText(text);
        begin->setText(L("Começar teste", "Start test", "Empezar test"));
        QObject::connect(begin, &QPushButton::clicked, page, start);
        progress->hide();
        question->hide();
        graph->hide();
        for (auto* button : buttons) button->hide();
        feedback->hide();
        why->hide();
        next->hide();
    } else {
        title->hide();
        about->hide();
        begin->hide();
        progress->setText(content.text("noQuiz"));
        question->hide();
        graph->hide();
        for (auto* button : buttons) button->hide();
        feedback->hide();
        why->hide();
        next->hide();
    }
    return scroll;
}

}  // namespace app
