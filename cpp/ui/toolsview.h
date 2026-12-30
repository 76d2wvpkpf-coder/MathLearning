#pragma once
#include <QWidget>

#include "content.h"

namespace app {

QWidget* makePolynomials(const Content& content);
QWidget* makeMatrices(const Content& content);
QWidget* makeVectors(const Content& content);

}  // namespace app
