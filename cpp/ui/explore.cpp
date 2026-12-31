#include "explore.h"

#include <QHeaderView>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSlider>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <array>
#include <cmath>
#include <map>
#include <memory>
#include <random>

#include "graph.h"
#include "mathtext.h"
#include "ml/boolean.h"
#include "ml/expr.h"
#include "ml/lab.h"

namespace app {
namespace {

QWidget* functionExplorer(const Function& function, const std::string& topic, const ml::Lang& lang) {
    const bool parabola = topic == "grau2";
    // com o gráfico à altura da versão Swift, a folha desliza quando a janela é baixa
    auto* scroll = new QScrollArea;
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->viewport()->setAutoFillBackground(false);
    auto* page = new QWidget;
    scroll->setWidget(page);
    page->setAutoFillBackground(false);
    auto* layout = new QVBoxLayout(page);
    auto* formula = new QLabel("y = " + QString(function.expression).replace("^2", "²").replace("^3", "³").remove('*'));
    formula->setObjectName("note");
    auto* intro = new QLabel(QString::fromStdString(lang.L(
        "Varia os parâmetros e analisa o efeito no gráfico. O gráfico pode ser arrastado e ampliado; o cursor indica as coordenadas.",
        "Change the parameters and study the effect on the graph. The graph can be dragged and zoomed; the cursor shows the coordinates.",
        "Varía los parámetros y analiza el efecto en la gráfica. La gráfica se puede arrastrar y ampliar; el cursor indica las coordenadas.")));
    intro->setWordWrap(true);
    layout->addWidget(intro);
    // os três casos do discriminante, como na versão Swift
    auto* cases = new QHBoxLayout;
    std::vector<QPushButton*> presets;
    if (parabola) {
        cases->addWidget(new QLabel(QString::fromStdString(lang.L("Experimenta:", "Try:", "Prueba:"))));
        for (const std::string& text : {lang.L("Δ > 0 (dois zeros)", "Δ > 0 (two zeros)", "Δ > 0 (dos ceros)"),
                                        lang.L("Δ = 0 (um zero)", "Δ = 0 (one zero)", "Δ = 0 (un cero)"),
                                        lang.L("Δ < 0 (nenhum zero real)", "Δ < 0 (no real zeros)", "Δ < 0 (ningún cero real)")}) {
            presets.push_back(new QPushButton(QString::fromStdString(text)));
            presets.back()->setCursor(Qt::PointingHandCursor);
            cases->addWidget(presets.back());
        }
        cases->addStretch();
        layout->addLayout(cases);
    }
    auto* graph = new Graph;
    graph->offerDetails();
    layout->addWidget(formula);
    auto* controls = new QGridLayout;
    controls->setHorizontalSpacing(18);
    layout->addLayout(controls);
    graph->setMinimumHeight(380);  // a altura do gráfico da versão Swift
    layout->addWidget(graph, 1);
    // no logaritmo a inversa (a exponencial, a azul) faz parte da matéria e está sempre à vista
    if (topic == "logaritmo") graph->setInverse(ml::Branch::Last, 1);
    else if (QWidget* toggle = inverseSwitch(graph, topic, lang)) layout->addWidget(toggle);

    const auto expression = ml::Expression::parse(function.expression.toStdString());
    auto values = std::make_shared<ml::Variables>();
    const auto draw = [=] {
        graph->plot(expression, *values);
        if (!parabola) return;
        const double a = (*values)["a"], b = (*values)["b"], c = (*values)["c"];
        // a fórmula com os valores de agora
        QString terms;
        const std::pair<double, const char*> parts[] = {{a, "x^2"}, {b, "x"}, {c, ""}};
        for (const auto& [k, x] : parts) {
            if (k == 0) continue;
            const QString size = std::fabs(k) == 1 && *x ? QString() : QString::number(std::fabs(k));
            terms += terms.isEmpty() ? (k < 0 ? "-" : "") : (k < 0 ? " - " : " + ");
            terms += size + x;
        }
        formula->setPixmap(MathText::picture("$f(x)=" + (terms.isEmpty() ? QString("0") : terms) + "$", 660));
        std::optional<QPointF> vertex;
        if (a != 0) vertex = QPointF(-b / (2 * a), c - b * b / (4 * a));
        graph->setVertex(vertex);
    };
    std::map<std::string, std::pair<QSlider*, Parameter>> sliders;
    int index = 0;
    for (const Parameter& p : function.params) {
        (*values)[p.name.toStdString()] = p.value;
        auto* label = new QLabel;
        auto* slider = new QSlider(Qt::Horizontal);
        slider->setRange(0, static_cast<int>(std::lround((p.max - p.min) / p.step)));
        slider->setValue(static_cast<int>(std::lround((p.value - p.min) / p.step)));
        auto* amount = new QLabel;
        label->setText(p.name);
        const auto show = [=] { amount->setText(QString::number((*values)[p.name.toStdString()])); };
        QObject::connect(slider, &QSlider::valueChanged, page, [=](int step) {
            (*values)[p.name.toStdString()] = p.min + step * p.step;
            show();
            draw();
        });
        show();
        const int at = index++;
        sliders.emplace(p.name.toStdString(), std::pair{slider, p});
        auto* head = new QHBoxLayout;
        head->addWidget(label);
        head->addStretch();
        head->addWidget(amount);
        controls->addLayout(head, (at / 3) * 2, at % 3);
        controls->addWidget(slider, (at / 3) * 2 + 1, at % 3);
    }
    for (std::size_t i = 0; i < presets.size(); ++i) {
        const double chosen[3][3] = {{1, -2, -3}, {1, -4, 4}, {1, -2, 5}};
        const std::array<double, 3> v{chosen[i][0], chosen[i][1], chosen[i][2]};
        QObject::connect(presets[i], &QPushButton::clicked, page, [sliders, v] {
            const char* names[] = {"a", "b", "c"};
            for (int k = 0; k < 3; ++k)
                if (const auto it = sliders.find(names[k]); it != sliders.end()) {
                    const auto& [slider, p] = it->second;
                    slider->setValue(static_cast<int>(std::lround((v[k] - p.min) / p.step)));
                }
        });
    }
    draw();
    return scroll;
}

QWidget* truthTableExplorer(const Content& content) {
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    auto* input = new QLineEdit("(A ∨ B) ∧ ¬C");
    auto* table = new QTableWidget;
    auto* result = new QLabel;
    result->setObjectName("note");
    result->setWordWrap(true);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->verticalHeader()->hide();
    layout->addWidget(new QLabel(content.text("expression")));
    layout->addWidget(input);
    layout->addWidget(table, 1);
    layout->addWidget(result);

    // os textos são copiados agora: o objeto Content muda quando se troca de idioma
    const QString bad = content.text("badExpression"), minimal = content.text("minimal");
    const QStringList kinds{content.text("contradiction"), content.text("contingency"), content.text("tautology")};
    const auto update = [=] {
        try {
            const auto e = ml::BoolExpression::parse(input->text().toStdString());
            const auto values = e.truthTable();
            const int n = static_cast<int>(e.variables().size());
            table->setRowCount(static_cast<int>(values.size()));
            table->setColumnCount(n + 1);
            QStringList headers;
            for (char v : e.variables()) headers << QString(QChar(v));
            table->setHorizontalHeaderLabels(headers << "F");
            std::vector<int> ones;
            for (int row = 0; row < static_cast<int>(values.size()); ++row) {
                if (values[row]) ones.push_back(row);
                for (int column = 0; column <= n; ++column) {
                    const bool bit = column == n ? values[row] : (row >> (n - 1 - column)) & 1;
                    auto* item = new QTableWidgetItem(bit ? "1" : "0");
                    item->setTextAlignment(Qt::AlignCenter);
                    table->setItem(row, column, item);
                }
            }
            const int kind = ones.empty() ? 0 : ones.size() == values.size() ? 2 : 1;
            result->setText(QString("%1. %2: %3").arg(kinds[kind], minimal,
                                                      QString::fromStdString(ml::minimise(e.variables(), ones))));
        } catch (const std::exception&) {
            table->setRowCount(0);
            result->setText(bad);
        }
    };
    QObject::connect(input, &QLineEdit::textChanged, page, update);
    update();
    return page;
}

/// Um laboratório do core: os controlos ficam, o resto redesenha-se a cada mudança.
struct LabPage {
    std::string topic;
    const Content* texts;
    ml::LabValues values;
    std::mt19937 random{std::random_device{}()};
    QLabel* head = new QLabel;
    QLabel* facts = new QLabel;
    QLabel* foot = new QLabel;
    QVBoxLayout* graphs = new QVBoxLayout;
    std::vector<Graph*> drawn;
    std::map<std::string, QPushButton*> buttons;

