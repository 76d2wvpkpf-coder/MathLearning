#include "speaking.h"
#include "mainwindow.h"

#include "flow.h"
#ifdef ML_GPU
#include "gputurn.h"
#endif

#include <QApplication>
#include <QDate>
#include <QHBoxLayout>
#include <QLocale>
#include <QScrollBar>
#include <QSettings>
#include <QSvgRenderer>
#include <QLinearGradient>
#include <QVariantAnimation>
#include <QVBoxLayout>
#include <QPainter>

#include "calculatorview.h"
#include "exampleview.h"
#include "explore.h"
#include "graph.h"
#include "home.h"
#include "letters.h"
#include "quizview.h"
#include "sheet.h"
#include "theme.h"
#include "writing.h"

namespace app {
namespace {

QLabel* named(const char* name) {
    auto* label = new QLabel;
    label->setObjectName(name);
    label->setWordWrap(true);
    return label;
}

QLabel* headerIcon(const QString& name) {
    auto* label = new QLabel;
    label->setPixmap(icon(name, Qt::white).pixmap(22, 22));
    return label;
}

}  // namespace

MainWindow::MainWindow(Content& content, const QString& language) : content_(content) {
#ifdef ML_GPU
    prepareGpu(this);  // antes de a janela aparecer
#endif
    setWindowTitle("MathLearning");
    resize(1240, 840);

    auto* central = new QWidget;
    central->setObjectName("desk");
    auto* layout = new QVBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    setCentralWidget(central);

    // a capa do caderno
    auto* cover = new QWidget;
    cover->setObjectName("cover");
    cover->setAttribute(Qt::WA_StyledBackground);
    auto* header = new QHBoxLayout(cover);
    header->setContentsMargins(16, 8, 16, 8);
    auto* logo = new QLabel;
    QPixmap drawing(84, 84);
    drawing.fill(Qt::transparent);
    {
        QPainter painter(&drawing);
        QSvgRenderer(content_.directory() + "/icon.svg").render(&painter);
    }
    drawing.setDevicePixelRatio(2);
    logo->setPixmap(drawing);
    auto* brand = new QLabel("MathLearning");
    brand->setObjectName("brand");
    language_ = new QComboBox;
    // os nomes por extenso, como na versão Swift
    for (const QString& code : Content::languages())
        language_->addItem(code == "pt-PT" ? QString("Português (Portugal)")
                           : code == "pt-BR" ? QString("Português (Brasil)")
                           : code == "es" ? QString("Español")
                                          : QString("English"),
                           code);
    menuButton_ = new QPushButton;
    menuButton_->setObjectName("burger");
    menuButton_->setCheckable(true);
    menuButton_->setCursor(Qt::PointingHandCursor);
    menuButton_->setIcon(icon("menu", Qt::white));
    menuButton_->setIconSize({22, 22});
    menuButton_->setFixedSize(42, 42);
    letter_ = new QPushButton;
    letter_->setObjectName("letter");
    letter_->setCursor(Qt::PointingHandCursor);
    speed_ = new QComboBox;
    for (int i = 0; i < 3; ++i) speed_->addItem(QString());  // os nomes dependem do idioma
    motion_ = new QComboBox;
    for (int i = 0; i < 3; ++i) motion_->addItem(QString());
    night_ = new QPushButton;
    night_->setCheckable(true);
    night_->setCursor(Qt::PointingHandCursor);
    header->addWidget(menuButton_);
    header->addSpacing(8);
    header->addWidget(logo);
    header->addWidget(brand);
    header->addStretch();
    header->addWidget(headerIcon("idioma"));
    header->addWidget(language_);
    header->addSpacing(10);
    header->addWidget(headerIcon("letra"));
    header->addWidget(letter_);
    header->addSpacing(10);
    header->addWidget(headerIcon("exemplo"));
    header->addWidget(speed_);
    header->addSpacing(10);
    header->addWidget(headerIcon("animacoes"));
    header->addWidget(motion_);
    header->addSpacing(10);
    header->addWidget(night_);
    layout->addWidget(cover);

    auto* centred = new QHBoxLayout;
    auto* limited = new QWidget;
    limited->setMaximumWidth(1248);
    centred->addStretch(1);
    centred->addWidget(limited, 1000);
    centred->addStretch(1);
    layout->addLayout(centred, 1);
    auto* shell = new QHBoxLayout(limited);
    shell->setContentsMargins(0, 6, 0, 0);
    shell->setSpacing(0);
    menu_ = new Bookmarks;
    menu_->chosen = [this](const QString& id) { open(id, 0); };
    menuScroll_ = new QScrollArea;
    menuScroll_->setWidget(menu_);
    menuScroll_->setWidgetResizable(true);
    menuScroll_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    shell->addWidget(menuScroll_);
    // começa recolhida, como no iPhone, e fica como a deixarem
    showMenu(QSettings().value("menu", false).toBool(), false);
    connect(menuButton_, &QPushButton::clicked, this, [this](bool shown) {
        QSettings().setValue("menu", shown);
        showMenu(shown, true);
    });

    auto* sheet = new Sheet;
    paper_ = sheet;
    auto* paper = new QVBoxLayout(sheet);
    paper->setContentsMargins(98, 30, 46, 30);
    book_ = new QStackedWidget;
    paper->addWidget(book_);
    shell->addWidget(sheet, 1);

    // a folha de um tema
    auto* lesson = new QWidget;
    auto* body = new QVBoxLayout(lesson);
    body->setContentsMargins(0, 0, 0, 0);
    lesson_ = named("lesson");
    title_ = named("title");
    title_->setWordWrap(false);
    summary_ = named("sub");
    tabs_ = new FittingTabs;
    tabs_->setDrawBase(false);
    tabs_->setExpanding(false);
    tabs_->setUsesScrollButtons(false);
    tabs_->setIconSize({20, 20});
    for (int i = 0; i < 5; ++i) tabs_->addTab(QString());
    auto* rule = new QFrame;
    rule->setObjectName("rule");
    pane_ = new QStackedWidget;
    auto* top = new QHBoxLayout;
    top->addWidget(lesson_);
    top->addStretch();
    date_ = named("lesson");
    top->addWidget(date_);
    body->addLayout(top);
    body->addWidget(title_, 0, Qt::AlignLeft);
    body->addWidget(summary_);
    body->addSpacing(8);
    body->addWidget(tabs_, 0, Qt::AlignLeft);
    body->addWidget(rule);
    static_cast<FittingTabs*>(tabs_)->watch();
    body->addWidget(pane_, 1);
    body->setSpacing(4);
    book_->addWidget(lesson);
    intro_ = new MathText;
    theory_ = new MathText;
    intro_->setObjectName("sheetText");
    theory_->setObjectName("sheetText");
    introPage_ = new QWidget;
    auto* intro = new QVBoxLayout(introPage_);
    intro->setContentsMargins(0, 0, 0, 0);
    intro->addWidget(intro_, 1);
    auto* onwards = new QHBoxLayout;
    toExplore_ = new QPushButton;
    toExplore_->setObjectName("primary");
    toNext_ = new QPushButton;
    for (QPushButton* button : {toExplore_, toNext_}) {
        button->setCursor(Qt::PointingHandCursor);
        onwards->addWidget(button);
    }
    onwards->addStretch();
    intro->addLayout(onwards);
    connect(toExplore_, &QPushButton::clicked, this, [this] { tabs_->setCurrentIndex(2); });
    connect(toNext_, &QPushButton::clicked, this, [this] { open(next_, 0); });

    connect(tabs_, &QTabBar::currentChanged, this, [this](int index) {
        // ao trocar de separador, escreve-se o que mudou (antes de o mostrar)
        if (!building_) writePage(book_->parentWidget(), pane_, 30);
        if (index < pane_->count()) pane_->setCurrentIndex(index);
    });

    QSettings settings;
    language_->setCurrentIndex(language_->findData(language));
    letterFamily_ = letterFamilies().contains(settings.value("letter").toString()) ? settings.value("letter").toString()
                                                                                  : QString("Playwrite PT");
    changeLetter(letterFamily_);
    connect(language_, &QComboBox::currentIndexChanged, this,
            [this](int index) { changeLanguage(language_->itemData(index).toString()); });
    connect(letter_, &QPushButton::clicked, this, [this] {
        chooseLetter(this, content_.lang(), letterFamily_, [this](const QString& value) {
            QSettings().setValue("letter", value);
            letterFamily_ = value;
            changeLetter(value);
            rebuild();
        });
    });
    connect(night_, &QPushButton::clicked, this, [this](bool checked) {
        QSettings().setValue("night", checked);
        setNight(checked);
    });
    night_->setChecked(theme().night);
    speed_->setCurrentIndex(settings.value("pencil", 1).toInt());
    setPencilSpeed(speed_->currentIndex());
    connect(speed_, &QComboBox::currentIndexChanged, this, [](int choice) {
        QSettings().setValue("pencil", choice);
        setPencilSpeed(choice);
    });
    motion_->setCurrentIndex(motionMode());
    connect(motion_, &QComboBox::currentIndexChanged, this, [](int choice) { setMotion(choice); });
    changeLanguage(language);
}

namespace {

constexpr int menuWidth = 264;

/// Os marcadores a sair de trás da margem. São fotografias da folha antes e depois: nada se volta a
/// arrumar durante o movimento, e por isso desliza sem solavancos.
class Drawer : public QWidget {
public:
    Drawer(QWidget* parent, bool opening) : QWidget(parent), opening_(opening) { setAttribute(Qt::WA_OpaquePaintEvent); }
    QPixmap menu, before, after;  // os marcadores; a folha como estava e como fica
    double shown = 0;             // quanto dos marcadores já se vê, de 0 a 1

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        const double x = menuWidth * shown;
        p.fillRect(rect(), palette().window());
        // desliza a folha larga (sem buracos à direita); ao abrir, só no fim passa ao arrumo estreito
        p.drawPixmap(QPointF(x, 0), opening_ ? before : after);
        if (opening_ && shown > .8) {
            p.setOpacity((shown - .8) / .2);
            p.drawPixmap(QPointF(x, 0), after);
            p.setOpacity(1);
        }
        p.drawPixmap(QPointF(x - menuWidth, 0), menu);
        QLinearGradient shade(x, 0, x + 14, 0);
        shade.setColorAt(0, QColor(0, 0, 0, int(70 * std::min(1.0, 4 * shown * (1 - shown) + .15))));
        shade.setColorAt(1, QColor(0, 0, 0, 0));
        p.fillRect(QRectF(x, 0, 14, height()), shade);
    }

private:
    bool opening_;
};

}  // namespace

