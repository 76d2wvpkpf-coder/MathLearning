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
    /// O HTML de onde saiu um desenho de `picture` (vazio se não for um deles), para o poder copiar.
    static QString sourceOf(const QPixmap& picture);
    explicit MathText(QWidget* parent = nullptr);
    /// Junta a `errors` as fórmulas que não se conseguirem desenhar.
    void setContent(const QString& html, QStringList* errors = nullptr);
    /// Volta a desenhar o último texto (mudou a letra ou a cor).
    void redraw();

protected:
    QMimeData* createMimeDataFromSelection() const override;  // as fórmulas copiam-se escritas

private:
    QString source_;
    QStringList formulas_;
};

}  // namespace app
