#include "quizview.h"

#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <functional>
#include <memory>

#include "ml/quiz.h"

namespace app {

QWidget* makeQuiz(const Content& content, const QString& topic, std::mt19937& random) {
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    auto* question = new QLabel;
    question->setWordWrap(true);
    question->setObjectName("note");
    layout->addWidget(question);
    if (!ml::hasQuiz(topic.toStdString())) {
        question->setText(content.text("noQuiz"));
        layout->addStretch();
        return page;
    }

    QVector<QPushButton*> buttons;
    for (int i = 0; i < 4; ++i) {
        buttons.push_back(new QPushButton);
        layout->addWidget(buttons.back());
    }
    auto* feedback = new QLabel;
    auto* score = new QLabel;
    auto* next = new QPushButton(content.text("next"));
    layout->addWidget(feedback);
    layout->addWidget(next);
    layout->addWidget(score);
    layout->addStretch();

    struct State {
        ml::Question current;
        int right = 0, total = 0;
    };
    auto state = std::make_shared<State>();
    const Content* texts = &content;  // vive mais do que as páginas
    const auto ask = [=, &random] {
        state->current = ml::makeQuestion(topic.toStdString(), random);
        QMap<QString, QString> values;
        for (const auto& [name, value] : state->current.values)
            values.insert(QString::fromStdString(name), QString::fromStdString(value));
        question->setText(texts->text("q." + QString::fromStdString(state->current.key), values));
        for (int i = 0; i < 4; ++i) {
            buttons[i]->setText(QString::fromStdString(state->current.options[i]));
            buttons[i]->setEnabled(true);
        }
        feedback->clear();
    };
    for (int i = 0; i < 4; ++i)
        QObject::connect(buttons[i], &QPushButton::clicked, page, [=] {
            const bool right = i == state->current.correct;
            state->right += right;
            ++state->total;
            for (auto* button : buttons) button->setEnabled(false);
            feedback->setText(right ? texts->text("right")
                                    : texts->text("wrong", {{"answer", buttons[state->current.correct]->text()}}));
            score->setText(texts->text("score", {{"right", QString::number(state->right)},
                                                 {"total", QString::number(state->total)}}));
        });
    QObject::connect(next, &QPushButton::clicked, page, ask);
    ask();
    return page;
}

}  // namespace app