    void refresh() {
        const ml::LabView view = ml::labView(topic, values, texts->lang());
        show(head, QString::fromStdString(view.head));
        for (std::size_t i = 0; i < std::max(drawn.size(), view.graphs.size()); ++i) {
            if (i == drawn.size()) {
                auto* graph = new Graph;
                graph->offerDetails();
                graph->setFixedSize(660, 400);
                graphs->addWidget(graph);
                drawn.push_back(graph);
            }
            drawn[i]->setVisible(i < view.graphs.size());
            if (i < view.graphs.size()) drawn[i]->draw(view.graphs[i]);
        }
        // muitas propriedades curtas (os registos) vão deitadas; as outras, uma por linha
        QString names, values, table;
        for (const auto& [name, value] : view.facts) {
            const QString key = QString::fromStdString(name), content = QString::fromStdString(value);
            names += "<td align=\"center\">" + key + "</td>";
            values += "<td align=\"center\">" + content + "</td>";
            table += "<tr><td>" + key + ":&nbsp;&nbsp;</td><td>" + content + "</td></tr>";
        }
        if (view.facts.size() > 5) table = "<tr>" + names + "</tr><tr>" + values + "</tr>";
        // com atributos, para o MathText não lhe pôr as molduras das tabelas de matéria
        show(facts, table.isEmpty() ? table : "<table cellpadding=\"5\">" + table + "</table>");
        show(foot, QString::fromStdString(view.foot));
        for (const auto& [id, caption] : view.captions)
            if (const auto it = buttons.find(id); it != buttons.end()) {
                it->second->setText(QString::fromStdString(caption));
                it->second->setChecked(caption == "1");
            }
    }
    static void show(QLabel* label, const QString& html) {
        label->setVisible(!html.isEmpty());
        if (!html.isEmpty()) label->setPixmap(MathText::picture(html, 660));
    }
};

QWidget* labExplorer(const Content& content, const std::string& topic, const ml::LabSpec& spec) {
    auto* scroll = new QScrollArea;
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->viewport()->setAutoFillBackground(false);
    auto* page = new QWidget;
    scroll->setWidget(page);
    page->setAutoFillBackground(false);
    auto* layout = new QVBoxLayout(page);
    layout->setSpacing(10);
    auto lab = std::make_shared<LabPage>();
    lab->topic = topic;
    lab->texts = &content;
    lab->values = ml::labStart(spec);
    // o estado vive enquanto a página viver
    QObject::connect(page, &QObject::destroyed, [lab] {});
    LabPage* state = lab.get();

    if (!spec.intro.empty()) {
        auto* intro = new QLabel(QString::fromStdString(spec.intro));
        intro->setWordWrap(true);
        intro->setObjectName("note");
        layout->addWidget(intro);
    }
    layout->addWidget(state->head, 0, Qt::AlignLeft);
    for (const ml::Control& control : spec.controls) {
        const std::string key = control.key;
        const QString name = QString::fromStdString(control.label);
        if (control.kind == ml::Control::Kind::Slider) {
            auto* label = new QLabel;
            auto* slider = new QSlider(Qt::Horizontal);
            slider->setRange(0, static_cast<int>(std::lround((control.max - control.min) / control.step)));
            slider->setValue(static_cast<int>(std::lround((control.value - control.min) / control.step)));
            slider->setFixedWidth(520);
            const auto show = [=] { label->setText(QString("%1: %2").arg(name, QString::fromStdString(state->texts->lang().fmt(state->values.numbers[key])))); };
            QObject::connect(slider, &QSlider::valueChanged, page, [=, min = control.min, step = control.step](int at) {
                // arredonda para não mostrar 0,30000000000000004
                state->values.numbers[key] = std::round((min + at * step) * 1000) / 1000;
                show();
                state->refresh();
            });
            show();
            layout->addWidget(label);
            auto* across = new QHBoxLayout;
            across->addWidget(slider);
            if (control.animate) {
                auto* play = new QPushButton("▶");
                play->setCheckable(true);
                auto* timer = new QTimer(page);
                QObject::connect(timer, &QTimer::timeout, page, [slider] { slider->setValue((slider->value() + 3) % (slider->maximum() + 1)); });
                QObject::connect(play, &QPushButton::toggled, page, [=](bool on) {
                    play->setText(on ? "⏸" : "▶");
                    on ? timer->start(60) : timer->stop();
                });
                across->addWidget(play);
            }
            across->addStretch();
            layout->addLayout(across);
        } else if (control.kind == ml::Control::Kind::Text) {
            auto* input = new QLineEdit(QString::fromStdString(control.text));
            input->setObjectName("expression");
            QObject::connect(input, &QLineEdit::textChanged, page, [=](const QString& typed) {
                state->values.texts[key] = typed.toStdString();
                state->refresh();
            });
            layout->addWidget(new QLabel(name));
            layout->addWidget(input);
        } else if (control.kind == ml::Control::Kind::Code) {
            auto* input = new QPlainTextEdit(QString::fromStdString(control.text));
            QFont mono("DejaVu Sans Mono");
            mono.setStyleHint(QFont::Monospace);
            mono.setPixelSize(14);
            input->setFont(mono);
            input->setStyleSheet("font-family: 'DejaVu Sans Mono', 'Menlo', monospace; font-size: 14px;");
            input->setFixedHeight(190);
            QObject::connect(input, &QPlainTextEdit::textChanged, page, [=] {
                state->values.texts[key] = input->toPlainText().toStdString();
                state->values.numbers["steps"] = 0;  // programa novo: começa do início
                state->refresh();
            });
            layout->addWidget(input);
        } else {
            auto* grid = new QGridLayout;
            grid->setSpacing(6);
            const int columns = control.columns > 0 ? control.columns : static_cast<int>(control.buttons.size());
            for (int i = 0; i < static_cast<int>(control.buttons.size()); ++i) {
                const ml::Button& b = control.buttons[static_cast<std::size_t>(i)];
                QWidget* widget;
                if (b.id.empty()) {
                    auto* label = new QLabel(QString::fromStdString(b.label));
                    label->setAlignment(Qt::AlignCenter);
                    widget = label;
                } else {
                    auto* button = new QPushButton(QString::fromStdString(b.label));
                    button->setCursor(Qt::PointingHandCursor);
                    button->setMinimumWidth(56);
                    button->setCheckable(key == "map");
                    QObject::connect(button, &QPushButton::clicked, page, [state, id = b.id] {
                        ml::labPress(state->topic, id, state->values, state->random);
                        state->refresh();
                    });
                    state->buttons[b.id] = button;
                    widget = button;
                }
                grid->addWidget(widget, i / columns, i % columns);
            }
            grid->setColumnStretch(columns, 1);
            layout->addLayout(grid);
        }
    }
    layout->addLayout(state->graphs);
    // nos programas, o código com a linha atual vem antes dos registos e variáveis
    const bool code = topic == "assembly" || topic == "linguagemc" || topic == "cpp";
    layout->addWidget(code ? state->foot : state->facts, 0, Qt::AlignLeft);
    layout->addWidget(code ? state->facts : state->foot, 0, Qt::AlignLeft);
    layout->addStretch();
    state->refresh();
    return scroll;
}

}  // namespace

QWidget* makeExplore(const Content& content, const QString& topic) {
    if (const Function* function = content.function(topic)) return functionExplorer(*function, topic.toStdString(), content.lang());
    if (topic == "booleana") return truthTableExplorer(content);
    if (const auto spec = ml::labSpec(topic.toStdString(), content.lang())) return labExplorer(content, topic.toStdString(), *spec);
    auto* label = new QLabel(content.text("noExplore"));
    label->setAlignment(Qt::AlignCenter);
    label->setWordWrap(true);
    return label;
}

}  // namespace app
