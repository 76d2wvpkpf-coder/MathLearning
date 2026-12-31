#pragma once
#include <QColor>
#include <QIcon>
#include <QString>

namespace app {

/// As cores do caderno, iguais às da versão web (web/style.css).
struct Theme {
    bool night = false;
    QColor desk, paper, card, ink, muted, line, grid, blue, blueSoft, coral, green, greenSoft, red, redSoft, marker, note,
        cover, margin;
};

const Theme& theme();
/// Aplica paleta e folha de estilos; `night` é o papel suave para a noite.
void applyTheme(bool night);
/// A data por extenso como a versão Swift a escreve (sem o dia da semana).
QString longDate(const QString& language);
/// Ícone de traço (os mesmos da versão web), na cor pedida.
QIcon icon(const QString& name, const QColor& colour);

}  // namespace app
