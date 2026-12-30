#include "details.h"

#include <QApplication>
#include <QButtonGroup>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QPointer>
#include <QPushButton>
#include <QScrollArea>
#include <QSlider>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

#include "graph.h"
#include "ml/analysis.h"
#include "theme.h"

namespace app {
namespace {

class Details : public QWidget {
public:
    Details(Graph* source, const ml::Lang& lang) : QWidget(source->window()), source_(source), lang_(lang) {
        setAttribute(Qt::WA_DeleteOnClose);
        setFocusPolicy(Qt::StrongFocus);
        parentWidget()->installEventFilter(this);
        qApp->installEventFilter(this);
        connect(source, &QObject::destroyed, this, [this] { close(); });

        auto* title = new QLabel(L("Detalhes do gráfico", "Graph details", "Detalles del gráfico"));
        title->setObjectName("lesson");
        title->setStyleSheet(QString("font-size: 24px; color: %1;").arg(theme().coral.name()));
        auto* shut = new QPushButton("✕ " + L("Fechar", "Close", "Cerrar"));
        connect(shut, &QPushButton::clicked, this, [this] { close(); });
        auto* top = new QHBoxLayout;
        top->addWidget(title);
        top->addStretch();
        top->addWidget(shut);

        graph_ = new Graph;
        auto* side = new QWidget;
        rows_ = new QVBoxLayout(side);
        rows_->setContentsMargins(0, 0, 8, 0);
        auto* scroll = new QScrollArea;
        scroll->setWidget(side);
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        scroll->setFixedWidth(370);

        auto* body = new QHBoxLayout;
        body->addWidget(graph_, 1);
        body->addWidget(scroll);
        auto* all = new QVBoxLayout(this);
        all->setContentsMargins(16, 12, 12, 12);
        all->addLayout(top);
        all->addLayout(body, 1);

        settle_.setSingleShot(true);
        settle_.setInterval(160);
        connect(&settle_, &QTimer::timeout, this, [this] { refresh(); });
    }

    void open() {
        setGeometry(parentWidget()->rect());
        show();
        raise();
        setFocus();
        // só depois de o gráfico ter tamanho é que se sabe que vista lhe dar
        QTimer::singleShot(0, this, [this] {
            if (!source_) return;
            graph_->mirror(*source_);
            build();
            graph_->viewChanged = [this] { settle_.start(); };
            refresh();
        });
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.fillRect(rect(), theme().paper);
    }
    bool eventFilter(QObject* object, QEvent* event) override {
        if (object == parentWidget() && event->type() == QEvent::Resize) setGeometry(parentWidget()->rect());
        if (event->type() == QEvent::KeyPress && static_cast<QKeyEvent*>(event)->key() == Qt::Key_Escape && isVisible()) {
            close();
            return true;
        }
        return false;
    }
    // o que está por baixo não recebe nada
    void mousePressEvent(QMouseEvent*) override {}
    void wheelEvent(QWheelEvent* event) override { event->accept(); }

private:
    QString L(const char* pt, const char* en, const char* es) const { return QString::fromStdString(lang_.L(pt, en, es)); }
    QString num(double v) const { return QString::fromStdString(lang_.fmt(v, 3)); }

    QFrame* card() {
        auto* frame = new QFrame;
        frame->setObjectName("fact");
        frame->setStyleSheet(QString("QFrame#fact { border: 2px solid %1; border-radius: 10px; background: %2; }").arg(theme().line.name(), theme().card.name()));
        auto* layout = new QVBoxLayout(frame);
        layout->setContentsMargins(10, 6, 10, 8);
        layout->setSpacing(3);
        rows_->addWidget(frame);
        return frame;
    }
    static QLabel* text(QFrame* frame, const QString& content = {}, const QString& style = {}) {
        auto* label = new QLabel(content);
        label->setTextFormat(Qt::PlainText);
        label->setWordWrap(true);
        label->setTextInteractionFlags(Qt::TextSelectableByMouse);
        if (!style.isEmpty()) label->setStyleSheet(style);
        frame->layout()->addWidget(label);
        return label;
    }

