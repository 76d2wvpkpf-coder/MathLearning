#include "calculatorview.h"

#include <QApplication>
#include <QCheckBox>
#include <QKeyEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QClipboard>
#include <QDate>
#include <QLocale>
#include <QPointer>
#include <QRegularExpression>
#include <QSettings>
#include <QStackedWidget>
#include <QTabBar>
#include <QTimer>
#include <QVBoxLayout>
#include <cmath>
#include <limits>
#include <memory>

#include "graph.h"
#include "mathedit.h"
#include "mathtext.h"
#include "ml/expr.h"
#include "ml/plaintext.h"
#include "toolsview.h"
#include "theme.h"
#include "writing.h"

namespace app {
namespace {

constexpr int historyMax = 10;  // entradas guardadas em «Calcular expressão»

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
    MathEdit* input;
    QLabel* preview;
};

struct State {
    QList<Row> rows;
    MathEdit* active = nullptr;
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

Graph* drawing(const ml::Sketch& sketch) {
    auto* graph = new Graph;
    graph->offerDetails();
    graph->setFixedSize(660, 420);
    graph->draw(sketch);
    return graph;
}

/// Um número escrito à mão: aceita vírgula e frações.
std::optional<double> number(QString text) {
    try {
        const double v = ml::Expression::parse(text.replace(',', '.').replace(QChar(0x2212), '-').toStdString()).evaluate({});
        if (std::isfinite(v)) return v;
    } catch (const std::exception&) {
    }
    return std::nullopt;
}

QLineEdit* field(const char* value) {
    auto* box = new QLineEdit(value);
    box->setFixedWidth(80);
    return box;
}

/// A derivada no gráfico e a área entre a e b.
QWidget* graphTools(Graph* graph, std::shared_ptr<const ml::Calculation> result, std::shared_ptr<const ml::Lang> lang) {
    const auto tr = [&lang](const char* key) { return qs(lang->tr(key)); };
    auto* box = new QWidget;
    auto* layout = new QVBoxLayout(box);
    layout->setContentsMargins(0, 0, 0, 0);
    auto* derivative = new QCheckBox(tr("Mostrar a derivada f ′ (tracejado)"));
    derivative->setVisible(static_cast<bool>(result->derivative));
    layout->addWidget(derivative);
    auto* across = new QHBoxLayout;
    auto* from = field("0");
    auto* to = field("2");
    auto* go = new QPushButton(tr("Calcular área"));
    across->addWidget(new QLabel(tr("Área de a")));
    across->addWidget(from);
    across->addWidget(new QLabel(tr("até b")));
    across->addWidget(to);
    go->setIcon(icon("area", theme().ink));
    across->addWidget(go);
    across->addStretch();
    layout->addLayout(across);
    auto* out = new QLabel;
    out->setWordWrap(true);
    out->hide();
    layout->addWidget(out);

    auto limits = std::make_shared<std::optional<std::pair<double, double>>>();
    const auto redraw = [=] {
        ml::Sketch sketch = *result->graph;
        if (derivative->isChecked()) {
            sketch.dashFrom = sketch.functions.size();
            sketch.functions.push_back(result->derivative);
        }
        out->hide();
        if (*limits) {
            const std::string text = ml::areaText(*result, (*limits)->first, (*limits)->second, *lang, &sketch);
            out->setPixmap(MathText::picture(qs(text), textWidth));
            out->show();
        }
        graph->draw(sketch);
    };
    QObject::connect(derivative, &QCheckBox::toggled, box, redraw);
    const auto area = [=] {
        const double nan = std::numeric_limits<double>::quiet_NaN();
        *limits = std::make_pair(number(from->text()).value_or(nan), number(to->text()).value_or(nan));
        redraw();
    };
    QObject::connect(go, &QPushButton::clicked, box, area);
    QObject::connect(from, &QLineEdit::returnPressed, box, area);
    QObject::connect(to, &QLineEdit::returnPressed, box, area);
    return box;
}

/// A tabela de valores, que abre e fecha.
QWidget* valueTable(std::shared_ptr<const ml::Calculation> result, std::shared_ptr<const ml::Lang> lang) {
    const auto tr = [&lang](const char* key) { return qs(lang->tr(key)); };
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
    auto* inside = new QVBoxLayout(body);
    layout->addWidget(body);
    auto* across = new QHBoxLayout;
    auto* start = field("-5");
    auto* step = field("1");
    across->addWidget(new QLabel(tr("Começa em")));
    across->addWidget(start);
    across->addWidget(new QLabel(tr("Passo")));
    across->addWidget(step);
    across->addStretch();
    inside->addLayout(across);
    auto* wrong = new QLabel(tr("Escreve um início e um passo diferente de 0."));
    inside->addWidget(wrong);
    auto* grid = new QGridLayout;
    grid->setHorizontalSpacing(28);
    auto* holder = new QHBoxLayout;
    holder->addLayout(grid);
    holder->addStretch();
    inside->addLayout(holder);

    const int columns = static_cast<int>(result->functions.size()) + 1;
    std::vector<QLabel*> cells;
    for (int row = 0; row < 12; ++row)
        for (int column = 0; column < columns; ++column) {
            auto* cell = new QLabel(row ? "" : column ? QString("%1(x)").arg(QChar("fgh"[column - 1])) : "x");
            if (!row) cell->setObjectName("heading");
            grid->addWidget(cell, row, column, Qt::AlignRight);
            cells.push_back(cell);
        }
    const auto fill = [=] {
        const auto first = number(start->text()), by = number(step->text());
        const bool good = first && by && *by != 0;
        wrong->setVisible(!good);
        for (std::size_t i = columns; i < cells.size(); ++i) {
            cells[i]->setVisible(good);
            if (!good) continue;
            const int row = static_cast<int>(i) / columns, column = static_cast<int>(i) % columns;
            const double x = *first + (row - 1) * *by;
            if (!column) {
                cells[i]->setText(qs(lang->fmt(x)));
                continue;
            }
            const double y = result->functions[column - 1](x);
            cells[i]->setText(std::isfinite(y) ? qs(lang->fmt(y, 4)) : "—");
        }
    };
    QObject::connect(start, &QLineEdit::textChanged, card, fill);
    QObject::connect(step, &QLineEdit::textChanged, card, fill);
    const QString name = tr("Tabela de valores");
    const auto show = [=](bool open) {
        title->setText((open ? "▾  " : "▸  ") + name);
        body->setVisible(open);
    };
    QObject::connect(title, &QPushButton::toggled, card, show);
    fill();
    show(false);
    return card;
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
    Graph* graph = result.graph ? drawing(*result.graph) : nullptr;
    if (graph) out->addWidget(graph);
    if (!result.note.empty()) {
        auto* note = new QLabel(qs(result.note));
        note->setWordWrap(true);
        out->addWidget(note);
    }
    std::shared_ptr<const ml::Calculation> kept;
    std::shared_ptr<const ml::Lang> words;
    if (graph && !result.functions.empty()) {
        kept = std::make_shared<ml::Calculation>(result);
        words = std::make_shared<ml::Lang>(lang);
        out->addWidget(graphTools(graph, kept, words));
    }
    if (result.plane) {
        auto* note = new QLabel(tr("No plano complexo: a parte real na horizontal, a imaginária na vertical."));
        note->setWordWrap(true);
        out->addWidget(note);
        out->addWidget(drawing(*result.plane));
    }
    for (const ml::Section& part : result.sections) out->addWidget(section(part));
    if (kept) out->addWidget(valueTable(kept, words));
}

namespace {

/// O glossário: o que se pode escrever na linha de texto e como fica.
QWidget* glossaryPage(const Content& content, std::function<void(const QString&)> use) {
    auto* scroll = new QScrollArea;
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->viewport()->setAutoFillBackground(false);
    auto* page = new QWidget;
    scroll->setWidget(page);
    page->setAutoFillBackground(false);
    auto* layout = new QVBoxLayout(page);
    const ml::Lang& lang = content.lang();
    const auto say = [&lang](const std::array<const char*, 3>& words) { return qs(lang.L(words[0], words[1], words[2])); };
    auto* help = new QLabel(say({"Tudo o que está aqui pode ser escrito diretamente na caixa da expressão, onde se transforma logo. Carrega num exemplo para o experimentar. Os argumentos separam-se com «;».",
                                 "Everything listed here can be typed straight into the expression box, where it turns into notation. Click an example to try it. Separate arguments with “;”.",
                                 "Todo lo que aparece aquí se puede escribir en la caja de la expresión, donde se transforma al momento. Pulsa un ejemplo para probarlo. Los argumentos se separan con «;»."}));
    help->setWordWrap(true);
    help->setObjectName("note");
    layout->addWidget(help);
    for (const ml::GlossaryGroup& group : ml::glossary()) {
        layout->addWidget(heading(say(group.title)));
        auto* grid = new QGridLayout;
        grid->setHorizontalSpacing(18);
        grid->setColumnStretch(3, 1);
        int n = 0;
        for (const ml::GlossaryEntry& entry : group.entries) {
            const QString source = QString::fromUtf8(entry.source);
            auto* button = new QPushButton(source);
            button->setCursor(Qt::PointingHandCursor);
            button->setStyleSheet("font-family: 'Menlo', 'DejaVu Sans Mono', monospace; font-size: 14px; text-align: left;");
            QObject::connect(button, &QPushButton::clicked, page, [use, source] { use(source); });
            grid->addWidget(button, n, 0);
            auto* shown = new QLabel("—");
            try {
                shown->setPixmap(MathText::picture(
                    "$\\displaystyle " + qs(ml::previewLatex(ml::fromPlainText(entry.source), lang)) + "$", 300));
            } catch (const std::exception&) {
            }
            grid->addWidget(shown, n, 1);
            auto* what = new QLabel(say(entry.what));
            what->setWordWrap(true);
            what->setMinimumWidth(240);
            what->setObjectName("hint");
            grid->addWidget(what, n, 2);
            ++n;
        }
        layout->addLayout(grid);
    }
    layout->addStretch();
    return scroll;
}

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

