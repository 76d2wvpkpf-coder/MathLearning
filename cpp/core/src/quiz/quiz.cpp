#include "ml/quiz.h"

#include <set>
#include <stdexcept>

#include "common.h"
#include "ml/material.h"

namespace ml {
namespace {

const detail::Bank& bank() {
    static const detail::Bank all = [] {
        detail::Bank b;
        detail::addFunctions(b);
        detail::addNumbers(b);
        detail::addAlgebra(b);
        detail::addDiscrete(b);
        detail::addProgramming(b);
        return b;
    }();
    return all;
}

}  // namespace

bool hasQuiz(const std::string& topic) { return material::find(topic) || bank().count(topic) > 0; }

int questionKinds(const std::string& topic) {
    if (const auto* t = material::find(topic)) return static_cast<int>(t->quiz.size());
    const auto found = bank().find(topic);
    return found == bank().end() ? 0 : static_cast<int>(found->second.size());
}

Question makeQuestion(const std::string& topic, int kind, std::mt19937& random, const Lang& lang) {
    if (const auto* t = material::find(topic)) return material::question(*t, kind, random, lang);
    const auto found = bank().find(topic);
    if (found == bank().end()) throw std::invalid_argument("tema sem teste: " + topic);
    return found->second.at(kind)(detail::Ctx{random, lang});
}

std::vector<Question> makeTest(const std::string& topic, int count, std::mt19937& random, const Lang& lang) {
    std::vector<Question> list;
    std::vector<int> bag;
    std::set<std::string> seen;
    for (int tries = 0; static_cast<int>(list.size()) < count && tries < 200 && hasQuiz(topic); ++tries) {
        if (bag.empty()) {
            for (int i = 0; i < questionKinds(topic); ++i) bag.push_back(i);
            std::shuffle(bag.begin(), bag.end(), random);
        }
        Question q = makeQuestion(topic, bag.back(), random, lang);
        bag.pop_back();
        if (seen.insert(q.text + (q.graph ? q.options[q.correct] : "")).second) list.push_back(std::move(q));
    }
    return list;
}

std::vector<Question> makeGeneralTest(int count, std::vector<std::string> topics, std::mt19937& random, const Lang& lang) {
    std::shuffle(topics.begin(), topics.end(), random);
    std::vector<Question> list;
    for (const std::string& topic : topics) {
        if (static_cast<int>(list.size()) >= count) break;
        if (!hasQuiz(topic)) continue;
        std::uniform_int_distribution<int> kind(0, questionKinds(topic) - 1);
        list.push_back(makeQuestion(topic, kind(random), random, lang));
    }
    return list;
}

}  // namespace ml
