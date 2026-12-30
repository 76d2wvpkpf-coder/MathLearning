#include "toolsview.h"

#include <QComboBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QTimer>
#include <QVBoxLayout>
#include <array>
#include <functional>
#include <memory>

#include "calculatorview.h"
#include "ml/tools.h"

namespace app {
namespace {

QString qs(const std::string& s) { return QString::fromStdString(s); }

struct Operation {
    const char* id;
    const char* label;
    const char* tip;  // em português; traduz-se como na versão web
};

/// Uma folha com explicação, campos, botões de operação e os resultados por baixo.
struct Page {
    QScrollArea* scroll = new QScrollArea;
    QWidget* sheet = new QWidget;
    QVBoxLayout* layout;
    const Content* texts;
    QWidget* results = nullptr;

    Page(const Content& content, const char* intro) : texts(&content) {
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setWidgetResizable(true);
        scroll->viewport()->setAutoFillBackground(false);
        scroll->setWidget(sheet);
        sheet->setAutoFillBackground(false);
        layout = new QVBoxLayout(sheet);
        layout->setSpacing(10);
        auto* note = new QLabel(tr(intro));
        note->setWordWrap(true);
        note->setObjectName("note");
        layout->addWidget(note);
    }
    QString tr(const char* key) const { return qs(texts->lang().tr(key)); }

    /// Um valor que fica guardado entre utilizações.
    QLineEdit* field(const QString& key, const QString& initial, int width = 0) {
        auto* input = new QLineEdit(QSettings().value("tools/" + key, initial).toString());
        input->setObjectName("expression");
        if (width) input->setFixedWidth(width);
        QObject::connect(input, &QLineEdit::textChanged, sheet, [key](const QString& text) { QSettings().setValue("tools/" + key, text); });
        return input;
    }
    QComboBox* size(const QString& key, int from, int initial) {
        auto* combo = new QComboBox;
        for (int i = from; i <= 5; ++i) combo->addItem(QString::number(i), i);
        combo->setCurrentIndex(std::clamp(QSettings().value("tools/" + key, initial).toInt(), from, 5) - from);
        QObject::connect(combo, &QComboBox::currentIndexChanged, sheet, [key, combo] { QSettings().setValue("tools/" + key, combo->currentData()); });
        return combo;
    }
};

void operations(const std::shared_ptr<Page>& page, const std::vector<Operation>& list, int perRow,
                std::function<ml::Calculation(const std::string&)> work) {
    auto* grid = new QGridLayout;
    grid->setSpacing(6);
    int i = 0;
    for (const Operation& op : list) {
        // os rótulos com palavras traduzem-se; os símbolos ficam como estão
        const bool words = QString::fromUtf8(op.label) == QString("car A") || QString::fromUtf8(op.label).startsWith("Ra");
        auto* button = new QPushButton(words ? page->tr(op.label) : QString::fromUtf8(op.label));
        button->setToolTip(page->tr(op.tip));
        button->setCursor(Qt::PointingHandCursor);
        button->setMinimumWidth(70);
        QObject::connect(button, &QPushButton::clicked, page->sheet, [page = page.get(), work, id = std::string(op.id)] {
            delete page->results;
            page->results = new QWidget;
            auto* out = new QVBoxLayout(page->results);
            out->setContentsMargins(0, 0, 0, 0);
            out->setSpacing(12);
            page->layout->insertWidget(page->layout->count() - 1, page->results);
            try {
                showCalculation(out, work(id), page->texts->lang());
            } catch (const std::exception& problem) {
                showError(out, problem.what());
            }
            QTimer::singleShot(0, page->scroll, [page] {
                if (page->results) page->scroll->verticalScrollBar()->setValue(page->results->y() - 10);
            });
        });
        grid->addWidget(button, i / perRow, i % perRow);
        ++i;
    }
    grid->setColumnStretch(perRow, 1);
    page->layout->addLayout(grid);
    page->layout->addStretch();
    // o estado vive enquanto a folha viver
    QObject::connect(page->sheet, &QObject::destroyed, [page] {});
}

/// Uma grelha de até 5×5 campos; mostram-se os do tamanho escolhido.
struct Grid {
    std::array<std::array<QLineEdit*, 5>, 5> cells{};
    QWidget* box = new QWidget;
    int rows = 1, columns = 1;

