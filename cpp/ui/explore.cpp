#include "explore.h"

#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QSlider>
#include <QTableWidget>
#include <QVBoxLayout>
#include <cmath>
#include <memory>

#include "graph.h"
#include "ml/boolean.h"
#include "ml/expr.h"

namespace app {
namespace {

QWidget* functionExplorer(const Function& function, bool parabola) {
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    auto* formula = new QLabel("y = " + QString(function.expression).replace("^2", "²").replace("^3", "³").remove('*'));
    formula->setObjectName("note");
    auto* graph = new Graph;
    layout->addWidget(formula);
    layout->addWidget(graph, 1);

    const auto expression = ml::Expression::parse(function.expression.toStdString());
    auto values = std::make_shared<ml::Variables>();
    const auto draw = [=] {
        graph->plot(expression, *values);
        if (!parabola) return;
        const double a = (*values)["a"], b = (*values)["b"], c = (*values)["c"];
        std::optional<QPointF> vertex;
        if (a != 0) vertex = QPointF(-b / (2 * a), c - b * b / (4 * a));
        graph->setVertex(vertex);
    };
    for (const Parameter& p : function.params) {
        (*values)[p.name.toStdString()] = p.value;
        auto* label = new QLabel;
        auto* slider = new QSlider(Qt::Horizontal);
        slider->setRange(0, static_cast<int>(std::lround((p.max - p.min) / p.step)));
        slider->setValue(static_cast<int>(std::lround((p.value - p.min) / p.step)));
        const auto show = [=] { label->setText(QString("%1 = %2").arg(p.name).arg((*values)[p.name.toStdString()])); };
        QObject::connect(slider, &QSlider::valueChanged, page, [=](int step) {
            (*values)[p.name.toStdString()] = p.min + step * p.step;
            show();
            draw();
        });
        show();
        layout->addWidget(label);
        layout->addWidget(slider);
    }
    draw();
    return page;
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

}  // namespace

QWidget* makeExplore(const Content& content, const QString& topic) {
    if (const Function* function = content.function(topic)) return functionExplorer(*function, topic == "grau2");
    if (topic == "booleana") return truthTableExplorer(content);
    auto* label = new QLabel(content.text("noExplore"));
    label->setAlignment(Qt::AlignCenter);
    label->setWordWrap(true);
    return label;
}

}  // namespace app