    auto* help = new QLabel(content.text("calcHelp"));
    help->setWordWrap(true);
    help->setObjectName("note");
    layout->addWidget(help);

    auto* inputs = new QVBoxLayout;
    layout->addLayout(inputs);
    // as sugestões, por baixo das caixas
    auto* offers = new QWidget;
    auto* offered = new QHBoxLayout(offers);
    offered->setContentsMargins(44, 0, 0, 0);
    offered->setSpacing(6);
    offered->addStretch();
    layout->addWidget(offers);
    const auto suggest = [offers, offered, state = state.get()] {
        MathEdit* input = state->active ? state->active : state->rows.isEmpty() ? nullptr : state->rows.first().input;
        if (!input) return;
        while (offered->count() > 1) {
            auto* item = offered->takeAt(0);
            item->widget()->deleteLater();
            delete item;
        }
        std::vector<std::string> history;
        for (const QString& entry : QSettings().value("history").toStringList())
            if (!entry.contains('\n')) history.push_back(entry.toStdString());
        int at = 0;
        for (const ml::Suggestion& s : ml::suggest(input->written().toStdString(), history)) {
            auto* button = new QPushButton(QString::fromStdString(s.label));
            button->setFocusPolicy(Qt::NoFocus);
            button->setCursor(Qt::PointingHandCursor);
            button->setObjectName("sug");
            offered->insertWidget(at++, button);
            QObject::connect(button, &QPushButton::clicked, offers, [input = QPointer<MathEdit>(input), next = QString::fromStdString(s.next)] {
                if (!input) return;
                input->setTyped(next);
                input->setFocus();
            });
        }
    };
    auto* solve = new QPushButton(content.text("solve"));
    solve->setObjectName("primary");
    auto* more = new QPushButton(content.text("compare"));
    auto* wipe = new QPushButton(content.text("clear"));
    auto* actions = new QHBoxLayout;
    solve->setIcon(icon("resolver", Qt::white));
    more->setIcon(icon("mais", theme().ink));
    wipe->setIcon(icon("borracha", theme().ink));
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
        // a caixa já mostra a expressão: só se repete por baixo o que ela não sabe desenhar (∫, lim, Σ, d/dx)
        static const QRegularExpression extra(R"((int|lim|sum)\(|d/dx)");
        row.preview->setVisible(text.contains(extra));
        if (!text.contains(extra)) return;
        try {
            row.preview->setPixmap(MathText::picture("$" + qs(ml::previewLatex(text.toStdString(), texts->lang())) + "$", textWidth));
        } catch (const std::exception&) {  // ainda a meio de escrever
            row.preview->setText("…");
        }
    };

