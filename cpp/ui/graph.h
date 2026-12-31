#pragma once
#include <QElapsedTimer>
#include <QTimer>
#include <QVariantAnimation>
#include <QWidget>
#include <functional>
#include <optional>
#include <vector>

#include "ml/expr.h"
#include "ml/inverse.h"
#include "ml/lang.h"
#include "ml/quiz.h"

class QPushButton;

namespace app {

/// Idioma em que os gráficos descrevem o ponto escolhido (vale para todos).
void setGraphLanguage(const ml::Lang& lang);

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
    /// Nas perguntas o duplo clique só amplia: dizer as coordenadas seria dar a resposta.
    void setQuiet() { quiet_ = true; }
    std::function<void()> changed;  // o gráfico passou a mostrar outra função

    // ---- vista de detalhes (details.cpp) ----
    /// Põe o botão «Detalhes» no canto; nunca nas perguntas.
    void offerDetails();
    /// Mostra o mesmo que `other`, na mesma vista, sem voltar a traçar.
    void mirror(const Graph& other);
    const ml::Sketch& sketch() const { return sketch_; }
    /// Os valores de x nas margens esquerda e direita.
    std::pair<double, double> range() const;
    /// Um ponto sobre uma curva, com a reta tangente.
    void setProbe(std::optional<double> x, int curve = 0);
    std::function<void()> viewChanged;  // arrastou-se ou ampliou-se

protected:
    void paintEvent(QPaintEvent*) override;
    void showEvent(QShowEvent*) override;
    void resizeEvent(QResizeEvent*) override;
    void wheelEvent(QWheelEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void mouseReleaseEvent(QMouseEvent*) override;
    void mouseDoubleClickEvent(QMouseEvent*) override;
    void leaveEvent(QEvent*) override;
    bool event(QEvent*) override;

private:
    struct Spot {
        double x = 0, y = 0;
        bool vertex = false;
        QString label;
    };
    void fly(QPointF centre, double span, int ms);
    void placeButtons();
    std::vector<QPushButton*> zoom_;  // + − ⟲, como na versão Swift
    void stopMoving();
    void unfocus();
    void leaveSpot();  // volta à vista de antes de escolher o ponto
    QPointF plane(QPointF pixel) const;
    void zoomAt(double factor, QPointF pixel);
    void paintFocus(QPainter& p);

    double unit() const { return std::min(width(), height()) / (2 * span_); }  // píxeis por unidade em x
    double unitY() const { return unit() * ratio_; }
    QPointF screen(double x, double y) const;
    double value(double x) const;
    void findBranch();
    void paintInverse(QPainter& p, double x0, double x1, double y0, double y1);

    ml::Sketch sketch_;
    QPushButton* more_ = nullptr;
    std::optional<double> probe_;
    int probeCurve_ = 0;
    std::pair<double, double> seen_{0, 0};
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

    std::vector<Spot> spots_;       // os pontos destacados, onde o duplo clique apanha
    std::optional<Spot> focus_;     // o escolhido
    QPointF beforeCentre_{0, 0};
    double beforeSpan_ = 6;
    QRectF close_;                  // a cruz do cartão
    bool quiet_ = false;
    QVariantAnimation flight_;
    QVariantAnimation pulse_;       // o anel no ponto que está debaixo do rato
    std::optional<QPointF> hot_;    // esse ponto, em coordenadas do gráfico
    QPointF fromCentre_, toCentre_;
    double fromSpan_ = 6, toSpan_ = 6;
    QTimer glide_;                  // o gráfico ainda desliza depois de largado
    QPointF velocity_;              // unidades do plano por milissegundo
    QElapsedTimer moved_;
};

/// A caixa que liga e desliga a inversa, por baixo do gráfico; nullptr se o tema não a mostra.
QWidget* inverseSwitch(Graph* graph, const std::string& topic, const ml::Lang& lang);

}  // namespace app
