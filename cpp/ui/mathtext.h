#pragma once
#include <QImage>
#include <QList>
#include <QStringList>
#include <QTextBrowser>
#include <QTimer>

namespace app {

/// Mostra o HTML dos textos, desenhando as fórmulas entre $…$ com o MicroTeX.
class MathText : public QTextBrowser {
public:
    static void initialise(const QString& resources);
    /// Um pedaço de texto com fórmulas já desenhado, para botões e rótulos.
    static QPixmap picture(const QString& html, int width, QStringList* errors = nullptr);
    explicit MathText(QWidget* parent = nullptr);
    /// Junta a `errors` as fórmulas que não se conseguirem desenhar.
    void setContent(const QString& html, QStringList* errors = nullptr);
    /// Volta a desenhar o último texto (mudou a letra ou a cor).
    void redraw();
    /// As fórmulas em destaque passam a ser escritas a lápis, à medida que aparecem no ecrã.
    void write();

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent*) override;

private:
    struct Formula {
        QString name;
        QImage image;
        int position;        // onde está no documento
        double progress = 1;
    };
    void step();
    void reveal(const Formula& formula);
    QRectF area(const Formula& formula) const;
    QList<Formula> formulas_;
    QTimer ticking_;
    int writing_ = -1;
    QString source_;
};

}  // namespace app
