#include "letters.h"

#include <QDialog>
#include <QGridLayout>
#include <QLabel>
#include <QPainter>
#include <QPointer>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>
#include <memory>

#include "theme.h"
#include "writing.h"

namespace app {
namespace {

struct Letter {
    const char* family;
    const char* name[3];  // português, inglês, espanhol
    int group;
};

const Letter all[] = {
    {"Playwrite PT", {"Escola (Portugal)", "School (Portugal)", "Escuela (Portugal)"}, 0},
    {"Playwrite BR", {"Escola (Brasil)", "School (Brazil)", "Escuela (Brasil)"}, 0},
    {"Playwrite ES", {"Escola (Espanha)", "School (Spain)", "Escuela (España)"}, 0},
    {"Dancing Script", {"Elegante", "Elegant", "Elegante"}, 0},
    {"Marck Script", {"Caneta de tinta", "Fountain pen", "Pluma"}, 0},
    {"Caveat", {"Apontamentos", "Notes", "Apuntes"}, 0},
    {"Patrick Hand", {"Clássica do caderno", "Classic notebook", "Clásica de cuaderno"}, 1},
    {"Kalam", {"Esferográfica", "Ballpoint", "Bolígrafo"}, 1},
    {"Handlee", {"Redonda", "Rounded", "Redonda"}, 1},
    {"Gochi Hand", {"Marcador fino", "Fine marker", "Rotulador fino"}, 1},
    {"Indie Flower", {"Descontraída", "Relaxed", "Desenfadada"}, 1},
    {"Gloria Hallelujah", {"Banda desenhada", "Comic strip", "Cómic"}, 1},
    {"Coming Soon", {"Arredondada", "Soft", "Suave"}, 1},
    {"Schoolbell", {"Primeiro ciclo", "Primary school", "Primaria"}, 1},
    {"Shadows Into Light", {"Fina inclinada", "Thin slanted", "Fina inclinada"}, 1},
    {"Nanum Pen", {"Caneta rápida", "Quick pen", "Trazo rápido"}, 1},
    {"Delius", {"Imprensa suave", "Soft print", "Imprenta suave"}, 2},
    {"Itim", {"Cheia", "Bold", "Gruesa"}, 2},
    {"Comic Neue", {"Muito legível", "Very legible", "Muy legible"}, 2},
    {"Mali", {"Juvenil", "Youthful", "Juvenil"}, 2},
    {"Sriracha", {"Pincel", "Brush", "Pincel"}, 2},
    {"Neucha", {"Estreita", "Narrow", "Estrecha"}, 2},
    {"Gaegu", {"Lápis de cera", "Crayon", "Cera"}, 2},
    {"Architects Daughter", {"Técnica", "Technical", "Técnica"}, 2},
};

/// Três linhas escritas na letra escolhida.
QPixmap sample(const QString& family, const QStringList& lines) {
    const qreal ratio = 2;
    QPixmap out(QSize(620, 128) * ratio);
    out.setDevicePixelRatio(ratio);
    out.fill(Qt::transparent);
    QPainter p(&out);
    p.setRenderHint(QPainter::Antialiasing);
    const int sizes[] = {24, 17, 17};
    int top = 6;
    for (int i = 0; i < lines.size(); ++i) {
        QFont f(family);
        f.setPixelSize(sizes[i]);
        while (f.pixelSize() > 11 && QFontMetrics(f).horizontalAdvance(lines[i]) > 600) f.setPixelSize(f.pixelSize() - 1);
        p.setFont(f);
        p.setPen(i ? theme().ink : theme().coral);
        p.drawText(QRect(4, top, 612, sizes[i] * 2), Qt::AlignLeft | Qt::AlignVCenter, lines[i]);
        top += sizes[i] * 2 + 2;
    }
    return out;
}

}  // namespace

QStringList letterFamilies() {
    QStringList out;
    for (const Letter& letter : all) out << letter.family;
    return out;
}

QString letterName(const QString& family, const ml::Lang& lang) {
    for (const Letter& letter : all)
        if (family == letter.family) return QString::fromStdString(lang.L(letter.name[0], letter.name[1], letter.name[2]));
    return family;
}

void chooseLetter(QWidget* parent, const ml::Lang& lang, const QString& current, std::function<void(const QString&)> chosen) {
    const auto L = [&lang](const char* pt, const char* en, const char* es) { return QString::fromStdString(lang.L(pt, en, es)); };
    QDialog dialog(parent);
    dialog.setWindowTitle(L("Escolher a letra do caderno", "Choose the notebook font", "Elegir la letra del cuaderno"));
    dialog.resize(720, 640);
    auto* layout = new QVBoxLayout(&dialog);
    auto* top = new QHBoxLayout;
    auto* title = new QLabel(L("Escolhe a tua letra", "Choose your handwriting", "Elige tu letra"));
    title->setObjectName("heading");
    auto* ready = new QPushButton(L("Pronto", "Done", "Listo"));
    ready->setObjectName("primary");
    top->addWidget(title);
    top->addStretch();
    top->addWidget(ready);
    layout->addLayout(top);
    QObject::connect(ready, &QPushButton::clicked, &dialog, &QDialog::accept);

    const QStringList lines{L("Função do 2.º grau", "Quadratic function", "Función de 2.º grado"),
                            L("A parábola não toca o eixo: não há solução.", "The parabola misses the axis: there is no solution.",
                              "La parábola no toca el eje: no hay solución."),
                            "0123456789 · f(x) = x + 1"};
    auto pen = std::make_shared<QPointer<QObject>>();

    auto* area = new QScrollArea;
    area->setWidgetResizable(true);
    area->setFrameShape(QFrame::NoFrame);
    auto* page = new QWidget;
    auto* inside = new QVBoxLayout(page);
    const QString groups[] = {L("Cursivas", "Cursive", "Cursivas"), L("Letra de mão", "Handwriting", "Letra a mano"),
                              L("Imprensa", "Print", "Imprenta")};
    auto* holder = new QWidget;
    auto* holding = new QVBoxLayout(holder);
    holding->setContentsMargins(0, 0, 0, 0);
    holder->setFixedHeight(132);
    layout->addWidget(holder);
    auto written = std::make_shared<QPointer<Written>>();
    const auto write = [&dialog, holding, lines, pen, written](const QString& family) {
        delete pen->data();
        delete written->data();
        *pen = new QObject(&dialog);
        *written = new Written(sample(family, lines));
        holding->addWidget(written->data());
        writeInOrder(pen->data(), {written->data()});
    };
    QList<QPushButton*> cards;
    for (int group = 0; group < 3; ++group) {
        auto* heading = new QLabel(groups[group]);
        heading->setObjectName("heading");
        inside->addWidget(heading);
        auto* grid = new QGridLayout;
        grid->setSpacing(8);
        int n = 0;
        for (const Letter& letter : all) {
            if (letter.group != group) continue;
            const QString family = letter.family;
            auto* card = new QPushButton(QString("Aa Çã 123\n") + L(letter.name[0], letter.name[1], letter.name[2]));
            card->setObjectName("lcard");
            card->setCheckable(true);
            card->setChecked(family == current);
            card->setCursor(Qt::PointingHandCursor);
            card->setStyleSheet(QString("font-family: '%1'; font-size: 16px;").arg(family));
            card->setMinimumHeight(74);
            cards << card;
            grid->addWidget(card, n / 3, n % 3);
            ++n;
            QObject::connect(card, &QPushButton::clicked, &dialog, [card, &cards, family, chosen, write] {
                for (QPushButton* other : std::as_const(cards)) other->setChecked(other == card);
                chosen(family);
                write(family);
            });
        }
        inside->addLayout(grid);
    }
    inside->addStretch();
    area->setWidget(page);
    layout->addWidget(area, 1);
    write(current);
    dialog.exec();
}

}  // namespace app
