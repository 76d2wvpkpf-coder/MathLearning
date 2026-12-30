#pragma once
#include <QPointer>
#include <QPushButton>
#include <QImage>
#include <QStringList>
#include <QTextBrowser>
#include <QVariantAnimation>

namespace app {

/// Mostra o HTML dos textos, desenhando as fórmulas entre $…$ com o MicroTeX.
class MathText : public QTextBrowser {
public:
    static void initialise(const QString& resources);
    /// Um pedaço de texto com fórmulas já desenhado, para botões e rótulos.
    static QPixmap picture(const QString& html, int width, QStringList* errors = nullptr);
    /// O HTML de onde saiu um desenho de `picture` (vazio se não for um deles), para o poder copiar.
    static QString sourceOf(const QPixmap& picture);
    explicit MathText(QWidget* parent = nullptr);
    /// Junta a `errors` as fórmulas que não se conseguirem desenhar.
    void setContent(const QString& html, QStringList* errors = nullptr);
    /// Volta a desenhar o último texto (mudou a letra ou a cor).
    void redraw();

protected:
    void paintEvent(QPaintEvent*) override;         // e os altifalantes no fim de cada parágrafo
    void mousePressEvent(QMouseEvent*) override;
    void mouseReleaseEvent(QMouseEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void resizeEvent(QResizeEvent*) override;
    void showEvent(QShowEvent*) override;
    QMimeData* createMimeDataFromSelection() const override;  // as fórmulas copiam-se escritas

private:
    int hovered_ = -1;            // o parágrafo cujo altifalante está debaixo do rato
    QVariantAnimation grow_;      // e o quanto já cresceu
    QString source_;
    QStringList formulas_;
    /// Onde estão os altifalantes (na parte à vista) e o bloco que cada um lê.
    QVector<QPair<QRect, int>> speakers_;
    int speakerAt(QPoint point) const;
    QString blockHtml(int number, int from = 0, int to = -1) const;
    QString readingHtml() const;  // a seleção, ou o texto todo
    QPointer<QPushButton> reader_;  // «Ler tudo» / «Ler seleção» (só na folha da lição)
    void placeReader();
};

}  // namespace app