    Grid(Page& page, const QString& key, const QString& name, const std::vector<std::vector<const char*>>& initial) {
        auto* across = new QHBoxLayout(box);
        across->setContentsMargins(0, 0, 14, 0);
        across->addWidget(new QLabel(name + " ="));
        auto* grid = new QGridLayout;
        grid->setSpacing(4);
        across->addLayout(grid);
        box->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Maximum);  // só o espaço das células à vista
        for (int i = 0; i < 5; ++i)
            for (int j = 0; j < 5; ++j) {
                const bool given = i < static_cast<int>(initial.size()) && j < static_cast<int>(initial[i].size());
                cells[i][j] = page.field(QString("%1%2%3").arg(key).arg(i).arg(j), given ? initial[i][j] : i == j ? "1" : "0", 56);
                cells[i][j]->setAlignment(Qt::AlignCenter);
                grid->addWidget(cells[i][j], i, j);
            }
    }
    void resize(int r, int c) {
        rows = r, columns = c;
        for (int i = 0; i < 5; ++i)
            for (int j = 0; j < 5; ++j) cells[i][j]->setVisible(i < r && j < c);
    }
    ml::Cells values() const {
        ml::Cells out(rows);
        for (int i = 0; i < rows; ++i)
            for (int j = 0; j < columns; ++j) out[i].push_back(cells[i][j]->text().toStdString());
        return out;
    }
};

QHBoxLayout* line(std::initializer_list<QWidget*> widgets) {
    auto* across = new QHBoxLayout;
    for (QWidget* widget : widgets) across->addWidget(widget, 0, Qt::AlignVCenter);
    across->addStretch();
    return across;
}

}  // namespace

QWidget* makePolynomials(const Content& content) {
    auto page = std::make_shared<Page>(content, "Escreve polinómios em x (usa ^ para as potências, por exemplo x^3 − 2x + 1) e escolhe a operação.");
    auto* p = page->field("p", "x³ − 2x² − 5x + 6");
    auto* q = page->field("q", "x − 1");
    auto* a = page->field("a", "2", 90);
    for (const auto& [name, input] : {std::pair{"P(x)", p}, std::pair{"Q(x)", q}, std::pair{"a", a}}) {
        auto* across = new QHBoxLayout;
        auto* label = new QLabel(name);
        label->setFixedWidth(46);
        across->addWidget(label);
        across->addWidget(input, input == a ? 0 : 1);
        if (input == a) across->addStretch();
        page->layout->addLayout(across);
    }
    operations(page, {{"sum", "P + Q", "somar"}, {"dif", "P − Q", "subtrair"}, {"mul", "P × Q", "multiplicar"},
                      {"div", "P ÷ Q", "dividir: quociente e resto"}, {"roots", "Raízes e fatores", "raízes e fatorização"},
                      {"val", "P(a)", "valor no ponto a (Ruffini)"}, {"der", "P′(x)", "derivada"}},
               7, [page = page.get(), p, q, a](const std::string& op) {
                   return ml::polynomialTool(op, p->text().toStdString(), q->text().toStdString(), a->text().toStdString(), page->texts->lang());
               });
    return page->scroll;
}