/// A coluna dos marcadores abre e fecha a deslizar.
void MainWindow::showMenu(bool shown, bool animate) {
    menuButton_->setChecked(shown);
    menuScroll_->setFixedWidth(menuWidth);
    QWidget* host = menuScroll_->parentWidget();
    // se ainda ia a meio, continua de onde estava
    double from = shown ? 0 : 1;
    if (drawer_) {
        from = static_cast<Drawer*>(drawer_.data())->shown;
        delete drawer_;
    }
    if (!animate || !host || !paper_ || !isVisible()) {
        menuScroll_->setVisible(shown);
        return;
    }
    // fotografa a folha com os marcadores e sem eles
    const auto arrange = [this, host](bool open) {
        menuScroll_->setVisible(open);
        host->layout()->activate();
    };
    // a fotografia tira-se à secretária: a caixa da folha é transparente e sozinha sairia com o fundo claro
    const auto grab = [this, host](const QRect& part) {
        return centralWidget()->grab(QRect(host->mapTo(centralWidget(), part.topLeft()), part.size()));
    };
    arrange(false);
    const QRect area = paper_->geometry();
    const QPixmap closed = grab(area);
    arrange(true);
    const QPixmap menu = grab(menuScroll_->geometry());
    const QPixmap open = grab(paper_->geometry());
    arrange(shown);

    auto* drawer = new Drawer(host, shown);
    drawer_ = drawer;
    drawer->menu = menu;
    drawer->before = shown ? closed : open;
    drawer->after = shown ? open : closed;
    drawer->shown = from;
    drawer->setGeometry(area);
    drawer->show();
    drawer->raise();
    auto* slide = new QVariantAnimation(drawer);
    slide->setStartValue(from);
    slide->setEndValue(shown ? 1.0 : 0.0);
    slide->setDuration(360);
    slide->setEasingCurve(QEasingCurve::OutCubic);
    connect(slide, &QVariantAnimation::valueChanged, drawer, [drawer](const QVariant& value) {
        drawer->shown = value.toDouble();
        drawer->update();
    });
    connect(slide, &QVariantAnimation::finished, drawer, &QObject::deleteLater);
    slide->start();
}