    auto run = std::make_shared<std::function<bool()>>();
    *run = [=, state = state.get()] {
        save();
        delete state->results;
        state->results = new QWidget;
        auto* out = new QVBoxLayout(state->results);
        out->setContentsMargins(0, 0, 0, 0);
        out->setSpacing(12);
        layout->insertWidget(layout->count() - 2, state->results);  // antes do histórico
        std::vector<std::string> expressions;
        for (const Row& row : state->rows) expressions.push_back(row.input->text().toStdString());
        try {
            showCalculation(out, ml::calculate(expressions, texts->lang()), texts->lang());
            return true;
        } catch (const std::exception& problem) {
            showError(out, problem.what());
            return false;
        }
    };

    const auto reveal = [=, state = state.get()] {
        QTimer::singleShot(0, scroll, [=] {
            if (state->results) scroll->verticalScrollBar()->setValue(state->results->y() - 10);
        });
    };
    // o histórico: o que se resolveu sem erros, do mais recente para o mais antigo (fica depois do resultado)
    auto* past = new QWidget;
    auto* pastLayout = new QVBoxLayout(past);
    pastLayout->setContentsMargins(0, 0, 0, 0);
    auto open = std::make_shared<bool>(false);
    auto draw = std::make_shared<std::function<void()>>();
    auto reuse = std::make_shared<std::function<void(const QString&)>>();
    const auto say = [texts](const char* pt, const char* en, const char* es) { return qs(texts->lang().L(pt, en, es)); };
    const auto keep = [draw](const QStringList& list) {
        QSettings().setValue("history", list);
        // só depois de o botão que o pediu ter acabado, porque desaparece com a lista
        QTimer::singleShot(0, qApp, [draw] { if (*draw) (*draw)(); });
    };
    *draw = [=, guard = QPointer<QWidget>(past)] {
        if (!guard) return;
        while (auto* item = pastLayout->takeAt(0)) {
            if (item->widget()) item->widget()->deleteLater();
            delete item;
        }
        QStringList list = QSettings().value("history").toStringList();
        // os mais antigos apagam-se, mesmo os que já lá estavam
        if (list.size() > historyMax) QSettings().setValue("history", list = list.mid(0, historyMax));
        if (list.isEmpty()) return;
        auto* head = new QPushButton((*open ? "▼ " : "▶ ") + say("Histórico", "History", "Historial") + QString(" (%1)").arg(list.size()));
        head->setCursor(Qt::PointingHandCursor);
        pastLayout->addWidget(head, 0, Qt::AlignLeft);
        QObject::connect(head, &QPushButton::clicked, past, [open, keep, list] {
            *open = !*open;
            keep(list);
        });
        if (!*open) return;
        for (int i = 0; i < list.size(); ++i) {
            const QString entry = list[i];
            auto* line = new QWidget;
            auto* across = new QHBoxLayout(line);
            across->setContentsMargins(0, 0, 0, 0);
            QStringList shown;
            for (const QString& part : entry.split('\n')) {
                try {
                    shown << "$" + qs(ml::previewLatex(part.toStdString(), texts->lang())) + "$";
                } catch (const std::exception&) {
                    shown << part;
                }
            }
            auto* use = new QPushButton;
            const QString source = shown.join("  ;  ");
            const QPixmap ink = MathText::picture(source, textWidth - 220);
            use->setIcon(QIcon(ink));
            use->setIconSize(ink.deviceIndependentSize().toSize());
            use->setMinimumHeight(use->iconSize().height() + 14);
            use->setStyleSheet("text-align: left");
            use->setProperty("copiar", source);
            use->setCursor(Qt::PointingHandCursor);
            auto* copy = new QPushButton(say("Copiar", "Copy", "Copiar"));
            auto* drop = new QPushButton("✕");
            drop->setToolTip(say("Apagar do histórico", "Remove from history", "Borrar del historial"));
            across->addWidget(use, 1);
            across->addWidget(copy);
            across->addWidget(drop);
            pastLayout->addWidget(line);
            QObject::connect(use, &QPushButton::clicked, past, [reuse, entry] {
                QTimer::singleShot(0, qApp, [reuse, entry] { if (*reuse) (*reuse)(entry); });
            });
            QObject::connect(copy, &QPushButton::clicked, past, [copy, entry, done = say("Copiado ✓", "Copied ✓", "Copiado ✓")] {
                QApplication::clipboard()->setText(entry);
                copy->setText(done);
            });
            QObject::connect(drop, &QPushButton::clicked, past, [keep, list, i] {
                QStringList left = list;
                left.removeAt(i);
                keep(left);
            });
        }
        // dois toques, para não se perder tudo sem querer
        auto* wipeAll = new QPushButton(say("Limpar histórico", "Clear history", "Borrar historial"));
        pastLayout->addWidget(wipeAll, 0, Qt::AlignLeft);
        const QString sure = say("Tocar outra vez para apagar tudo", "Click again to clear everything", "Pulsa otra vez para borrar todo");
        QObject::connect(wipeAll, &QPushButton::clicked, past, [wipeAll, keep, sure, ask = wipeAll->text()] {
            if (wipeAll->text() == sure) return keep({});
            wipeAll->setText(sure);
            QTimer::singleShot(3000, wipeAll, [wipeAll, ask] { wipeAll->setText(ask); });
        });
    };
    const auto record = [keep, state = state.get()] {
        QStringList parts;
        for (const Row& row : state->rows)
            if (!row.input->text().trimmed().isEmpty()) parts << row.input->text();
        if (parts.isEmpty()) return;
        QStringList list = QSettings().value("history").toStringList();
        list.removeAll(parts.join('\n'));
        list.prepend(parts.join('\n'));
        keep(list.mid(0, historyMax));
    };

