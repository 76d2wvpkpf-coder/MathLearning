#include "graph.h"

#include <QPainter>
#include <QPainterPath>
#include <cmath>

#include "theme.h"

namespace app {

Graph::Graph(QWidget* parent) : QWidget(parent) { setMinimumSize(360, 300); }

void Graph::plot(const ml::Expression& function, const ml::Variables& parameters) {
    function_ = function;
    parameters_ = parameters;
    update();
}

void Graph::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const Theme& t = theme();
    painter.fillRect(rect(), t.card);
    const double span = 10, unit = std::min(width(), height()) / (2 * span);
    const QPointF centre(width() / 2.0, height() / 2.0);
    const auto screen = [&](double x, double y) { return centre + QPointF(x * unit, -y * unit); };

    const int columns = static_cast<int>(width() / unit / 2) + 1, rows = static_cast<int>(height() / unit / 2) + 1;
    painter.setPen(QPen(t.grid, 1));
    for (int i = -columns; i <= columns; ++i) painter.drawLine(screen(i, rows), screen(i, -rows));
    for (int i = -rows; i <= rows; ++i) painter.drawLine(screen(-columns, i), screen(columns, i));
    painter.setPen(QPen(t.ink, 1.5));
    painter.drawLine(screen(-columns, 0), screen(columns, 0));
    painter.drawLine(screen(0, -rows), screen(0, rows));
    for (int i = -(columns / 2) * 2; i <= columns; i += 2)
        if (i) painter.drawText(screen(i, 0) + QPointF(-6, 16), QString::number(i));
    for (int i = -(rows / 2) * 2; i <= rows; i += 2)
        if (i) painter.drawText(screen(0, i) + QPointF(6, 4), QString::number(i));
    if (!function_) return;

    QPainterPath path;
    bool drawing = false;
    double previous = 0;
    ml::Variables variables = parameters_;
    for (int px = 0; px <= width(); ++px) {
        const double x = (px - centre.x()) / unit;
        variables["x"] = x;
        const double y = function_->evaluate(variables);
        // interrompe a linha onde a função não existe ou salta (assíntotas)
        if (!std::isfinite(y) || std::fabs(y) > 3 * rows) {
            drawing = false;
        } else {
            if (drawing && std::fabs(y - previous) < rows) path.lineTo(screen(x, y));
            else path.moveTo(screen(x, y));
            drawing = true;
            previous = y;
        }
    }
    painter.setPen(QPen(t.coral, 2.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.drawPath(path);
}

}  // namespace app
