#pragma once
#include <QVariantAnimation>
#include <QVector>
#include <QWidget>
#include <functional>

namespace app {

/// O menu: marcadores de livro, um por tema, com uma cor por grupo.
class Bookmarks : public QWidget {
public:
    struct Item {
        QString id, label;  // sem id é o título de um grupo
        int hue = 0;
        QString score{};  // o melhor resultado no teste
    };
    explicit Bookmarks(QWidget* parent = nullptr);
    void setItems(QVector<Item> items);
    void setCurrent(const QString& id);
    int currentTop() const;
    std::function<void(const QString&)> chosen;

protected:
    void paintEvent(QPaintEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void leaveEvent(QEvent*) override;

private:
    QRect rectOf(int index) const { return QRect(0, tops_[index], width(), heightOf(index)); }
    int heightOf(int index) const { return items_[index].id.isEmpty() ? 46 : 31; }
    int at(const QPoint& point) const;
    void hover(int index);

    QVector<Item> items_;
    QVector<int> tops_;
    QString current_;
    int hovered_ = -1;
    QVariantAnimation slide_;
};

}  // namespace app
