#pragma once

#include <QColor>
#include <QPixmap>
#include <QRectF>

class QWidget;

namespace app {

/// Chamar antes de a janela aparecer: assim ela nasce já preparada para a GPU (acrescentar o
/// primeiro elemento de OpenGL mais tarde obrigava o sistema a refazer a janela, com um piscar).
void prepareGpu(QWidget* window);

/// A folha a virar, desenhada pela GPU. Devolve false se não houver GPU utilizável, e então
/// quem chama desenha-a da forma antiga.
bool turnPageOnGpu(QWidget* sheet, const QPixmap& before, const QRectF& page, const QColor& card, bool night);

}  // namespace app