    void build() {
        const auto& functions = graph_->sketch().functions;
        if (functions.empty()) {
            text(card(), L("Arrasta para mover, Ctrl ou ⌘ com a roda para ampliar e faz duplo clique num ponto destacado para ver as coordenadas.",
                           "Drag to move, Ctrl or ⌘ with the wheel to zoom, and double click a highlighted point to see its coordinates.",
                           "Arrastra para mover, Ctrl o ⌘ con la rueda para ampliar y haz doble clic en un punto destacado para ver sus coordenadas."));
            rows_->addStretch();
            return;
        }
        const QString muted = QString("color: %1;").arg(theme().muted.name());
        if (functions.size() > 1) {
            auto* bar = new QHBoxLayout;
            auto* group = new QButtonGroup(this);
            for (int k = 0; k < std::min<int>(4, static_cast<int>(functions.size())); ++k) {
                auto* b = new QPushButton(QString("f%1(x)").arg(k + 1));
                b->setCheckable(true);
                b->setChecked(k == 0);
                b->setStyleSheet("QPushButton:checked { background: #ffe45c; color: #20305c; }");
                group->addButton(b, k);
                bar->addWidget(b);
            }
            bar->addStretch();
            rows_->addLayout(bar);
            connect(group, &QButtonGroup::idClicked, this, [this](int k) {
                chosen_ = k;
                refresh();
            });
        }
        QFrame* moving = card();
        text(moving, L("Um ponto a percorrer a curva", "A point moving along the curve", "Un punto que recorre la curva"), "font-size: 19px;");
        slider_ = new QSlider(Qt::Horizontal);
        slider_->setRange(0, 1000);
        slider_->setValue(500);
        moving->layout()->addWidget(slider_);
        value_ = text(moving, {}, QString("color: %1;").arg(theme().green.name()));
        reading_ = text(moving);
        connect(slider_, &QSlider::valueChanged, this, [this] { point(); });

        const std::pair<const char*, QString> names[] = {
            {"domain", L("Domínio (no que se vê)", "Domain (in view)", "Dominio (en lo visible)")},
            {"range", L("Imagem (no que se vê)", "Range (in view)", "Imagen (en lo visible)")},
            {"zeros", L("Zeros", "Zeros", "Ceros")},
            {"cross", L("Corta o eixo Oy em", "Crosses the y-axis at", "Corta el eje Oy en")},
            {"maxima", L("Máximos locais", "Local maxima", "Máximos locales")},
            {"minima", L("Mínimos locais", "Local minima", "Mínimos locales")},
            {"rising", L("Cresce em", "Increasing on", "Crece en")},
            {"falling", L("Decresce em", "Decreasing on", "Decrece en")},
            {"flat", L("Constante em", "Constant on", "Constante en")},
            {"positive", L("Positiva em", "Positive on", "Positiva en")},
            {"negative", L("Negativa em", "Negative on", "Negativa en")},
            {"bends", L("Pontos de inflexão", "Inflection points", "Puntos de inflexión")},
            {"asymptotes", L("Assíntotas", "Asymptotes", "Asíntotas")},
            {"symmetry", L("Simetria", "Symmetry", "Simetría")}};
        for (const auto& [key, name] : names) {
            QFrame* frame = card();
            text(frame, name, muted + " font-size: 13px;");
            facts_[key] = text(frame);
        }
        QFrame* values = card();
        text(values, L("Tabela de valores", "Table of values", "Tabla de valores"), "font-size: 19px;");
        auto* grid = new QGridLayout;
        static_cast<QVBoxLayout*>(values->layout())->addLayout(grid);
        for (int row = 0; row < 8; ++row) {
            for (int column = 0; column < 2; ++column) {
                auto* cell = new QLabel(row ? QString() : column ? "f(x)" : "x");
                cell->setObjectName("lesson");  // sem botão de falar em cada célula
                cell->setAlignment(Qt::AlignCenter);
                grid->addWidget(cell, row, column);
                if (row) cells_[row - 1][column] = cell;
            }
        }
        hint_ = text(card(), {}, muted + " font-size: 13px;");
        rows_->addStretch();
    }

    void point() {
        const auto& functions = graph_->sketch().functions;
        if (!slider_ || functions.empty()) return;
        const auto& f = functions[std::min<std::size_t>(chosen_, functions.size() - 1)];
        const auto [a, b] = graph_->range();
        const double grain = (b - a) / 500;
        const double x = std::floor((a + (b - a) * slider_->value() / 1000.0) / grain + .5) * grain;
        const double y = f(x), m = ml::slope(f, x);
        QString line = "x = " + num(x) + "    f(x) = " + num(y);
        if (std::isfinite(m) && std::isfinite(y)) line += "    " + L("declive", "slope", "pendiente") + " = " + num(m);
        value_->setText(line);
        reading_->setText(!std::isfinite(y) ? L("Aqui a função não está definida.", "The function is not defined here.", "Aquí la función no está definida.")
                          : std::fabs(m) < 5e-3 ? L("A reta tangente está deitada: a função nem sobe nem desce neste ponto.", "The tangent line is flat: the function neither rises nor falls here.", "La recta tangente está horizontal: la función ni sube ni baja aquí.")
                          : m > 0 ? L("Declive positivo: aqui, quando x aumenta, f(x) aumenta.", "Positive slope: here, as x increases, f(x) increases.", "Pendiente positiva: aquí, cuando x aumenta, f(x) aumenta.")
                                  : L("Declive negativo: aqui, quando x aumenta, f(x) diminui.", "Negative slope: here, as x increases, f(x) decreases.", "Pendiente negativa: aquí, cuando x aumenta, f(x) disminuye."));
        graph_->setProbe(x, chosen_);
    }