QWidget* makeMatrices(const Content& content) {
    auto page = std::make_shared<Page>(content, "Escolhe o tamanho, preenche as matrizes (aceitam frações como 1/2) e toca na operação.");
    auto* ar = page->size("ar", 1, 3);
    auto* ac = page->size("ac", 1, 3);
    auto* br = page->size("br", 1, 3);
    auto* bc = page->size("bc", 1, 3);
    auto* k = page->field("mk", "2", 70);
    page->layout->addLayout(line({new QLabel(page->tr("Linhas de A")), ar, new QLabel(page->tr("Colunas de A")), ac}));
    page->layout->addLayout(line({new QLabel(page->tr("Linhas de B")), br, new QLabel(page->tr("Colunas de B")), bc, new QLabel("k"), k}));
    auto A = std::make_shared<Grid>(*page, "A", "A", std::vector<std::vector<const char*>>{{"2", "1", "-1"}, {"-3", "-1", "2"}, {"-2", "1", "2"}});
    auto B = std::make_shared<Grid>(*page, "B", "B", std::vector<std::vector<const char*>>{});
    auto b = std::make_shared<Grid>(*page, "b", "b", std::vector<std::vector<const char*>>{{"8"}, {"-11"}, {"-3"}});
    page->layout->addLayout(line({A->box, B->box, b->box}));
    const auto resize = [=] {
        A->resize(ar->currentData().toInt(), ac->currentData().toInt());
        B->resize(br->currentData().toInt(), bc->currentData().toInt());
        b->resize(ar->currentData().toInt(), 1);
    };
    for (QComboBox* combo : {ar, ac, br, bc}) QObject::connect(combo, &QComboBox::currentIndexChanged, page->sheet, resize);
    resize();
    auto* hint = new QLabel(page->tr("b é a coluna dos termos independentes do sistema A·x = b."));
    hint->setWordWrap(true);
    page->layout->addWidget(hint);
    operations(page, {{"sum", "A + B", "somar"}, {"dif", "A − B", "subtrair"}, {"mul", "A × B", "multiplicar"},
                      {"k", "k·A", "multiplicar por um número"}, {"t", "Aᵀ", "transposta"}, {"det", "det A", "determinante"},
                      {"inv", "A⁻¹", "matriz inversa"}, {"rank", "car A", "característica (posto)"}, {"sys", "A·x = b", "resolver o sistema"}},
               5, [page = page.get(), A, B, b, k](const std::string& op) {
                   std::vector<std::string> column;
                   for (const auto& row : b->values()) column.push_back(row[0]);
                   return ml::matrixTool(op, A->values(), B->values(), column, k->text().toStdString(), page->texts->lang());
               });
    return page->scroll;
}

QWidget* makeVectors(const Content& content) {
    auto page = std::make_shared<Page>(content, "Escreve as componentes dos vetores u e v e toca na operação.");
    auto* n = page->size("n", 2, 2);
    auto* k = page->field("vk", "2", 70);
    page->layout->addLayout(line({new QLabel(page->tr("Dimensão")), n, new QLabel("k"), k}));
    auto u = std::make_shared<Grid>(*page, "u", "u", std::vector<std::vector<const char*>>{{"3", "1"}});
    auto v = std::make_shared<Grid>(*page, "v", "v", std::vector<std::vector<const char*>>{{"1", "2"}});
    page->layout->addLayout(line({u->box, v->box}));
    const auto resize = [=] {
        u->resize(1, n->currentData().toInt());
        v->resize(1, n->currentData().toInt());
    };
    QObject::connect(n, &QComboBox::currentIndexChanged, page->sheet, resize);
    resize();
    operations(page, {{"sum", "u + v", "somar"}, {"dif", "u − v", "subtrair"}, {"k", "k·u", "multiplicar por um número"},
                      {"dot", "u · v", "produto escalar"}, {"cross", "u × v", "produto vetorial (dimensão 3)"},
                      {"norm", "‖u‖", "norma (comprimento)"}, {"ang", "∠(u, v)", "ângulo entre os vetores"}, {"proj", "proj", "projeção de u sobre v"}},
               4, [page = page.get(), u, v, k](const std::string& op) {
                   return ml::vectorTool(op, u->values()[0], v->values()[0], k->text().toStdString(), page->texts->lang());
               });
    return page->scroll;
}

}  // namespace app
