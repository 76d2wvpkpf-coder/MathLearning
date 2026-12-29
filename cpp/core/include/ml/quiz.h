#pragma once
#include <map>
#include <random>
#include <string>
#include <vector>

namespace ml {

/// Uma pergunta sem texto: a interface junta-lhe a frase no idioma escolhido.
struct Question {
    std::string key;                            // chave da frase em content/ui.json
    std::map<std::string, std::string> values;  // o que substitui cada {nome}
    std::vector<std::string> options;           // baralhadas, sem repetições
    int correct = 0;
};

bool hasQuiz(const std::string& topic);
Question makeQuestion(const std::string& topic, std::mt19937& random);

}  // namespace ml
