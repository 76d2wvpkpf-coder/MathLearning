#pragma once
#include <QWidget>

namespace app {

/// A folha do caderno: quadrícula, margem vermelha e argolas. Os filhos são transparentes.
class Sheet : public QWidget {
public:
    explicit Sheet(QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent*) override;
};

}  // namespace app
