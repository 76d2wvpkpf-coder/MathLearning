#pragma once
#include <QImage>
#include <QStringList>
#include <QTextBrowser>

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

private:
    QString source_;
};

}  // namespace app
