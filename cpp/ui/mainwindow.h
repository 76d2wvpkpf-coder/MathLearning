#pragma once
#include <QPointer>
#include <QComboBox>
#include <QLabel>
#include <QMainWindow>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QTabBar>
#include <random>

#include "bookmarks.h"
#include "content.h"
#include "mathtext.h"

namespace app {

class MainWindow : public QMainWindow {
public:
    explicit MainWindow(Content& content, const QString& language);
    /// `topic` é o identificador de um tema, ou "inicio".
    void open(const QString& topic, int tab);
    void setNight(bool night);

private:
    void changeLanguage(const QString& language);
    void changeLetter(const QString& family);
    void rebuild();
    void refreshMenu();  // marcadores e página inicial, com os melhores resultados
    QWidget* generalPage();
    void showTopic(const QString& topic, int tab);
    void showMenu(bool shown, bool animate);

    Content& content_;
    std::mt19937 random_{std::random_device{}()};
    Bookmarks* menu_;
    QScrollArea* menuScroll_;
    QWidget* paper_ = nullptr;          // a folha, ao lado dos marcadores
    QPointer<QWidget> drawer_;          // o que se vê enquanto os marcadores deslizam
    QComboBox *language_, *speed_, *motion_;
    QPushButton* menuButton_;
    QString letterFamily_;
    QPushButton* letter_;
    QPushButton* night_;
    QStackedWidget *book_, *pane_;
    QLabel *lesson_, *title_, *summary_;
    QLabel* date_ = nullptr;
    bool building_ = false;  // a montar a folha de um tema
    QTabBar* tabs_;
    QWidget* introPage_;  // o texto da introdução e os botões para continuar
    QPushButton *toExplore_, *toNext_;
    QString next_;       // o tema seguinte
    MathText *intro_, *theory_;
    QString current_{"inicio"};
};

}  // namespace app
