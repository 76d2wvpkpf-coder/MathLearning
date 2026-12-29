// Peças comuns aos geradores de perguntas (são as de web/core.js: Q, QN, rint…).
#pragma once
#include <algorithm>
#include <cmath>
#include <map>

#include "ml/quiz.h"

namespace ml::detail {

/// O que um gerador tem à mão: o acaso e o idioma.
struct Ctx {
    std::mt19937& random;
    const Lang& lang;

    int rint(int a, int b) const { return std::uniform_int_distribution<int>(a, b)(random); }
    int rnz(int a, int b) const {
        int v = 0;
        while (!v) v = rint(a, b);
        return v;
    }
    template <class T>
    T pick(std::initializer_list<T> list) const { return *(list.begin() + rint(0, static_cast<int>(list.size()) - 1)); }

    std::string tr(const std::string& key, std::initializer_list<std::string> values = {}) const { return lang.tr(key, values); }
    std::string L(const std::string& pt, const std::string& en, const std::string& es) const { return lang.L(pt, en, es); }
    std::string T(double n) const { return lang.T(n); }
    std::string P(double n) const { return lang.P(n); }
    std::string S(double n) const { return lang.S(n); }
    std::string poly(const std::vector<double>& c) const { return lang.poly(c); }

    /// Certa + erradas, sem repetições, até quatro, baralhadas.
    Question Q(std::string text, const std::string& right, const std::vector<std::string>& wrong, std::string why,
               std::optional<Sketch> graph = std::nullopt) const {
        std::vector<std::string> options{right};
        for (const auto& w : wrong)
            if (options.size() < 4 && std::find(options.begin(), options.end(), w) == options.end()) options.push_back(w);
        std::shuffle(options.begin(), options.end(), random);
        const int correct = static_cast<int>(std::find(options.begin(), options.end(), right) - options.begin());
        return {std::move(text), std::move(options), correct, std::move(why), std::move(graph)};
    }
    /// Resposta numérica: completa com números próximos.
    Question QN(std::string text, double right, const std::vector<double>& wrong, std::string why) const {
        const auto cell = [&](double v) { return "$" + T(v) + "$"; };
        std::vector<std::string> all;
        const auto add = [&](double v) {
            const std::string s = cell(v);
            if (std::fabs(v - right) > 1e-9 && all.size() < 3 && std::find(all.begin(), all.end(), s) == all.end()) all.push_back(s);
        };
        for (double w : wrong) add(w);
        for (int k = 1; all.size() < 3; ++k) add(right + k), add(right - k);
        return Q(std::move(text), cell(right), all, std::move(why));
    }
};

using Generator = std::function<Question(const Ctx&)>;
using Bank = std::map<std::string, std::vector<Generator>>;

void addFunctions(Bank& bank);
void addNumbers(Bank& bank);
void addAlgebra(Bank& bank);
void addDiscrete(Bank& bank);
void addProgramming(Bank& bank);

inline std::string num(int v) { return std::to_string(v); }
inline std::string num(long long v) { return std::to_string(v); }

}  // namespace ml::detail