    // a resolução anterior apaga-se com a borracha antes de vir a nova
    const auto solveNow = [run, reveal, record, scroll, state = state.get()] {
        erase(scroll, {state->results}, [run, reveal, record] {
            if ((*run)()) record();
            reveal();
        });
    };

    const auto addRow = [=, state = state.get()](const QString& text) {
        Row row{new QWidget, new MathEdit(text), new QLabel};
        if (state->rows.isEmpty()) row.input->setObjectName("caixa");
        auto* box = new QVBoxLayout(row.box);
        box->setContentsMargins(0, 0, 0, 0);
        auto* across = new QHBoxLayout;
        auto* dot = new QLabel(state->rows.isEmpty() ? "●" : state->rows.size() == 1 ? "●●" : "●●●");
        dot->setFixedWidth(40);
        across->addWidget(dot);
        across->addWidget(row.input, 1);
        box->addLayout(across);
        row.preview->setContentsMargins(44, 0, 0, 0);
        box->addWidget(row.preview);
        inputs->addWidget(row.box);
        state->rows.push_back(row);
        row.input->changed = [preview, suggest, row, state] {
            preview(row);
            state->active = row.input;
            suggest();
        };
        row.input->describe = [texts](const ml::MathRow& symbols, std::size_t at) { return qs(ml::symbolName(symbols, at, texts->lang())); };
        row.input->returned = solveNow;
        row.input->focused = [state, suggest, input = row.input] {
            state->active = input;
            suggest();
        };
        preview(row);
        more->setEnabled(state->rows.size() < 3);
    };

