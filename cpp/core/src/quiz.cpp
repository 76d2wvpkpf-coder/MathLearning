#include "ml/quiz.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <stdexcept>

#include "ml/boolean.h"
#include "ml/combinatorics.h"

namespace ml {
namespace {

int roll(std::mt19937& r, int low, int high) { return std::uniform_int_distribution<int>(low, high)(r); }

/// Junta a resposta certa a até três erradas, sem repetir, e baralha.
Question finish(std::string key, std::map<std::string, std::string> values, long long right,
                const std::vector<long long>& wrong, std::mt19937& random) {
    Question q{std::move(key), std::move(values), {std::to_string(right)}, 0};
    auto add = [&](long long v) {
        const std::string text = std::to_string(v);
        if (q.options.size() < 4 && std::find(q.options.begin(), q.options.end(), text) == q.options.end())
            q.options.push_back(text);
    };
    for (long long w : wrong) add(w);
    for (long long step = 1; q.options.size() < 4; ++step) add(right + step);
    std::shuffle(q.options.begin(), q.options.end(), random);
    q.correct = static_cast<int>(std::find(q.options.begin(), q.options.end(), std::to_string(right)) - q.options.begin());
    return q;
}

using Generator = std::function<Question(std::mt19937&)>;

const std::map<std::string, std::vector<Generator>>& generators() {
    static const std::map<std::string, std::vector<Generator>> all = {
        {"grau1",
         {[](std::mt19937& r) {
             const int a = roll(r, 2, 9), b = roll(r, 1, 9), x = roll(r, 2, 9);
             return finish("linear", {{"a", std::to_string(a)}, {"b", std::to_string(b)}, {"x", std::to_string(x)}},
                           a * x + b, {a + x + b, a * (x + b), a * x - b}, r);
         }}},
        {"grau2",
         {[](std::mt19937& r) {
             const int p = roll(r, 1, 6), q = roll(r, p + 1, 9);
             return finish("roots", {{"s", std::to_string(p + q)}, {"p", std::to_string(p * q)}}, q,
                           {p + q, p * q, q + 1}, r);
         }}},
        {"contagem",
         {[](std::mt19937& r) {
             const int n = roll(r, 3, 7);
             return finish("permutations", {{"n", std::to_string(n)}}, static_cast<long long>(factorial(n)),
                           {n * n, 2 * n, static_cast<long long>(factorial(n - 1))}, r);
         }}},
        {"arranjos",
         {[](std::mt19937& r) {
              const int n = roll(r, 5, 9), k = roll(r, 2, 3);
              return finish("combinations", {{"n", std::to_string(n)}, {"k", std::to_string(k)}},
                            static_cast<long long>(combinations(n, k)),
                            {static_cast<long long>(arrangements(n, k)), n * k, n + k}, r);
          },
          [](std::mt19937& r) {
              const int n = roll(r, 5, 9), k = roll(r, 2, 3);
              return finish("arrangements", {{"n", std::to_string(n)}, {"k", std::to_string(k)}},
                            static_cast<long long>(arrangements(n, k)),
                            {static_cast<long long>(combinations(n, k)), n * k,
                             static_cast<long long>(std::llround(std::pow(n, k)))}, r);
          }}},
        {"booleana",
         {[](std::mt19937& r) {
             const int n = roll(r, 2, 6);
             return finish("rows", {{"n", std::to_string(n)}}, 1 << n, {2 * n, n * n, n + 2}, r);
         }}},
    };
    return all;
}

}  // namespace

bool hasQuiz(const std::string& topic) { return generators().count(topic) > 0; }

Question makeQuestion(const std::string& topic, std::mt19937& random) {
    const auto found = generators().find(topic);
    if (found == generators().end()) throw std::invalid_argument("tema sem teste: " + topic);
    const auto& list = found->second;
    return list[roll(random, 0, static_cast<int>(list.size()) - 1)](random);
}

}  // namespace ml
