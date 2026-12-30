#include "calculatorview.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QStackedWidget>
#include <QTabBar>
#include <QTimer>
#include <QVBoxLayout>
#include <memory>

#include "graph.h"
#include "mathtext.h"
#include "toolsview.h"
#include "writing.h"

namespace app {
namespace {

constexpr int textWidth = 660;

QString qs(const std::string& s) { return QString::fromStdString(s); }

struct Key {
    const char* label;
    const char* insert;   // «|» marca onde fica o cursor
    const char* tip = "";  // em português; traduz-se como na versão web
};

struct Group {
    const char* title;
    std::vector<Key> keys;
};

const std::vector<Group>& groups() {
    static const std::vector<Group> all{
        {"Números e operações",
         {{"x", "x", "variável x"}, {"+", " + "}, {"−", " − "}, {"×", " × "}, {"÷", " ÷ "}, {"( )", "(|)"}, {"π", "π", "pi"},
          {"e", "e", "número e"}, {"i", "i", "unidade imaginária: i² = −1"}, {"=", " = "}, {"<", " < "}, {">", " > "},
          {"≤", " ≤ "}, {"≥", " ≥ "}}},
        {"Frações, potências e raízes",
         {{"a⁄b", "(|)/()", "fração"}, {"x²", "²", "ao quadrado"}, {"x³", "³", "ao cubo"}, {"xⁿ", "^(|)", "potência"},
          {"x⁻¹", "^(-1)", "inverso"}, {"√", "√(|)", "raiz quadrada"}, {"∛", "∛(|)", "raiz cúbica"}, {"|x|", "||¦|", "módulo"},
          {"eˣ", "e^(|)", "exponencial"}, {"10ˣ", "10^(|)", "potência de 10"}, {"°", "°", "graus"}}},
        {"Funções",
         {{"ln", "ln(|)"}, {"log", "log(|)"}, {"log₂", "log₂(|)"}, {"sin", "sin(|)"}, {"cos", "cos(|)"}, {"tan", "tan(|)"},
          {"sin⁻¹", "sin⁻¹(|)"}, {"cos⁻¹", "cos⁻¹(|)"}, {"tan⁻¹", "tan⁻¹(|)"}}},
        {"Mais trigonometria",
         {{"cot", "cot(|)", "cotangente"}, {"sec", "sec(|)", "secante"}, {"cosec", "cosec(|)", "cossecante"},
          {"sinh", "sinh(|)", "seno hiperbólico"}, {"cosh", "cosh(|)", "cosseno hiperbólico"}, {"tanh", "tanh(|)", "tangente hiperbólica"}}},
        {"Cálculo",
         {{"d⁄dx", "d/dx(|)", "derivada"}, {"∫", "int(|)", "primitiva"}, {"∫ₐᵇ", "int(|; 0; 1)", "integral definido"},
          {"lim", "lim(|; 0)", "limite"}, {"Σ", "sum(|; 1; 5)", "somatório"}, {"n", "n", "índice do somatório"}, {"∞", "∞", "infinito"}}},
        {"Outras operações",
         {{"n!", "!", "fatorial"}, {"Cⁿₖ", "C(|; )", "combinações"}, {"logₙ", "log_|(x)", "logaritmo de base n"}}}};
    return all;
}

const std::pair<const char*, const char*> examples[] = {
    {"Parábola", "x² − 2x − 3"},      {"Δ negativo", "x² − 2x + 5 = 0"}, {"Polinómio", "x³ − 2x² − 5x + 6"},
    {"Fração", "(x + 1)/(x − 2)"},    {"Módulo", "|2x − 3| = 5"},        {"Exponencial", "3·2^(x) − 1 = 23"},
    {"Logaritmo", "ln(x − 1) = 2"},   {"Raiz", "√(x + 4)"},              {"Trigonometria", "sin(x) = 1/2"},
    {"Inequação", "x² − 4 ≤ 0"},      {"Conta", "(2 + 3)² × 4 − √(81)"}, {"Derivada", "d/dx(x³ − 3x)"},
    {"Integral", "int(x²; 0; 2)"},    {"Limite", "lim(sin(x)/x; 0)"},    {"Somatório", "sum(n²; 1; 5)"},
    {"Combinações", "C(5; 2) + 4!"}};

/// Botões que passam para a linha de baixo quando não cabem.
QWidget* rows(const QList<QWidget*>& widgets, int perRow) {
    auto* box = new QWidget;
    auto* grid = new QGridLayout(box);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setSpacing(6);
    for (int i = 0; i < widgets.size(); ++i) grid->addWidget(widgets[i], i / perRow, i % perRow);
    grid->setColumnStretch(perRow, 1);
    return box;
}

struct Row {
    QWidget* box;
    QLineEdit* input;
    QLabel* preview;
};

struct State {
    QList<Row> rows;
    QLineEdit* active = nullptr;
    QWidget* results = nullptr;
};

QLabel* picture(const std::string& html) {
    auto* label = new QLabel;
    label->setPixmap(MathText::picture(qs(html), textWidth));
    return label;
}

QLabel* heading(const QString& text) {
    auto* label = new QLabel(text);
    label->setObjectName("heading");
    return label;
}

/// Uma parte da resolução, que abre e fecha.
QWidget* section(const ml::Section& part) {
    auto* card = new QFrame;
    card->setObjectName("card");
    auto* layout = new QVBoxLayout(card);
    auto* title = new QPushButton;
    title->setCheckable(true);
    title->setFlat(true);
    title->setObjectName("fold");
    title->setCursor(Qt::PointingHandCursor);
    layout->addWidget(title);
    auto* body = new QWidget;
    auto* steps = new QVBoxLayout(body);
    steps->setSpacing(10);
    layout->addWidget(body);
    const QString name = qs(part.title);
    auto filled = std::make_shared<bool>(false);
    const auto show = [=, lines = part.steps](bool open) {
        title->setText((open ? "▾  " : "▸  ") + name);
        if (open && !*filled) {  // as fórmulas só se desenham quando se abre
            *filled = true;
            int number = 0;
            QList<Written*> ink;
            for (const std::string& line : lines) {
                auto* across = new QHBoxLayout;
                auto* badge = new QLabel(QString::number(++number) + ".");
                badge->setFixedWidth(28);
                across->addWidget(badge, 0, Qt::AlignTop);
                ink << new Written(MathText::picture(qs(line), textWidth));
                across->addWidget(ink.back(), 0, Qt::AlignTop);
                across->addStretch();
                steps->addLayout(across);
            }
            writeInOrder(card, ink);  // o lápis escreve os passos; um toque salta
        }
        body->setVisible(open);
    };
    QObject::connect(title, &QPushButton::toggled, card, show);
    title->setChecked(part.open);
    show(part.open);
    return card;
}

QWidget* drawing(const ml::Sketch& sketch) {
    auto* graph = new Graph;
    graph->setFixedSize(660, 420);
    graph->draw(sketch);
    return graph;
}

}  // namespace

void showError(QVBoxLayout* out, const char* message) {
    auto* error = new QLabel(QString::fromUtf8(message));
    error->setWordWrap(true);
    error->setObjectName("error");
    out->addWidget(error);
}

void showCalculation(QVBoxLayout* out, const ml::Calculation& result, const ml::Lang& lang) {
    const auto tr = [&lang](const char* key) { return qs(lang.tr(key)); };
    if (!result.answer.empty()) {
        out->addWidget(heading(tr("Resposta")));
        out->addWidget(picture(result.answer), 0, Qt::AlignLeft);
    }
    if (result.graph) out->addWidget(drawing(*result.graph));
    if (!result.note.empty()) {
        auto* note = new QLabel(qs(result.note));
        note->setWordWrap(true);
        out->addWidget(note);
    }
    if (result.plane) {
        auto* note = new QLabel(tr("No plano complexo: a parte real na horizontal, a imaginária na vertical."));
        note->setWordWrap(true);
        out->addWidget(note);
        out->addWidget(drawing(*result.plane));
    }
    for (const ml::Section& part : result.sections) out->addWidget(section(part));
}

namespace {

QWidget* expressionPage(const Content& content) {
    auto* scroll = new QScrollArea;
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->viewport()->setAutoFillBackground(false);
    auto* page = new QWidget;
    scroll->setWidget(page);
    page->setAutoFillBackground(false);
    auto* layout = new QVBoxLayout(page);
    layout->setSpacing(10);
    auto state = std::make_shared<State>();
    const Content* texts = &content;  // vive mais do que as páginas
    const auto tr = [texts](const char* key) { return qs(texts->lang().tr(key)); };

    auto* title = new QLabel(tr("Calcular expressão"));
    title->setObjectName("title");
    layout->addWidget(title, 0, Qt::AlignLeft);
    auto* help = new QLabel(content.text("calcHelp"));
    help->setWordWrap(true);
    help->setObjectName("note");
    layout->addWidget(help);

    auto* inputs = new QVBoxLayout;
    layout->addLayout(inputs);
    auto* solve = new QPushButton(content.text("solve"));
    solve->setObjectName("primary");
    auto* more = new QPushButton(content.text("compare"));
    auto* wipe = new QPushButton(content.text("clear"));
    auto* actions = new QHBoxLayout;
    actions->addWidget(solve);
    actions->addWidget(more);
    actions->addWidget(wipe);
    actions->addStretch();
    layout->addLayout(actions);

    const auto save = [state = state.get()] {
        QStringList all;
        for (const Row& row : state->rows) all << row.input->text();
        QSettings().setValue("calc", all);
    };
    const auto preview = [texts](const Row& row) {
        const QString text = row.input->text().trimmed();
        row.preview->setVisible(!text.isEmpty());
        if (text.isEmpty()) return;
        try {
            row.preview->setPixmap(MathText::picture("$" + qs(ml::previewLatex(text.toStdString(), texts->lang())) + "$", textWidth));
        } catch (const std::exception&) {  // ainda a meio de escrever
            row.preview->setText("…");
        }
    };

    auto run = std::make_shared<std::function<void()>>();
    *run = [=, state = state.get()] {
        save();
        delete state->results;
        state->results = new QWidget;
        auto* out = new QVBoxLayout(state->results);
        out->setContentsMargins(0, 0, 0, 0);
        out->setSpacing(12);
        layout->insertWidget(layout->count() - 1, state->results);
        std::vector<std::string> expressions;
        for (const Row& row : state->rows) expressions.push_back(row.input->text().toStdString());
        try {
            showCalculation(out, ml::calculate(expressions, texts->lang()), texts->lang());
        } catch (const std::exception& problem) {
            showError(out, problem.what());
        }
    };

    const auto reveal = [=, state = state.get()] {
        QTimer::singleShot(0, scroll, [=] {
            if (state->results) scroll->verticalScrollBar()->setValue(state->results->y() - 10);
        });
    };
    const auto solveNow = [run, reveal] {
        (*run)();
        reveal();
    };

    const auto addRow = [=, state = state.get()](const QString& text) {
        Row row{new QWidget, new QLineEdit(text), new QLabel};
        auto* box = new QVBoxLayout(row.box);
        box->setContentsMargins(0, 0, 0, 0);
        auto* across = new QHBoxLayout;
        auto* dot = new QLabel(state->rows.isEmpty() ? "●" : state->rows.size() == 1 ? "●●" : "●●●");
        dot->setFixedWidth(40);
        row.input->setObjectName("expression");
        row.input->setPlaceholderText("x² − 4");
        across->addWidget(dot);
        across->addWidget(row.input, 1);
        box->addLayout(across);
        row.preview->setContentsMargins(44, 0, 0, 0);
        box->addWidget(row.preview);
        inputs->addWidget(row.box);
        state->rows.push_back(row);
        QObject::connect(row.input, &QLineEdit::textChanged, page, [preview, row] { preview(row); });
        QObject::connect(row.input, &QLineEdit::returnPressed, page, solveNow);
        QObject::connect(row.input, &QLineEdit::cursorPositionChanged, page, [state, input = row.input] { state->active = input; });
        preview(row);
        more->setEnabled(state->rows.size() < 3);
    };

    // o teclado matemático
    for (const Group& group : groups()) {
        layout->addWidget(new QLabel(tr(group.title)));
        QList<QWidget*> buttons;
        for (const Key& key : group.keys) {
            auto* button = new QPushButton(QString::fromUtf8(key.label));
            button->setFocusPolicy(Qt::NoFocus);  // não rouba o cursor ao campo
            button->setCursor(Qt::PointingHandCursor);
            button->setMinimumWidth(56);
            if (*key.tip) button->setToolTip(tr(key.tip));
            QObject::connect(button, &QPushButton::clicked, page, [state = state.get(), insert = QString::fromUtf8(key.insert)] {
                QLineEdit* input = state->active ? state->active : state->rows.first().input;
                QString text = insert;
                if (text == "||¦|") text = "|¦|";  // módulo: o cursor fica entre as barras
                const QChar marker = text.contains(QChar(0x00A6)) ? QChar(0x00A6) : QLatin1Char('|');
                const bool modulus = marker == QChar(0x00A6);
                const QString selected = input->selectedText();
                const qsizetype at = text.indexOf(marker);
                if (at >= 0) text.replace(at, 1, selected);
                const int start = input->selectionStart() >= 0 ? input->selectionStart() : input->cursorPosition();
                input->insert(text);
                if (at >= 0 && (selected.isEmpty() || modulus)) input->setCursorPosition(start + static_cast<int>(at + selected.size()));
                input->setFocus();
            });
            buttons << button;
        }
        layout->addWidget(rows(buttons, 9));
    }

    layout->addWidget(new QLabel(tr("Exemplos:")));
    QList<QWidget*> samples;
    for (const auto& [name, source] : examples) {
        auto* button = new QPushButton(tr(name));
        button->setToolTip(QString::fromUtf8(source));
        QObject::connect(button, &QPushButton::clicked, page, [=, state = state.get(), text = QString::fromUtf8(source)] {
            state->rows.first().input->setText(text);
            solveNow();
        });
        samples << button;
    }
    layout->addWidget(rows(samples, 6));
    layout->addStretch();

    QObject::connect(solve, &QPushButton::clicked, page, solveNow);
    QObject::connect(more, &QPushButton::clicked, page, [=, state = state.get()] {
        addRow("");
        state->rows.last().input->setFocus();
    });
    QObject::connect(wipe, &QPushButton::clicked, page, [=, state = state.get()] {
        while (state->rows.size() > 1) delete state->rows.takeLast().box;
        state->active = state->rows.first().input;
        state->rows.first().input->clear();
        more->setEnabled(true);
        delete state->results;
        state->results = nullptr;
        save();
    });

    const QStringList saved = QSettings().value("calc", QStringList{"x² − 2x − 3"}).toStringList();
    for (int i = 0; i < saved.size() && i < 3; ++i) addRow(saved[i]);
    if (state->rows.isEmpty()) addRow("");
    // o estado vive enquanto a página viver
    QObject::connect(page, &QObject::destroyed, [state, run] {});
    if (!state->rows.first().input->text().isEmpty()) (*run)();
    return scroll;
}

}  // namespace

QWidget* makeCalculator(const Content& content) {
    auto* box = new QWidget;
    auto* layout = new QVBoxLayout(box);
    layout->setContentsMargins(0, 0, 0, 0);
    auto* tabs = new QTabBar;
    tabs->setDrawBase(false);
    tabs->setExpanding(false);
    auto* pages = new QStackedWidget;
    for (const char* name : {"Expressão", "Polinómios", "Matrizes", "Vetores"}) tabs->addTab(qs(content.lang().tr(name)));
    pages->addWidget(expressionPage(content));
    pages->addWidget(makePolynomials(content));
    pages->addWidget(makeMatrices(content));
    pages->addWidget(makeVectors(content));
    layout->addWidget(tabs, 0, Qt::AlignLeft);
    layout->addWidget(pages, 1);
    QObject::connect(tabs, &QTabBar::currentChanged, pages, [pages](int index) {
        pages->setCurrentIndex(index);
        QSettings().setValue("calcTab", index);
    });
    tabs->setCurrentIndex(QSettings().value("calcTab", 0).toInt());
    return box;
}

}  // namespace app
