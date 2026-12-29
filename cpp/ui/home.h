#pragma once
#include <QWidget>
#include <functional>

#include "content.h"

namespace app {

/// A primeira página: os temas em caderninhos, por grupo.
QWidget* makeHome(const Content& content, std::function<void(const QString&)> chosen);

}  // namespace app
