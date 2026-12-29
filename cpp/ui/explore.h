#pragma once
#include <QWidget>

#include "content.h"

namespace app {

/// Cria o separador «Explorar» adequado ao tema.
QWidget* makeExplore(const Content& content, const QString& topic);

}  // namespace app