void MainWindow::setNight(bool night) {
    applyTheme(night);
    night_->setChecked(night);
    night_->setIcon(icon("noite", night ? theme().coral : theme().ink));
    rebuild();
}

void MainWindow::changeLetter(const QString& family) {
    QFont font;
    font.setFamilies({family, "Delius", "DejaVu Sans"});  // os últimos têm os símbolos que faltem
    // as cursivas de escola são muito largas: ficam um pouco menores
    font.setPixelSize(family.startsWith("Playwrite") ? 15 : 18);
    QApplication::setFont(font);
    applyTheme(theme().night);  // a folha de estilos volta a herdar a letra
}

void MainWindow::changeLanguage(const QString& language) {
    if (!content_.load(language)) return;
    setSpeakingLanguage(language);
    QSettings().setValue("language", language);
    QLocale::setDefault(QLocale(language));  // a vírgula ou o ponto dos gráficos
    rebuild();
}

/// Refaz o menu e a folha com o idioma, a letra e as cores de agora.
void MainWindow::rebuild() {
    if (content_.topics().isEmpty()) return;
    refreshMenu();
    letter_->setText(letterName(letterFamily_, content_.lang()) + " ▾");
    language_->setToolTip(QString::fromStdString(content_.lang().L("Idioma", "Language", "Idioma")));
    letter_->setToolTip(QString::fromStdString(content_.lang().L("Letra", "Handwriting", "Letra")));
    menuButton_->setToolTip(QString::fromStdString(content_.lang().L("Temas", "Topics", "Temas")));
    speed_->setToolTip(QString::fromStdString(content_.lang().tr("Velocidade do lápis")));
    const char* const speeds[] = {"Devagar", "Normal", "Rápido"};
    for (int i = 0; i < 3; ++i) speed_->setItemText(i, QString::fromStdString(content_.lang().tr(speeds[i])));
    const ml::Lang& words = content_.lang();
    const auto say = [&words](const char* pt, const char* en, const char* es) { return QString::fromStdString(words.L(pt, en, es)); };
    motion_->setToolTip(say("Animações", "Animations", "Animaciones"));
    motion_->setItemText(0, say("Automáticas", "Automatic", "Automáticas"));
    motion_->setItemText(1, say("Todas", "All", "Todas"));
    motion_->setItemText(2, say("Leves", "Light", "Ligeras"));
    night_->setToolTip(content_.text("night"));
    night_->setIcon(icon("noite", night_->isChecked() ? theme().coral : theme().ink));
    const QStringList names{content_.text("intro"), content_.text("theory"), content_.text("explore"), content_.text("example"), content_.text("quiz")};
    const char* pictures[] = {"perceber", "teoria", "explorar", "exemplo", "teste"};
    for (int i = 0; i < 5; ++i) {
        tabs_->setTabText(i, names[i]);
        tabs_->setTabIcon(i, icon(pictures[i], theme().ink));
    }
    // as páginas que não são de um tema: 1 início, 2 calculadora, 3 teste geral
    while (book_->count() > 2) {
        QWidget* old = book_->widget(2);
        book_->removeWidget(old);
        old->deleteLater();
    }
    book_->addWidget(makeCalculator(content_));
    book_->addWidget(generalPage());
    open(current_, tabs_->currentIndex());
}

