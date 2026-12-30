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

#include "speaking.h"
#include "content.h"
#include "copying.h"
#include "calculatorview.h"
#include "mainwindow.h"
#include "explore.h"
#include "mathtext.h"
#include "ml/cas.h"
#include "ml/example.h"
#include "ml/lab.h"
#include "ml/quiz.h"
#include "ml/tools.h"
#include "theme.h"

namespace {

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
        // as perguntas geradas: todas as fórmulas se desenham e todas as frases têm tradução
        std::mt19937 random(1);
        for (const app::Topic& topic : content.topics()) {
            const std::string id = topic.id.toStdString();
            for (int kind = 0; kind < ml::questionKinds(id); ++kind)
                for (int i = 0; i < 6; ++i) {
                    const ml::Question q = ml::makeQuestion(id, kind, random, content.lang());
                    QString all = QString::fromStdString(q.text + " " + q.why);
                    for (const auto& option : q.options) all += " " + QString::fromStdString(option);
                    page.setContent(all, &errors);
                    if (all.contains(QChar(0x27E8))) errors << "por preencher: " + all;
                }
        }
        // os exemplos: com os valores iniciais, os predefinidos e outros ao acaso
        for (const app::Topic& topic : content.topics()) {
            const std::string id = topic.id.toStdString();
            if (!ml::hasExample(id)) continue;
            const ml::ExampleForm form = ml::exampleForm(id, content.lang());
            std::vector<ml::Values> cases(1);
            for (const ml::Field& f : form.fields) cases[0][f.key] = f.value;
            for (const ml::Preset& p : form.presets) cases.push_back(p.values);
            for (int i = 0; i < 25; ++i) cases.push_back(ml::randomValues(id, random, content.lang()));
            for (const ml::Values& values : cases) {
                try {
                    QString all;
                    for (const std::string& step : ml::solve(id, values, content.lang()).steps) all += QString::fromStdString(step) + ' ';
                    page.setContent(all, &errors);
                    if (all.contains(QChar(0x27E8))) errors << "por preencher: " + all;
                } catch (const std::invalid_argument& complaint) {
                    // ao acaso pode sair um caso que o tema recusa (det = 0 não; a = 0 sim)
                    if (&values == &cases[0]) errors << topic.id + ": " + complaint.what();
                }
            }
        }
        // «Calcular expressão»: cada tipo de entrada, com todos os passos desenhados
        for (const std::vector<std::string>& input : std::vector<std::vector<std::string>>{
                 {"x² − 2x − 3"}, {"x² − 2x + 5 = 0"}, {"x³ − 2x² − 5x + 6"}, {"(x + 1)/(x − 2)"}, {"(x² − 1)/(x − 1)"},
                 {"(x² + 1)/(x − 1)"}, {"|2x − 3| = 5"}, {"|x − 1|"}, {"3·2^(x) − 1 = 23"}, {"ln(x − 1) = 2"}, {"√(x + 4)"},
                 {"sin(x) = 1/2"}, {"tan(x)"}, {"e^x"}, {"ln(x)"}, {"sinh(x)"}, {"x^x"}, {"sin(x^2)/x"}, {"x^4 − 5x² + 4 = 0"},
                 {"x^3 − x − 1 = 0"}, {"cos(x) = x"}, {"(x − 1)(x + 2) = 0"}, {"x = x"}, {"1 = 2"}, {"sin(x) = 2"},
                 {"x² − 4 ≤ 0"}, {"(x − 2)/(x + 1) > 0"}, {"sin(x) > 0"}, {"(2 + 3)² × 4 − √(81)"}, {"C(5; 2) + 4!"},
                 {"d/dx(x³ − 3x)"}, {"d/dx(x·sin(x)/(x² + 1))"}, {"d/dx(x^x + √(x) + cot(x) + acos(x))"}, {"int(x·e^x)"},
                 {"int(sin(x)² + 1/x + √(x))"}, {"int(x²; 0; 2)"}, {"int(e^(−x²); 0; 1)"}, {"lim(sin(x)/x; 0)"}, {"lim(1/x; 0)"},
                 {"lim(1/x²; 0)"}, {"lim((2x² + 1)/(x² − 3); ∞)"}, {"lim((1 + 1/x)^x; ∞)"}, {"lim(sin(x); ∞)"},
                 {"lim(√(x); 0-)"}, {"sum(n²; 1; 5)"}, {"sum(n; 1; 100)"}, {"sum(1/2^n; 1; ∞)"}, {"sum(2^n; 1; ∞)"},
                 {"sum(1/n; 1; ∞)"}, {"sum(1/n²; 1; ∞)"}, {"sum(n; 1; ∞)"}, {"sum(n; 5; 1)"}, {"(2 + 3i)·(1 − i)"},
                 {"x² + 2x + i = 0"}, {"i·x = 1"}, {"sin(x)", "x/2"}, {"x²", "x + 2", "x = 1"}}) {
            try {
                const ml::Calculation r = ml::calculate(input, content.lang());
                QString all = QString::fromStdString(r.answer + " " + r.note);
                for (const ml::Section& s : r.sections)
                    for (const std::string& step : s.steps) all += " " + QString::fromStdString(s.title + " " + step);
                page.setContent(all, &errors);
                if (all.contains(QChar(0x27E8))) errors << "por preencher: " + all;
                page.setContent("$" + QString::fromStdString(ml::previewLatex(input[0], content.lang())) + "$", &errors);
            } catch (const std::exception& complaint) {
                errors << QString::fromStdString(input[0]) + ": " + complaint.what();
            }
        }
        // as queixas também têm de estar traduzidas
        for (const char* wrong : {"", "2+", "y + 1", "x = = 2", "= 2", "int(x; 0)", "lim(x)", "sum(n)", "d/dx()", "log_1(x)", "sin", "C(5)",
                                  "int(x; x; 2)", "sum(n; 0,5; 2)", "1/0", "x! + 1", "d/dx(x!)", "int(x^x)", "x + int(x)", "abc", "(x",
                                  "sin(i)", "i > 1", "i·x³ = 1", "int(1/x; −1; 1)", "sum(1/(n − 3); 1; 5)"})
            try {
                ml::calculate({wrong}, content.lang());
            } catch (const std::invalid_argument&) {
            }
        delete app::makeCalculator(content);  // os textos do ecrã
        // os laboratórios: cada botão carregado e cada cursor nos extremos
        std::mt19937 dice(1);
        for (const app::Topic& topic : content.topics()) {
            const std::string id = topic.id.toStdString();
            const auto spec = ml::labSpec(id, content.lang());
            delete app::makeExplore(content, topic.id);
            if (!spec) continue;
            const auto draw = [&](const ml::LabValues& values) {
                const ml::LabView view = ml::labView(id, values, content.lang());
                QString all = QString::fromStdString(view.head + " " + view.foot);
                for (const auto& [name, value] : view.facts) all += " " + QString::fromStdString(name + " " + value);
                page.setContent(all, &errors);
                if (all.contains(QChar(0x27E8))) errors << "por preencher: " + all;
            };
            ml::LabValues values = ml::labStart(*spec);
            draw(values);
            for (const ml::Control& control : spec->controls) {
                if (control.kind == ml::Control::Kind::Slider)
                    for (const double v : {control.min, control.max}) {
                        ml::LabValues other = values;
                        other.numbers[control.key] = v;
                        draw(other);
                    }
                for (const ml::Button& button : control.buttons)
                    if (!button.id.empty())
                        for (int times = 0; times < 3; ++times) {
                            ml::labPress(id, button.id, values, dice);
                            draw(values);
                        }
            }
            if (id == "assembly")
                for (const char* wrong : {"mov x9, #1", "b nada", "salta", "ciclo: b ciclo", "mov x0, #9\nlsl x0, x0, #62"}) {
                    values.texts["code"] = wrong;
                    values.numbers["steps"] = 2000;
                    draw(values);
                }
            if (id == "estatistica")
                for (const char* data : {"1", "a b", "1,5; 2,5; 100", "-3 -3 4 4"}) {
                    values.texts["data"] = data;
                    draw(values);
                }
        }
        // os separadores de polinómios, matrizes e vetores, operação a operação
        const auto draw = [&](auto work) {
            try {
                const ml::Calculation r = work();
                QString all = QString::fromStdString(r.answer);
                for (const ml::Section& s : r.sections)
                    for (const std::string& step : s.steps) all += " " + QString::fromStdString(step);
                page.setContent(all, &errors);
                if (all.contains(QChar(0x27E8))) errors << "por preencher: " + all;
            } catch (const std::invalid_argument&) {  // queixas esperadas (matriz não quadrada…); têm de estar traduzidas
            }
        };
        for (const char* op : {"sum", "dif", "mul", "div", "roots", "val", "der"}) {
            draw([&] { return ml::polynomialTool(op, "x³ − 2x² − 5x + 6", "x − 1", "1/2", content.lang()); });
            draw([&] { return ml::polynomialTool(op, "2x^4 − 3x² + x", "x^2 + 1", "−2", content.lang()); });
        }
        draw([&] { return ml::polynomialTool("roots", "x^5 − x − 1", "", "", content.lang()); });
        const ml::Cells m3{{"2", "1", "-1"}, {"-3", "-1", "2"}, {"-2", "1", "2"}}, m2{{"1/2", "3"}, {"0", "-4"}}, flat{{"1", "2"}, {"2", "4"}};
        for (const char* op : {"sum", "dif", "mul", "k", "t", "det", "inv", "rank", "sys"}) {
            draw([&] { return ml::matrixTool(op, m3, m3, {"8", "-11", "-3"}, "2", content.lang()); });
            draw([&] { return ml::matrixTool(op, m2, m2, {"1", "2"}, "-1/3", content.lang()); });
            draw([&] { return ml::matrixTool(op, flat, flat, {"1", "3"}, "2", content.lang()); });
            draw([&] { return ml::matrixTool(op, {{"1", "2", "3"}, {"0", "0", "0"}}, {{"1", "2", "3"}, {"4", "5", "6"}}, {"1", "0"}, "2", content.lang()) ; });
            if (std::string(op) != "rank") continue;
            draw([&] { return ml::matrixTool(op, {{"0"}}, {{"0"}}, {"0"}, "2", content.lang()); });
        }
        for (const char* op : {"sum", "dif", "k", "dot", "cross", "norm", "ang", "proj"}) {
            draw([&] { return ml::vectorTool(op, {"3", "1"}, {"1", "2"}, "2", content.lang()); });
            draw([&] { return ml::vectorTool(op, {"1", "0", "2"}, {"-2", "5", "1"}, "1/2", content.lang()); });
            draw([&] { return ml::vectorTool(op, {"0", "0"}, {"0", "0"}, "x", content.lang()); });
        }
        for (const std::string& key : content.lang().missing) errors << language + " sem tradução: " + QString::fromStdString(key);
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
    // lê-se antes de pôr a nossa paleta: diz se o sistema está em modo escuro
    const bool darkSystem = application.palette().color(QPalette::Window).lightness() < 128;

