// Arranque da aplicação. Opções úteis para testar:
//   --check-formulas                 desenha todas as fórmulas nos 4 idiomas e sai
//   --screenshot f.png [--topic id] [--tab n] [--lang xx]
#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QFontDatabase>
#include <QLocale>
#include <QSettings>
#include <QTextStream>
#include <QTimer>

#include "content.h"
#include "mainwindow.h"
#include "mathtext.h"

namespace {

/// A aplicação é sempre papel claro. Sem uma paleta própria, o modo escuro do sistema
/// pinta o texto de branco e ele desaparece no papel.
void usePaperPalette() {
    const QColor ink("#1d2b53"), paper("#fdfaf3");
    QPalette palette;
    for (const auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText, QPalette::ToolTipText})
        palette.setColor(role, ink);
    for (const auto role : {QPalette::Window, QPalette::Base, QPalette::Button, QPalette::ToolTipBase})
        palette.setColor(role, paper);
    palette.setColor(QPalette::AlternateBase, QColor("#efe6d0"));
    palette.setColor(QPalette::PlaceholderText, QColor("#7a809a"));
    palette.setColor(QPalette::Highlight, QColor("#ffe566"));
    palette.setColor(QPalette::HighlightedText, ink);
    for (const auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText})
        palette.setColor(QPalette::Disabled, role, QColor("#7a809a"));
    QApplication::setPalette(palette);
}

/// Os tipos de letra vão com a aplicação, para ela ter o mesmo aspeto em todos os sistemas.
/// Os tamanhos são em píxeis porque o «ponto» não vale o mesmo no Mac e no Windows.
void useBundledFonts(const QString& directory) {
    for (const QString& file : QDir(directory).entryList({"*.ttf"}))
        QFontDatabase::addApplicationFont(directory + '/' + file);
    QFont font;
    font.setFamilies({"Delius", "DejaVu Sans"});  // o DejaVu tem os símbolos que faltam ao Delius
    font.setPixelSize(15);
    QApplication::setFont(font);
}

QString systemLanguage() {
    const QString name = QLocale::system().name();  // ex.: pt_BR
    if (name.startsWith("pt_BR")) return "pt-BR";
    if (name.startsWith("pt")) return "pt-PT";
    if (name.startsWith("es")) return "es";
    return "en";
}

int checkFormulas(app::Content& content) {
    app::MathText page;
    QStringList errors;
    int topics = 0;
    for (const QString& language : app::Content::languages()) {
        if (!content.load(language)) return 1;
        for (const app::Topic& topic : content.topics()) {
            page.setContent(topic.intro, &errors);
            page.setContent(topic.theory, &errors);
            ++topics;
        }
    }
    errors.removeDuplicates();
    QTextStream out(stdout);
    for (const QString& formula : errors) out << "falhou: " << formula << '\n';
    out << topics << " páginas verificadas, " << errors.size() << " fórmulas com erro\n";
    return errors.isEmpty() ? 0 : 1;
}

}  // namespace

int main(int argc, char* argv[]) {
    QApplication application(argc, argv);
    application.setOrganizationName("MathLearning");
    application.setApplicationName("MathLearning");
    application.setStyle("Fusion");  // o mesmo aspeto no Windows e no Linux
    usePaperPalette();

    QCommandLineParser options;
    options.addOptions({{"check-formulas", "Verifica as fórmulas"}, {"screenshot", "Guarda uma imagem", "ficheiro"},
                        {"topic", "Tema", "id"}, {"tab", "Separador", "n", "0"}, {"lang", "Idioma", "xx"}});
    options.process(application);

#ifdef Q_OS_MACOS
    const QString base = QCoreApplication::applicationDirPath() + "/../Resources";
#else
    const QString base = QCoreApplication::applicationDirPath();
#endif
    useBundledFonts(base + "/content/fonts");
    app::MathText::initialise(base + "/res");
    app::Content content(base + "/content");
    if (options.isSet("check-formulas")) return checkFormulas(content);

    QString language = options.isSet("lang") ? options.value("lang")
                                             : QSettings().value("language", systemLanguage()).toString();
    if (!content.load(language)) language = "en";
    if (!content.load(language)) return 1;  // falta a pasta content

    app::MainWindow window(content, language);
    window.show();
    if (options.isSet("topic")) window.open(options.value("topic"), options.value("tab").toInt());
    if (options.isSet("screenshot"))
        QTimer::singleShot(500, &window, [&] {
            window.grab().save(options.value("screenshot"));
            application.quit();
        });
    return application.exec();
}
