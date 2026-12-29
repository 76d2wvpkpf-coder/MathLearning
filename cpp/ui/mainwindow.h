#pragma once
#include <QComboBox>
#include <QLabel>
#include <QMainWindow>
#include <QTabWidget>
#include <QTreeWidget>
#include <random>

#include "content.h"
#include "mathtext.h"

namespace app {

class MainWindow : public QMainWindow {
public:
    explicit MainWindow(Content& content, const QString& language);
    void open(const QString& topic, int tab);

private:
    void changeLanguage(const QString& language);
    void showTopic(const QString& topic);

    Content& content_;
    std::mt19937 random_{std::random_device{}()};
    QTreeWidget* tree_;
    QComboBox* language_;
    QLabel *title_, *sub_;
    QTabWidget* tabs_;
    MathText *intro_, *theory_;
    QString current_;
};

}  // namespace app