    QCommandLineParser options;
    options.addOptions({{"check-formulas", "Verifica as fórmulas"}, {"screenshot", "Guarda uma imagem", "ficheiro"},
                        {"topic", "Tema", "id"}, {"tab", "Separador", "n", "0"}, {"lang", "Idioma", "xx"}, {"night", "Papel da noite"}});
    options.process(application);

#ifdef Q_OS_MACOS
    const QString base = QCoreApplication::applicationDirPath() + "/../Resources";
#else
    const QString base = QCoreApplication::applicationDirPath();
#endif
    useBundledFonts(base + "/content/fonts");
    app::MathText::initialise(base + "/res");
    app::applyTheme(false);
    app::Content content(base + "/content");
    if (options.isSet("check-formulas")) return checkFormulas(content);

    QString language = options.isSet("lang") ? options.value("lang")
                                             : QSettings().value("language", systemLanguage()).toString();
    if (!content.load(language)) language = "en";
    if (!content.load(language)) return 1;  // falta a pasta content

    app::applyTheme(options.isSet("night") || QSettings().value("night", darkSystem).toBool());
    app::MainWindow window(content, language);
    app::installCopying(content);
    app::installSpeaking(language);
    window.show();
    if (options.isSet("topic")) window.open(options.value("topic"), options.value("tab").toInt());
    if (options.isSet("screenshot"))
        QTimer::singleShot(2800, &window, [&] {
            window.grab().save(options.value("screenshot"));
            application.quit();
        });
    return application.exec();
}
