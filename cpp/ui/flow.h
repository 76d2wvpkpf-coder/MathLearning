#pragma once
#include <QEvent>
#include <QLayout>
#include <QList>
#include <QTabBar>
#include <algorithm>

namespace app {

/// Botões em fila que passam para a linha seguinte quando a folha não dá para todos (como o
/// «flex-wrap» da versão Swift). Uma grelha com colunas fixas alargava a página para lá da folha.
class Flow : public QLayout {
public:
    /// `perRow` > 0 limita os botões por linha, para os grupos ficarem arrumados numa folha larga.
    explicit Flow(int perRow = 0) : perRow_(perRow) {}
    ~Flow() override { qDeleteAll(items_); }

    void addItem(QLayoutItem* item) override { items_.append(item); }
    int count() const override { return items_.size(); }
    QLayoutItem* itemAt(int i) const override { return items_.value(i); }
    QLayoutItem* takeAt(int i) override { return i >= 0 && i < items_.size() ? items_.takeAt(i) : nullptr; }
    Qt::Orientations expandingDirections() const override { return {}; }
    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int width) const override { return arrange(QRect(0, 0, width, 0), false); }
    void setGeometry(const QRect& area) override {
        QLayout::setGeometry(area);
        arrange(area, true);
    }
    QSize sizeHint() const override { return minimumSize(); }
    QSize minimumSize() const override {
        QSize size;
        for (const QLayoutItem* item : items_) size = size.expandedTo(item->sizeHint());
        return size;
    }

private:
    static constexpr int gap = 6;

    int arrange(const QRect& area, bool move) const {
        int x = area.x(), y = area.y(), tallest = 0, inRow = 0;
        for (QLayoutItem* item : items_) {
            const QSize size = item->sizeHint().expandedTo(item->minimumSize());
            if (x > area.x() && (x + size.width() > area.x() + area.width() || (perRow_ > 0 && inRow == perRow_))) {
                inRow = 0;
                x = area.x();
                y += tallest + gap;
                tallest = 0;
            }
            if (move) item->setGeometry(QRect(QPoint(x, y), size));
            x += size.width() + gap;
            ++inRow;
            tallest = std::max(tallest, size.height());
        }
        return y + tallest - area.y();
    }

    int perRow_;
    QList<QLayoutItem*> items_;
};

/// Numa folha estreita os separadores apertam-se, em vez de o último ficar cortado atrás de umas setas.
class FittingTabs : public QTabBar {
public:
    using QTabBar::QTabBar;

    /// Chamar depois de o separador estar dentro da página.
    void watch() { parentWidget()->installEventFilter(this); }

    bool eventFilter(QObject* object, QEvent* event) override {
        if (object == parentWidget() && (event->type() == QEvent::Resize || event->type() == QEvent::LayoutRequest)) fit();
        return QTabBar::eventFilter(object, event);
    }

private:
    static constexpr int saved = 16;  // píxeis que cada separador poupa quando aperta

    void fit() {
        const int full = sizeHint().width() + (tight_ ? saved * count() : 0);
        const bool tight = full > parentWidget()->width();
        if (tight == tight_) return;
        tight_ = tight;
        setStyleSheet(tight ? "QTabBar::tab { padding: 10px 9px; margin-right: 4px; }" : "");
    }

    bool tight_ = false;
};

}  // namespace app
