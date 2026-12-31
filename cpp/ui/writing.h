// As animações do caderno: o texto que o lápis vai escrevendo e a página que se vira.
#pragma once
#include <QLabel>
#include <QList>
#include <QPointer>
#include <functional>
#include <vector>

class QPainter;
class QScrollArea;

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
    ~Written() override;
    std::function<void()> clicked;      // um toque salta a animação

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void hideEvent(QHideEvent*) override;

private:
    struct Line {
        int top, bottom, left, right;
    };
    double inked() const;
    double inkTop() const;
    std::size_t lineAt(double progress, double& x) const;
    QPointer<QWidget> nib_;           // o lápis, enquanto escreve
    QPixmap ink_, plain_;          // com e sem o marca-texto
    std::vector<QRect> marks_;      // o que leva marca-texto, em píxeis do ecrã
    double writingShare() const;    // a parte da animação que é escrita; o resto é sublinhar
    std::vector<Line> lines_;
    double progress_ = 1;
};

/// Escreve os rótulos um a seguir ao outro. `starting` é chamado quando chega a vez de cada um.
void writeInOrder(QObject* owner, const QList<Written*>& labels, std::function<void(Written*)> starting = {});

/// A folha (ou só a zona `region`) é escrita a lápis, linha a linha, pela ordem de leitura.
/// Um clique, uma tecla ou a roda mostram tudo. Começa passados `delay` milissegundos.
void writePage(QWidget* sheet, QWidget* region, int delay);
/// Corre `then` quando a página acabar de ser escrita (ou já, se não houver nada a escrever).
void whenPageWritten(QObject* context, std::function<void()> then);

/// A borracha passa em ziguezague e o que está em `target` desaparece atrás dela; depois chama `done`.
void erase(QScrollArea* page, const QList<QWidget*>& targets, std::function<void()> done);

/// Animações: 0 automáticas, 1 todas, 2 leves (sem folha a enrolar nem página escrita a lápis).
int motionMode();
void setMotion(int mode);
/// Se esta animação ("folha" ou "lapis") deve sair neste aparelho.
bool lighten(const char* what);
/// Os milissegundos entre os fotogramas dela. Em «automáticas», duas vezes seguidas aos
/// solavancos desligam-na.
void judgeMotion(const char* what, const std::vector<double>& gaps);

/// Tira uma fotografia da folha como está; chamar `turnPage` depois de a mudar.
void turnPage(QWidget* sheet, const QPixmap& before);

}  // namespace app
