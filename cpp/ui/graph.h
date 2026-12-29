#pragma once
#include <QWidget>
#include <optional>

#include "ml/expr.h"

namespace app {

/// Gráfico de uma função de x, em papel quadriculado, de -10 a 10.
class Graph : public QWidget {
public:
    explicit Graph(QWidget* parent = nullptr);
    void plot(const ml::Expression& function, const ml::Variables& parameters);

protected:
    void paintEvent(QPaintEvent*) override;

private:
    std::optional<ml::Expression> function_;
    ml::Variables parameters_;
};

}  // namespace app
