// As animações do caderno: o texto que o lápis vai escrevendo e a página que se vira.
#pragma once
#include <QLabel>
#include <QList>
#include <functional>
#include <vector>

class QPainter;

namespace app {

/// Quanto o lápis demora em relação ao normal (escolhe-se no cabeçalho).
double pencilSlow();
void setPencilSpeed(int choice);  // 0 devagar, 1 normal, 2 rápido

/// O lápis, com a ponta em `tip`.
void drawPencil(QPainter& p, QPointF tip);

/// Um rótulo com fórmulas já desenhadas que pode aparecer escrito, linha a linha.
class Written : public QLabel {
public:
    explicit Written(const QPixmap& ink, QWidget* parent = nullptr);
    void setProgress(double progress);  // 0 nada, 1 tudo
    double length() const;              // píxeis que o lápis percorre
    std::function<void()> clicked;      // um toque salta a animação

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent*) override;

private:
    struct Line {
        int top, bottom;
    };
    QPixmap ink_;
    std::vector<Line> lines_;
    double progress_ = 1;
};

/// Escreve os rótulos um a seguir ao outro. `starting` é chamado quando chega a vez de cada um.
void writeInOrder(QObject* owner, const QList<Written*>& labels, std::function<void(Written*)> starting = {});

/// Tira uma fotografia da folha como está; chamar `turnPage` depois de a mudar.
void turnPage(QWidget* sheet, const QPixmap& before);

}  // namespace app
