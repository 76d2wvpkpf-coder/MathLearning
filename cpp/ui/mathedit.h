// A caixa onde se escreve a expressão: desenha as frações, potências e raízes como no caderno.
#pragma once
#include <QTimer>
#include <QWidget>
#include <functional>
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

    std::function<void()> changed, returned, focused;

protected:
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
    QFont sized(double pixels) const;
    Size measure(const ml::MathRow& row, double pixels) const;
    Size measure(const ml::MathItem& item, double pixels) const;
    void paint(QPainter& p, const ml::MathRow& row, double x, double baseline, double pixels, std::vector<ml::MathStep>& path);
    void type(const QString& characters);
    void edited();

    ml::MathEditor editor_;
    std::vector<Caret> carets_;  // onde o cursor pode estar, para o clique
    QTimer blink_;
    bool lit_ = true, all_ = false;  // o cursor aceso; tudo selecionado
    double scroll_ = 0;
};

}  // namespace app
