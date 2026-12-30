// A caixa onde se escreve a expressão: desenha as frações, potências e raízes como no caderno.
#pragma once
#include <QTimer>
#include <QWidget>
#include <functional>
#include <optional>
#include <vector>

#include "ml/mathedit.h"

namespace app {

class MathEdit : public QWidget {
public:
    explicit MathEdit(const QString& text = {}, QWidget* parent = nullptr);
    QString text() const { return QString::fromStdString(editor_.text()); }
    void setText(const QString& text);
    void clear() { setText({}); }
    void insert(const QString& piece);  // «¦» marca onde fica o cursor
    /// Mostra um texto como se tivesse sido escrito na caixa (o glossário e o histórico usam-no).
    void setTyped(const QString& written);
    /// O que está na caixa, em texto: o que se escreveu ou, se se mexeu a meio, a fórmula.
    QString written() const;

    std::function<void()> changed, returned, focused;
    /// O nome do símbolo, para a legenda que aparece ao passar o rato ou ao tocar.
    std::function<QString(const ml::MathRow&, std::size_t)> describe;

protected:
    bool event(QEvent*) override;
    void paintEvent(QPaintEvent*) override;
    void keyPressEvent(QKeyEvent*) override;
    void inputMethodEvent(QInputMethodEvent*) override;
    QVariant inputMethodQuery(Qt::InputMethodQuery) const override;
    void mousePressEvent(QMouseEvent*) override;
    void focusInEvent(QFocusEvent*) override;
    void focusOutEvent(QFocusEvent*) override;

private:
    struct Size {
        double width = 0, ascent = 0, descent = 0;
    };
    struct Caret {
        std::vector<ml::MathStep> path;
        std::size_t position;
        double x, top, bottom;
    };
    struct Symbol {
        QRectF box;
        std::vector<ml::MathStep> path;
        std::size_t at;
    };
    QString nameAt(const QPointF& point) const;
    QFont sized(double pixels) const;
    Size measure(const ml::MathRow& row, double pixels) const;
    Size measure(const ml::MathItem& item, double pixels) const;
    void paint(QPainter& p, const ml::MathRow& row, double x, double baseline, double pixels, std::vector<ml::MathStep>& path);
    void type(const QString& characters);
    void edited();
    bool typing();              // ainda se está a escrever no fim, sem ter mexido a meio?
    void render(const QString& pending = {});
    void circumflex();
    void commit(QString characters);
    bool hat_ = false;  // o ^ já está na caixa, falta chegar o texto da tecla morta              // mostra a conversão do que foi escrito
    void flash();               // como a correção automática do iPhone
    // o que foi escrito, tecla a tecla: o apagar recua pela mesma ordem (x³ → x^ → x)
    std::optional<QString> typed_;
    std::vector<ml::MathStep> typedPath_;
    std::size_t typedPosition_ = 0;
    double swap_ = 0;           // 1 → 0 enquanto dura o realce da troca

    ml::MathEditor editor_;
    std::vector<Caret> carets_;  // onde o cursor pode estar, para o clique
    std::vector<Symbol> symbols_;
    QTimer blink_;
    bool lit_ = true, all_ = false;  // o cursor aceso; tudo selecionado
    double scroll_ = 0;
};

}  // namespace app