void MainWindow::refreshMenu() {
    static const int hues[] = {215, 188, 145, 270, 22, 100, 315, 55, 240};
    const auto score = [](const QString& id) { return bestScore(id) < 0 ? QString() : QString("%1%").arg(bestScore(id)); };
    QVector<Bookmarks::Item> items{{"inicio", content_.text("home"), 4},
                                   {"laboratorio", QString::fromStdString(content_.lang().tr("Calcular expressão")), 36},
                                   {"teste-geral", QString::fromStdString(content_.lang().L("Teste geral", "General test", "Test general")), 330,
                                    score("teste-geral")}};
    QString group;
    int number = -1;
    for (const Topic& topic : content_.topics()) {
        if (topic.group != group) {
            group = topic.group;
            items.push_back({"", group, 0});
            ++number;
        }
        items.push_back({topic.id, topic.title, hues[number % 9], score(topic.id)});
    }
    menu_->setItems(items);
    menu_->setCurrent(current_);
    const bool shown = book_->currentIndex() == 1;
    if (book_->count() > 1) {
        QWidget* old = book_->widget(1);
        book_->removeWidget(old);
        old->deleteLater();
    }
    book_->insertWidget(1, makeHome(content_, [this](const QString& id) { open(id, 0); }));
    if (shown) book_->setCurrentIndex(1);
}

