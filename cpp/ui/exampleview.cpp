#include "exampleview.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPointer>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QTimer>
#include <QVBoxLayout>
#include <memory>

#include "graph.h"
#include "theme.h"
#include "writing.h"
#include "mathtext.h"
#include "ml/example.h"

namespace app {
namespace {

constexpr int textWidth = 640;

QString qs(const std::string& s) { return QString::fromStdString(s); }

struct State {
    QMap<QString, QLineEdit*> boxes;
    QList<QWidget*> steps;  // o que se apaga quando se resolve outra vez
    QObject* pen = nullptr;  // a animação da resolução atual
};

}  // namespace

QWidget* makeExample(const Content& content, const QString& topic, std::mt19937& random) {
    auto* scroll = new QScrollArea;
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->viewport()->setAutoFillBackground(false);
    auto* page = new QWidget;
    scroll->setWidget(page);
    page->setAutoFillBackground(false);
    auto* layout = new QVBoxLayout(page);
    layout->setSpacing(10);

    const std::string id = topic.toStdString();
    if (!ml::hasExample(id)) {
        layout->addWidget(new QLabel(content.text("noExample")));
        layout->addStretch();
        return scroll;
    }
    auto state = std::make_shared<State>();
    const Content* texts = &content;  // vive mais do que as páginas
    const ml::ExampleForm form = ml::exampleForm(id, content.lang());

    auto* help = new QLabel(content.text("exampleHelp"));
    help->setWordWrap(true);
    help->setObjectName("note");
    layout->addWidget(help);

    auto* fields = new QGridLayout;
    fields->setHorizontalSpacing(12);
    const bool many = form.fields.size() > 6;
    int column = 0, row = 0;
    for (const ml::Field& field : form.fields) {
        auto* label = new QLabel(qs(field.label));
        auto* box = new QLineEdit(qs(field.value));
        box->setFixedWidth(field.wide ? 320 : many ? 60 : 110);
        state->boxes.insert(qs(field.key), box);
        fields->addWidget(label, row, column, Qt::AlignRight);
        fields->addWidget(box, row, column + 1, Qt::AlignLeft);
        column += 2;
        if (column >= (many ? 8 : 4) || field.wide) column = 0, ++row;
    }
    auto* holder = new QHBoxLayout;
    holder->addLayout(fields);
    holder->addStretch();
    layout->addLayout(holder);

    auto* buttons = new QHBoxLayout;
    auto* solve = new QPushButton(content.text("solve"));
    solve->setObjectName("primary");
    auto* draw = new QPushButton(content.text("random"));
    solve->setIcon(icon("resolver", Qt::white));
    draw->setIcon(icon("dado", theme().ink));
    buttons->addWidget(solve);
    buttons->addWidget(draw);
    std::vector<QPushButton*> presets;
    for (const ml::Preset& preset : form.presets) {
        presets.push_back(new QPushButton(qs(preset.label)));
        buttons->addWidget(presets.back());
    }
    buttons->addStretch();
    layout->addLayout(buttons);

    auto* error = new QLabel;
    error->setWordWrap(true);
    error->setObjectName("error");
    layout->addWidget(error);
    auto* out = new QVBoxLayout;
    out->setSpacing(12);
    layout->addLayout(out);
    layout->addStretch();

    const auto run = [=](bool animate) {
        delete state->pen;
        state->pen = new QObject(page);
        for (QWidget* old : state->steps) {
            old->hide();
            old->deleteLater();
        }
        state->steps.clear();
        error->hide();
        ml::Values values;
        for (auto it = state->boxes.begin(); it != state->boxes.end(); ++it) values[it.key().toStdString()] = it.value()->text().toStdString();
        ml::Resolution resolution;
        try {
            resolution = ml::solve(id, values, texts->lang());
        } catch (const std::exception& problem) {
            error->setText(QString::fromUtf8(problem.what()));
            error->show();
            return;
        }
        auto* title = new QLabel(texts->text("resolution"));
        title->setObjectName("heading");
        state->steps.push_back(title);
        int number = 0;
        QList<Written*> ink;
        for (const std::string& step : resolution.steps) {
            auto* line = new QWidget;
            auto* across = new QHBoxLayout(line);
            across->setContentsMargins(0, 0, 0, 0);
            auto* badge = new QLabel(QString::number(++number) + ".");
            badge->setFixedWidth(28);
            auto* text = new Written(MathText::picture(qs(step), textWidth));
            ink << text;
            across->addWidget(badge, 0, Qt::AlignTop);
            across->addWidget(text, 0, Qt::AlignTop);
            across->addStretch();
            state->steps.push_back(line);
        }
        auto* graph = resolution.graph ? new Graph : nullptr;
        if (graph) state->steps.push_back(graph);
        // com escalas diferentes nos dois eixos, o reflexo em y = x não se percebe
        QWidget* toggle = graph && !resolution.graph->functions.empty() && resolution.graph->spanY <= 0 ? inverseSwitch(graph, id, texts->lang()) : nullptr;
        if (toggle) state->steps.push_back(toggle);
        for (QWidget* widget : state->steps) {
            out->addWidget(widget);
            widget->setVisible(!animate);
        }
        if (graph) {
            graph->setFixedSize(560, 340);
            graph->draw(*resolution.graph);
            graph->offerDetails();
        }
        if (!animate) return;
        title->show();
        // cada passo aparece quando chega a sua vez de ser escrito; o gráfico vem no fim
        writeInOrder(state->pen, ink, [scroll, graph, toggle, last = ink.isEmpty() ? nullptr : ink.back()](Written* text) {
            QWidget* line = text->parentWidget();
            line->show();
            if (graph && text == last) graph->show();
            if (toggle && text == last) toggle->show();
            QTimer::singleShot(0, line, [scroll, line] { scroll->ensureWidgetVisible(line, 0, 20); });
        });
    };

    const auto fill = [state = state.get()](const ml::Values& values) {
        for (const auto& [key, value] : values)
            if (auto* box = state->boxes.value(qs(key))) box->setText(qs(value));
    };
    // o que estava resolvido apaga-se primeiro com a borracha
    const auto again = [=, state = state.get()] {
        const QList<QWidget*> pieces(state->steps.begin(), state->steps.end());
        delete state->pen;  // para o lápis antes de apagar
        state->pen = nullptr;
        erase(scroll, pieces, [run] { run(true); });
    };
    QObject::connect(solve, &QPushButton::clicked, page, [=] { again(); });
    for (QLineEdit* box : std::as_const(state->boxes)) QObject::connect(box, &QLineEdit::returnPressed, page, [=] { again(); });
    QObject::connect(draw, &QPushButton::clicked, page, [=, &random] {
        fill(ml::randomValues(id, random, texts->lang()));
        again();
    });
    for (std::size_t i = 0; i < presets.size(); ++i)
        QObject::connect(presets[i], &QPushButton::clicked, page, [=, values = form.presets[i].values] {
            fill(values);
            again();
        });
    run(false);
    return scroll;
}

}  // namespace app
