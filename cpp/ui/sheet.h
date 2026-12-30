#pragma once
#include <QPixmap>
#include <QRectF>
#include <QWidget>

namespace app {

/// A folha do caderno: quadrícula, margem vermelha e argolas. Os filhos são transparentes.
/// Onde fica o papel dentro da folha; à volta dele estão a capa, o maço de folhas e a sombra.
inline QRectF sheetPage(const QRectF& area) { return area.adjusted(20, 10, -20, -20); }

class Sheet : public QWidget {
public:
    explicit Sheet(QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent*) override;

private:
    QPixmap cache_;
    bool night_ = false;
};

}  // namespace app