    // para andar dentro das frações sem o teclado do computador
    {
        const std::pair<const char*, int> arrows[] = {{"←", Qt::Key_Left}, {"→", Qt::Key_Right}, {"↑", Qt::Key_Up},
                                                      {"↓", Qt::Key_Down}, {"⌫", Qt::Key_Backspace}};
        const char* const tips[][3] = {{"Mover o cursor para a esquerda", "Move the cursor left", "Mover el cursor a la izquierda"},
                                       {"Mover o cursor para a direita", "Move the cursor right", "Mover el cursor a la derecha"},
                                       {"Subir (numerador)", "Up (numerator)", "Subir (numerador)"},
                                       {"Descer (denominador)", "Down (denominator)", "Bajar (denominador)"},
                                       {"Apagar", "Delete", "Borrar"}};
        auto* across = new QHBoxLayout;
        int i = 0;
        for (const auto& [label, code] : arrows) {
            auto* button = new QPushButton(QString::fromUtf8(label));
            button->setFocusPolicy(Qt::NoFocus);
            button->setCursor(Qt::PointingHandCursor);
            button->setMinimumWidth(56);
            button->setToolTip(qs(texts->lang().L(tips[i][0], tips[i][1], tips[i][2])));
            ++i;
            QObject::connect(button, &QPushButton::clicked, page, [state = state.get(), code = code] {
                MathEdit* input = state->active ? state->active : state->rows.first().input;
                QKeyEvent press(QEvent::KeyPress, code, Qt::NoModifier);
                QApplication::sendEvent(input, &press);
                input->setFocus();
            });
            across->addWidget(button);
        }
        across->addStretch();
        layout->addLayout(across);
    }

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
                MathEdit* input = state->active ? state->active : state->rows.first().input;
                QString piece = insert;
                if (piece == "||¦|") piece = "|¦|";  // módulo: o cursor fica entre as barras
                else if (const qsizetype at = piece.indexOf('|'); at >= 0) piece.replace(at, 1, QChar(0x00A6));
                input->insert(piece);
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
    layout->addWidget(past);
    layout->addStretch();

