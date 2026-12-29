#pragma once
#include <map>
#include <optional>
#include <random>
#include <string>
#include <vector>

#include "ml/lang.h"
#include "ml/quiz.h"

namespace ml {

/// Uma caixa a preencher no separador «Exemplo».
struct Field {
    std::string key, label, value;
    bool wide = false;  // expressões e listas
};

struct Preset {
    std::string label;
    std::map<std::string, std::string> values;
};

/// A resolução passo a passo: cada passo é HTML com $…$.
struct Resolution {
    std::vector<std::string> steps;
    std::optional<Sketch> graph{};
};

struct ExampleForm {
    std::vector<Field> fields;
    std::vector<Preset> presets;
};

using Values = std::map<std::string, std::string>;

bool hasExample(const std::string& topic);
ExampleForm exampleForm(const std::string& topic, const Lang& lang);
/// Valores ao acaso que dão um exemplo com sentido.
Values randomValues(const std::string& topic, std::mt19937& random, const Lang& lang);
/// Lança std::invalid_argument, com a mensagem já traduzida, se os valores não servirem.
Resolution solve(const std::string& topic, const Values& values, const Lang& lang);

}  // namespace ml
