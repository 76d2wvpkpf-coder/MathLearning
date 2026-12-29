#pragma once
#include <QVariantAnimation>
#include <QWidget>
#include <optional>

#include "ml/expr.h"

namespace app {

/// Gráfico de uma função de x, em papel quadriculado. Arrasta-se e amplia-se com a roda
/// ou os dois dedos; da primeira vez é traçado a lápis.
class Graph : public QWidget {
public:
    explicit Graph(QWidget* parent = nullptr);
    void plot(const ml::Expression& function, const ml::Variables& parameters);
    /// Marca o vértice, com tracejados até aos dois eixos.
    void setVertex(std::optional<QPointF> vertex);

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
    double unit() const { return std::min(width(), height()) / (2 * span_); }
    QPointF screen(double x, double y) const;
    double value(double x) const;
    void zoom(double factor);

    std::optional<ml::Expression> function_;
    ml::Variables parameters_;
    std::optional<QPointF> vertex_;
    double span_ = 6;        // metade da altura visível
    QPointF centre_{0, 0};   // ponto do plano que está no meio
    QPoint drag_;
    std::optional<double> read_;  // x debaixo do rato
    QVariantAnimation pencil_;
    double progress_ = 1;
    bool traced_ = false;
};

}  // namespace app
