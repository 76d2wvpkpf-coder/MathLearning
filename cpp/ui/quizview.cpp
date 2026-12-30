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

    auto* progress = new QLabel;
    progress->setObjectName("note");
    auto* question = new QLabel;
    auto* graph = new Graph;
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
        if (percent > bestScore(topic)) {
            QSettings().setValue("best/" + topic, percent);
            if (recorded) recorded();
        }
    });

    if (topic == "teste-geral" || ml::hasQuiz(topic.toStdString())) {
        start();
    } else {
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
