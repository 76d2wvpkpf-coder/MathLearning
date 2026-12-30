// A escolha da letra do caderno, com amostra escrita a lápis.
#pragma once
#include <QString>
#include <QStringList>
#include <functional>

#include "ml/lang.h"

class QWidget;

namespace app {

/// As famílias que vêm com a aplicação (as da versão web).
QStringList letterFamilies();

/// Abre a janela das letras; `chosen` é chamado a cada escolha.
/// O nome que se mostra («Escola (Portugal)»), como na versão Swift.
QString letterName(const QString& family, const ml::Lang& lang);

void chooseLetter(QWidget* parent, const ml::Lang& lang, const QString& current, std::function<void(const QString&)> chosen);

}  // namespace app