QWidget* MainWindow::generalPage() {
    const ml::Lang& lang = content_.lang();
    const auto L = [&lang](const char* pt, const char* en, const char* es) { return QString::fromStdString(lang.L(pt, en, es)); };
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    auto* lesson = named("lesson");
    lesson->setText(L("Ficha de avaliação", "Assessment sheet", "Ficha de evaluación"));
    auto* title = named("title");
    title->setText(L("Teste geral", "General test", "Test general"));
    auto* summary = named("sub");
    summary->setText(L("Doze perguntas misturadas de todos os temas.", "Twelve mixed questions from all the topics.",
                       "Doce preguntas mezcladas de todos los temas."));
    layout->addWidget(lesson);
    layout->addWidget(title);
    layout->addWidget(summary);
    layout->addWidget(makeQuiz(content_, "teste-geral", random_, [this] { refreshMenu(); }), 1);
    return page;
}

void MainWindow::open(const QString& topic, int tab) {
    stopSpeaking();
    // ao mudar de página, a folha antiga vira-se
    QWidget* sheet = book_->parentWidget();
    const bool turning = isVisible() && !current_.isEmpty() && current_ != topic;
    const QPixmap before = turning ? sheet->grab() : QPixmap();
    current_ = topic;
    // a folha abre em branco e o lápis escreve-a, depois de a anterior se virar
    setGraphLanguage(content_.lang());
    writePage(sheet, book_, turning ? (lightMotion() ? 450 : 800) : 40);
    menu_->setCurrent(topic);
    menuScroll_->ensureVisible(0, menu_->currentTop() + 15, 0, 60);
    if (topic == "inicio") {
        book_->setCurrentIndex(1);
    } else if (topic == "laboratorio") {
        book_->setCurrentIndex(2);
    } else if (topic == "teste-geral") {
        book_->setCurrentIndex(3);
    } else {
        showTopic(topic, tab);
        book_->setCurrentIndex(0);
    }
    if (turning) turnPage(sheet, before);
}

void MainWindow::showTopic(const QString& id, int tab) {
    int number = 0;
    for (const Topic& topic : content_.topics()) {
        ++number;
        if (topic.id != id) continue;
        lesson_->setText(content_.text("lesson", {{"n", QString::number(number)}}));
        date_->setText(longDate(language_->currentData().toString()));
        title_->setText(topic.title);
        summary_->setText(content_.text("summaryLine", {{"sub", topic.sub}}));
        intro_->setContent(topic.intro);
        theory_->setContent(topic.theory);
        while (pane_->count()) {
            QWidget* old = pane_->widget(0);
            pane_->removeWidget(old);
            if (old != introPage_ && old != theory_) old->deleteLater();
        }
        pane_->addWidget(introPage_);
        const ml::Lang& lang = content_.lang();
        toExplore_->setText(QString::fromStdString(topic.thumb.isEmpty()
                                                       ? lang.L("Explorar", "Explore", "Explorar")
                                                       : lang.L("Explorar o gráfico", "Explore the graph", "Explorar el gráfico")));
        toExplore_->setIcon(icon("explorar", Qt::white));
        toNext_->setVisible(number < content_.topics().size());
        if (number < content_.topics().size()) {
            const Topic& after = content_.topics()[number];
            next_ = after.id;
            toNext_->setText(QString::fromStdString(lang.L("Tema seguinte", "Next topic", "Tema siguiente")) + ": " + after.title);
            toNext_->setIcon(icon("seguinte", theme().ink));
        }
        pane_->addWidget(theory_);
        pane_->addWidget(makeExplore(content_, id));
        pane_->addWidget(makeExample(content_, id, random_));
        pane_->addWidget(makeQuiz(content_, id, random_, [this] { refreshMenu(); }));
        building_ = true;
        tabs_->setCurrentIndex(tab);
        building_ = false;
        pane_->setCurrentIndex(tab);
    }
}

}  // namespace app
