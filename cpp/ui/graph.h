#pragma once
#include <QVariantAnimation>
#include <QWidget>
#include <functional>
#include <optional>

#include "ml/expr.h"
#include "ml/inverse.h"
#include "ml/lang.h"
#include "ml/quiz.h"

namespace app {

/// Gráfico de uma função de x, em papel quadriculado. Arrasta-se e amplia-se com a roda
/// ou os dois dedos; da primeira vez é traçado a lápis.
class Graph : public QWidget {
public:
    explicit Graph(QWidget* parent = nullptr);
    void plot(const ml::Expression& function, const ml::Variables& parameters);
    /// Gráfico de uma pergunta ou resolução: várias curvas e pontos, sem marcas que respondam.
    void draw(const ml::Sketch& sketch);
    /// Marca o vértice, com tracejados até aos dois eixos.
    void setVertex(std::optional<QPointF> vertex);
    /// Reflete a primeira curva na reta y = x (verde; `colour` segue a ordem das curvas).
    void setInverse(ml::Branch mode, int colour = 2);
    /// Uma frase sobre a inversa (constante, ou só um ramo); vazia se não houver nada a dizer.
    QString inverseNote(const ml::Lang& lang) const;
    std::function<void()> changed;  // o gráfico passou a mostrar outra função

protected:
    void paintEvent(QPaintEvent*) override;
    void showEvent(QShowEvent*) override;
    void wheelEvent(QWheelEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void mouseDoubleClickEvent(QMouseEvent*) override;
    void leaveEvent(QEvent*) override;
    bool event(QEvent*) override;

private:
    double unit() const { return std::min(width(), height()) / (2 * span_); }  // píxeis por unidade em x
    double unitY() const { return unit() * ratio_; }
    QPointF screen(double x, double y) const;
    double value(double x) const;
    void zoom(double factor);
    void findBranch();
    void paintInverse(QPainter& p, double x0, double x1, double y0, double y1);

    ml::Sketch sketch_;
    bool marks_ = true;      // assinala os pontos nos eixos e lê o valor debaixo do rato
    std::optional<QPointF> vertex_;
    double span_ = 6, home_ = 6;  // metade da altura visível (agora e ao repor)
    double ratio_ = 1;       // escala de y em relação à de x
    QPointF start_{0, 0};   // vista a que o duplo clique volta
    QPointF centre_{0, 0};   // ponto do plano que está no meio
    QPoint drag_;
    std::optional<double> read_;  // x debaixo do rato
    QVariantAnimation pencil_;
    double progress_ = 1;
    bool traced_ = false;
    ml::Branch inverse_ = ml::Branch::None;
    int inverseColour_ = 2;
    std::optional<std::pair<double, double>> branch_;
};

/// A caixa que liga e desliga a inversa, por baixo do gráfico; nullptr se o tema não a mostra.
QWidget* inverseSwitch(Graph* graph, const std::string& topic, const ml::Lang& lang);

}  // namespace app