    *reuse = [=, state = state.get()](const QString& entry) {
        const QStringList parts = entry.split('\n');
        while (state->rows.size() > 1) delete state->rows.takeLast().box;
        state->active = state->rows.first().input;
        state->rows.first().input->setText(parts.first());
        for (int i = 1; i < parts.size() && i < 3; ++i) addRow(parts[i]);
        more->setEnabled(state->rows.size() < 3);
        scroll->verticalScrollBar()->setValue(0);
        solveNow();
    };
    (*draw)();

    auto* copyAll = new QPushButton(say("Copiar", "Copy", "Copiar"));
    actions->insertWidget(2, copyAll);
    QObject::connect(copyAll, &QPushButton::clicked, page, [copyAll, state = state.get(), say] {
        QStringList parts;
        for (const Row& row : state->rows)
            if (!row.input->text().isEmpty()) parts << row.input->text();
        if (parts.isEmpty()) return;
        QApplication::clipboard()->setText(parts.join('\n'));
        copyAll->setText(say("Copiado ✓", "Copied ✓", "Copiado ✓"));
        QTimer::singleShot(1200, copyAll, [copyAll, say] { copyAll->setText(say("Copiar", "Copy", "Copiar")); });
    });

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
        save();
        erase(scroll, {state->results}, [state, old = QPointer<QWidget>(state->results)] {
            if (!old || state->results != old) return;
            delete state->results;
            state->results = nullptr;
        });
    });

    const QStringList saved = QSettings().value("calc", QStringList{"x² − 2x − 3"}).toStringList();
    for (int i = 0; i < saved.size() && i < 3; ++i) addRow(saved[i]);
    if (state->rows.isEmpty()) addRow("");
    state->active = state->rows.first().input;
    // a caixa fica logo pronta a escrever, com o cursor a piscar no fim
    QTimer::singleShot(0, state->rows.first().input, [input = state->rows.first().input] { input->setFocus(); });
    suggest();
    // o estado vive enquanto a página viver
    QObject::connect(page, &QObject::destroyed, [state, run, draw, reuse] {});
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
    tabs->addTab(qs(content.lang().L("Glossário", "Glossary", "Glosario")));
    auto* expression = expressionPage(content);
    pages->addWidget(expression);
    pages->addWidget(makePolynomials(content));
    pages->addWidget(makeMatrices(content));
    pages->addWidget(makeVectors(content));
    pages->addWidget(glossaryPage(content, [tabs, expression](const QString& source) {
        tabs->setCurrentIndex(0);
        if (auto* input = expression->findChild<QWidget*>("caixa")) static_cast<MathEdit*>(input)->setTyped(source);
    }));
    const char* pictures[] = {"resolver", "explorar", "matriz", "seguinte", "perceber"};
    for (int i = 0; i < 5; ++i) tabs->setTabIcon(i, icon(pictures[i], theme().ink));
    // como na Swift: a data e o título por cima dos separadores
    auto* lesson = new QLabel(qs(content.lang().tr("Exercícios")) + "   ·   " +
                              QLocale(qs(content.lang().code)).toString(QDate::currentDate(), QLocale::LongFormat));
    lesson->setObjectName("lesson");
    layout->addWidget(lesson);
    auto* title = new QLabel(qs(content.lang().tr("Calcular expressão")));
    title->setObjectName("title");
    layout->addWidget(title, 0, Qt::AlignLeft);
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
