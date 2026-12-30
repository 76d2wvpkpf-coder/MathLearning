// O separador «Explorar» dos temas que não são só «uma função com parâmetros»
// (o equivalente aos laboratórios de web/*.js). Cada vista é calculada a partir dos valores
// dos controlos; a interface só desenha o que aqui se decide.
#pragma once
#include <map>
#include <optional>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "ml/lang.h"
#include "ml/quiz.h"

namespace ml {

struct Button {
    std::string id;  // vazio: é só um rótulo
    std::string label;
};

struct Control {
    enum class Kind { Slider, Text, Code, Buttons };
    Kind kind = Kind::Slider;
    std::string key, label;
    double min = 0, max = 0, step = 1, value = 0;  // Slider
    bool animate = false;                          // Slider com um botão que o faz correr
    std::string text;                              // Text e Code: o que lá está ao início
    std::vector<Button> buttons{};
    int columns = 0;  // Buttons: quantos por linha
};

struct LabSpec {
    std::string intro;
    std::vector<Control> controls;
};

struct LabValues {
    std::map<std::string, double> numbers;
    std::map<std::string, std::string> texts;
};

struct LabView {
    std::string head;  // fórmula ou texto, em HTML com $…$
    std::vector<Sketch> graphs;
    std::vector<std::pair<std::string, std::string>> facts;
    std::string foot;                             // tabelas, listas, código
    std::map<std::string, std::string> captions;  // rótulos de botões que mudam
};

/// Os controlos do tema, ou nada se o tema não tiver laboratório aqui.
std::optional<LabSpec> labSpec(const std::string& topic, const Lang& lang);
/// Os valores iniciais dos controlos.
LabValues labStart(const LabSpec& spec);
LabView labView(const std::string& topic, const LabValues& values, const Lang& lang);
/// O que um botão faz aos valores.
void labPress(const std::string& topic, const std::string& button, LabValues& values, std::mt19937& random);

}  // namespace ml