    void refresh() {
        const auto& functions = graph_->sketch().functions;
        if (!slider_ || functions.empty()) return;
        const auto& f = functions[std::min<std::size_t>(chosen_, functions.size() - 1)];
        const auto [a, b] = graph_->range();
        const ml::Analysis r = ml::analyse(f, a, b);
        const auto join = [](const QStringList& items, const QString& empty) {
            if (items.isEmpty()) return empty;
            return items.mid(0, 8).join(",  ") + (items.size() > 8 ? " …" : "");
        };
        // as pontas que pertencem ao domínio escrevem-se fechadas
        const auto interval = [&](double p, double q, bool inDomain) {
            const bool left = p <= a + 1e-9, right = q >= b - 1e-9;
            const auto closed = [&](double x) { return inDomain && std::isfinite(f(x)) && std::fabs(f(x)) < 1e6; };
            return QString(!left && closed(p) ? "[" : "]") + (left ? "…" : num(p)) + "; " + (right ? "…" : num(q)) + (!right && closed(q) ? "]" : "[");
        };
        const auto spans = [&](const ml::Analysis::Pairs& found) {
            QStringList out;
            for (const auto& [p, q] : found) out << interval(p, q, false);
            return out;
        };
        const auto points = [&](const ml::Analysis::Pairs& found) {
            QStringList out;
            for (const auto& [x, y] : found) out << "(" + num(x) + "; " + num(y) + ")";
            return out;
        };
        const QString none = L("nenhum neste intervalo", "none in this interval", "ninguno en este intervalo");
        QStringList domain, zeros, asymptotes;
        for (const auto& piece : r.domain) domain << interval(piece.lo, piece.hi, true);
        for (const double x : r.zeros) zeros << "x = " + num(x);
        for (const double x : r.poles) asymptotes << "x = " + num(x);
        for (const double y : r.horizontal) asymptotes << "y = " + num(y);
        for (const auto& [m, c] : r.oblique) asymptotes << "y = " + num(m) + "x " + (c < 0 ? "−" : "+") + " " + num(std::fabs(c));

        facts_["domain"]->setText(join(domain, "∅"));
        facts_["range"]->setText(r.low <= r.high ? (std::isfinite(r.low) ? "[" + num(r.low) : QString("]−∞")) + "; " + (std::isfinite(r.high) ? num(r.high) + "]" : QString("+∞[")) : "∅");
        facts_["zeros"]->setText(join(zeros, none));
        facts_["cross"]->setText(r.intercept ? "(0; " + num(*r.intercept) + ")" : L("não corta", "it does not", "no lo corta"));
        facts_["maxima"]->setText(join(points(r.maxima), none));
        facts_["minima"]->setText(join(points(r.minima), none));
        facts_["rising"]->setText(join(spans(r.rising), "—"));
        facts_["falling"]->setText(join(spans(r.falling), "—"));
        facts_["flat"]->setText(join(spans(r.flat), "—"));
        facts_["flat"]->parentWidget()->setVisible(!r.flat.empty());
        facts_["positive"]->setText(join(spans(r.positive), "—"));
        facts_["negative"]->setText(join(spans(r.negative), "—"));
        facts_["bends"]->setText(join(points(r.inflections), none));
        facts_["asymptotes"]->setText(join(asymptotes, L("nenhuma", "none", "ninguna")));
        facts_["symmetry"]->setText(r.parity == "even" ? L("par: espelho no eixo Oy", "even: mirrored in the y-axis", "par: espejo en el eje Oy")
                                    : r.parity == "odd" ? L("ímpar: simétrica em relação à origem", "odd: symmetric about the origin", "impar: simétrica respecto al origen")
                                                        : L("nem par nem ímpar", "neither even nor odd", "ni par ni impar"));
        const double raw = (b - a) / 6, power = std::pow(10, std::floor(std::log10(raw))), lead = raw / power;
        const double step = (lead < 1.5 ? 1 : lead < 3.5 ? 2 : lead < 7.5 ? 5 : 10) * power;
        const double first = std::ceil((a + b) / 2 / step - 3) * step;
        for (int i = 0; i < 7; ++i) {
            const double x = first + i * step;
            cells_[i][0]->setText(num(x));
            cells_[i][1]->setText(num(f(x)));
        }
        hint_->setText(L("Os valores são calculados numericamente para x entre %1 e %2. Arrasta ou amplia o gráfico para ver outras zonas.",
                         "Values are computed numerically for x between %1 and %2. Drag or zoom the graph to see other regions.",
                         "Los valores se calculan numéricamente para x entre %1 y %2. Arrastra o amplía el gráfico para ver otras zonas.")
                           .arg(num(a), num(b)));
        point();
    }

    QPointer<Graph> source_;
    const ml::Lang& lang_;
    Graph* graph_ = nullptr;
    QVBoxLayout* rows_ = nullptr;
    QSlider* slider_ = nullptr;
    QLabel *value_ = nullptr, *reading_ = nullptr, *hint_ = nullptr;
    QLabel* cells_[7][2] = {};
    std::map<std::string, QLabel*> facts_;
    int chosen_ = 0;
    QTimer settle_;
};

}  // namespace

void showDetails(Graph* source, const ml::Lang& lang) { (new Details(source, lang))->open(); }

}  // namespace app
