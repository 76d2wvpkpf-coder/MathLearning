#include "mainwindow.h"

#include <QHBoxLayout>
#include <QPainter>
#include <QHeaderView>
#include <QSettings>
#include <QSplitter>
#include <QVBoxLayout>

#include "explore.h"
#include "quizview.h"

namespace app {
namespace {

/// Papel quadriculado como fundo dos textos.
void paperBackground(QAbstractScrollArea* area) {
    QPixmap tile(24, 24);
    tile.fill(QColor("#fdfaf3"));
    QPainter painter(&tile);
    painter.setPen(QColor("#dbe5f3"));
    painter.drawLine(0, 23, 23, 23);
    painter.drawLine(23, 0, 23, 23);
    painter.end();
    QPalette palette = area->palette();
    palette.setBrush(QPalette::Base, QBrush(tile));
    area->setPalette(palette);
}

const char* const theme = R"(
QMainWindow, QWidget#page { background: #c8b99a; }
QWidget#cover { background: #b5332f; }
QWidget#cover QLabel { color: #f8edd2; }
QLabel#brand { font-family: Caveat; font-weight: bold; font-size: 34px; }
QLabel#title { font-family: Caveat; font-weight: bold; font-size: 36px; color: #c8322f; }
QLabel#sub { color: #4a5578; }
QLabel#note { background: #fff3b0; color: #1d2b53; padding: 10px; font-size: 17px; }
QLabel { color: #1d2b53; }
QTreeWidget { background: #fdfaf3; color: #1d2b53; border: 0; font-size: 15px; }
QTabWidget::pane { border: 1px solid #b9c3dd; background: #fdfaf3; }
QTabBar::tab { background: #efe6d0; color: #1d2b53; padding: 8px 18px; }
QTabBar::tab:selected { background: #ffe566; }
QPushButton, QLineEdit, QComboBox { background: #fffdf7; color: #1d2b53; border: 1.5px solid #1d2b53; border-radius: 6px; padding: 6px 10px; }
QPushButton:disabled { color: #7a809a; border-color: #b9c3dd; }
QTableWidget { background: #fffdf7; color: #1d2b53; }
)";

}  // namespace

MainWindow::MainWindow(Content& content, const QString& language) : content_(content) {
    setWindowTitle("MathLearning");
    setStyleSheet(theme);
    resize(1180, 820);

    auto* central = new QWidget;
    auto* layout = new QVBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    setCentralWidget(central);

    auto* cover = new QWidget;
    cover->setObjectName("cover");
    cover->setAttribute(Qt::WA_StyledBackground);
    auto* header = new QHBoxLayout(cover);
    auto* brand = new QLabel("MathLearning");
    brand->setObjectName("brand");
    language_ = new QComboBox;
    language_->addItems(Content::languages());
    header->addWidget(brand);
    header->addStretch();
    header->addWidget(language_);
    layout->addWidget(cover);

    auto* splitter = new QSplitter;
    tree_ = new QTreeWidget;
    tree_->header()->hide();
    splitter->addWidget(tree_);
    auto* page = new QWidget;
    page->setObjectName("page");
    auto* body = new QVBoxLayout(page);
    title_ = new QLabel;
    title_->setObjectName("title");
    sub_ = new QLabel;
    sub_->setObjectName("sub");
    tabs_ = new QTabWidget;
    intro_ = new MathText;
    theory_ = new MathText;
    paperBackground(intro_);
    paperBackground(theory_);
    body->addWidget(title_);
    body->addWidget(sub_);
    body->addWidget(tabs_, 1);
    splitter->addWidget(page);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({280, 900});
    layout->addWidget(splitter, 1);

    connect(tree_, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem* item) {
        if (item && !item->data(0, Qt::UserRole).toString().isEmpty()) showTopic(item->data(0, Qt::UserRole).toString());
    });
    language_->setCurrentText(language);
    connect(language_, &QComboBox::currentTextChanged, this, [this](const QString& value) { changeLanguage(value); });
    changeLanguage(language);
}

void MainWindow::changeLanguage(const QString& language) {
    if (!content_.load(language)) return;
    QSettings().setValue("language", language);
    const QString keep = current_.isEmpty() ? content_.topics().front().id : current_;
    const int tab = tabs_->currentIndex();
    tree_->blockSignals(true);
    tree_->clear();
    QTreeWidgetItem* group = nullptr;
    for (const Topic& topic : content_.topics()) {
        if (!group || group->text(0) != topic.group) {
            group = new QTreeWidgetItem(tree_, {topic.group});
            group->setFlags(Qt::ItemIsEnabled);
            group->setExpanded(true);
        }
        auto* item = new QTreeWidgetItem(group, {topic.title});
        item->setData(0, Qt::UserRole, topic.id);
    }
    tree_->blockSignals(false);
    current_.clear();
    open(keep, std::max(tab, 0));
}

void MainWindow::open(const QString& topic, int tab) {
    for (QTreeWidgetItemIterator it(tree_); *it; ++it)
        if ((*it)->data(0, Qt::UserRole).toString() == topic) {
            tree_->setCurrentItem(*it);
            if (current_ != topic) showTopic(topic);
        }
    tabs_->setCurrentIndex(tab);
}

void MainWindow::showTopic(const QString& id) {
    for (const Topic& topic : content_.topics()) {
        if (topic.id != id) continue;
        current_ = id;
        title_->setText(topic.title);
        sub_->setText(topic.sub);
        intro_->setContent(topic.intro);
        theory_->setContent(topic.theory);
        const int tab = std::max(tabs_->currentIndex(), 0);
        while (tabs_->count()) {
            QWidget* old = tabs_->widget(0);
            tabs_->removeTab(0);
            if (old != intro_ && old != theory_) old->deleteLater();
        }
        tabs_->addTab(intro_, content_.text("intro"));
        tabs_->addTab(theory_, content_.text("theory"));
        tabs_->addTab(makeExplore(content_, id), content_.text("explore"));
        tabs_->addTab(makeQuiz(content_, id, random_), content_.text("quiz"));
        tabs_->setCurrentIndex(tab);
    }
}

}  // namespace app
