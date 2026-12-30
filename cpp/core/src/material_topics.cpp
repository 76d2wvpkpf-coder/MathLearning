// O que um tema descrito como dados dá aos separadores Teste, Exemplo e Explorar.
#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "example/common.h"
#include "ml/material.h"

namespace ml::material {
namespace {

bool comma(const Lang& lang) { return lang.code != "en"; }

Env numbers(const std::map<std::string, double>& values) {
    Env env;
    for (const auto& [key, v] : values) env[key] = {v, {}, false};
    return env;
}

bool holds(const std::string& expression, const Env& env) { return evaluate(expression, env).number != 0; }

struct Solved {
    std::string head;
    std::vector<std::string> steps;
    std::vector<std::pair<std::string, std::string>> facts;
    std::optional<Sketch> graph;
};

/// `ratio`: largura a dividir pela altura do desenho, para as figuras não ficarem deformadas.
Solved work(const Topic& topic, const Env& start, const Lang& lang, double ratio) {
    const Env env = environment(start, topic.definitions);
    const bool c = comma(lang);
    for (const auto& [condition, message] : topic.checks)
        if (!holds(condition, env)) throw std::invalid_argument(fill(message, env, c));
    Solved out;
    if (!topic.eq.empty()) out.head = fill("$" + topic.eq + "$", env, c);
    for (const auto& step : topic.steps) out.steps.push_back(fill(step, env, c));
    for (const auto& [name, value] : topic.facts) out.facts.emplace_back(name, fill(value, env, c));
    if (!topic.draw.any) return out;
    const Draw& d = topic.draw;
    const auto n = [&](const std::string& e) { return evaluate(e, env).number; };
    Sketch g;
    for (const auto& s : d.segments) {
        Segment line{n(s[0]), n(s[1]), n(s[2]), n(s[3])};
        line.colour = static_cast<int>(n(s[4]));
        line.pen = 2.5;
        g.segments.push_back(line);
    }
    for (const auto& expression : d.functions)
        g.functions.push_back([expression, env](double x) {
            Env at = env;
            at["x"] = {x, {}, false};
            return evaluate(expression, at).number;
        });
    for (const auto& p : d.points) {
        g.points.emplace_back(n(p[0]), n(p[1]));
        g.labels.push_back(p[2].empty() ? std::string() : fill(p[2], env, c));
    }
    const double x0 = n(d.view[0]), x1 = n(d.view[1]), y0 = n(d.view[2]), y1 = n(d.view[3]);
    g.cx = (x0 + x1) / 2;
    g.cy = (y0 + y1) / 2;
    if (d.square) {
        g.span = std::max(x1 - x0, (y1 - y0) * ratio);
    } else {
        const double k = std::max((x1 - x0) / 1.6, y1 - y0);
        g.span = k * 1.6;
        g.spanY = k;
    }
    out.graph = std::move(g);
    return out;
}

/// Um número como se escreve numa caixa: com «-» e ponto.
std::string box(double v) {
    std::string s = fill("⟨v⟩", Env{{"v", {v, {}, false}}}, false);
    if (s.rfind("−", 0) == 0) s.replace(0, std::string("−").size(), "-");
    return s;
}

std::string between(const Lang& lang, const Input& in) {
    const auto text = [&](double v) { return fill("⟨v⟩", Env{{"v", {v, {}, false}}}, comma(lang)); };
    return lang.L("«" + in.label + "» tem de estar entre " + text(in.min) + " e " + text(in.max) + ".",
                  "«" + in.label + "» must be between " + text(in.min) + " and " + text(in.max) + ".",
                  "«" + in.label + "» tiene que estar entre " + text(in.min) + " y " + text(in.max) + ".");
}

}  // namespace

Question question(const Topic& topic, int kind, std::mt19937& random, const Lang& lang) {
    const Quiz& q = topic.quiz.at(kind);
    const bool c = comma(lang);
    for (int tries = 0; tries < 300; ++tries) {
        Env start;
        for (const Range& r : q.ranges)
            start[r.name] = {static_cast<double>(std::uniform_int_distribution<int>(r.low, r.high)(random)), {}, false};
        const Env env = environment(start, q.definitions);
        if (!q.condition.empty() && !holds(q.condition, env)) continue;
        const std::string right = fill(q.answer, env, c);
        std::vector<std::string> options{right};
        for (const auto& w : q.wrong) {
            const std::string s = fill(w, env, c);
            if (options.size() < 4 && std::find(options.begin(), options.end(), s) == options.end()) options.push_back(s);
        }
        if (options.size() < 4) continue;
        std::shuffle(options.begin(), options.end(), random);
        const int correct = static_cast<int>(std::find(options.begin(), options.end(), right) - options.begin());
        return {fill(q.question, env, c), std::move(options), correct, fill(q.why, env, c), std::nullopt};
    }
    throw std::logic_error("pergunta sem números que sirvam: " + q.question);
}

ExampleForm exampleForm(const Topic& topic) {
    ExampleForm form;
    for (const Input& in : topic.inputs) form.fields.push_back({in.key, in.label, box(in.value)});
    return form;
}

Values randomValues(const Topic& topic, std::mt19937& random, const Lang& lang) {
    Values out;
    for (int tries = 0; tries < 200; ++tries) {
        std::map<std::string, double> v;
        for (const Input& in : topic.inputs) {
            const int count = static_cast<int>(std::floor((in.max - in.min) / in.step)) + 1;
            v[in.key] = in.min + std::uniform_int_distribution<int>(0, count - 1)(random) * in.step;
        }
        try {
            work(topic, numbers(v), lang, 1.65);
        } catch (const std::invalid_argument&) {
            continue;
        }
        for (const auto& [key, value] : v) out[key] = box(value);
        return out;
    }
    for (const Input& in : topic.inputs) out[in.key] = box(in.value);
    return out;
}

Resolution solve(const Topic& topic, const Values& values, const Lang& lang) {
    std::mt19937 unused;
    const detail::Ctx c{unused, lang};
    const std::vector<Field> fields = exampleForm(topic).fields;
    const detail::Input input{c, values, fields};
    std::map<std::string, double> v;
    for (const Input& in : topic.inputs) {
        const double x = input.number(in.key);
        if (x < in.min || x > in.max || (in.step == std::floor(in.step) && x != std::floor(x)))
            throw std::invalid_argument(between(lang, in));
        v[in.key] = x;
    }
    Solved s = work(topic, numbers(v), lang, 1.65);
    return {std::move(s.steps), std::move(s.graph)};
}

LabSpec labSpec(const Topic& topic) {
    LabSpec spec;
    for (const Input& in : topic.inputs) {
        Control c;
        c.key = in.key;
        c.label = in.label;
        c.min = in.min;
        c.max = in.max;
        c.step = in.step;
        c.value = in.value;
        spec.controls.push_back(std::move(c));
    }
    return spec;
}

LabView labView(const Topic& topic, const LabValues& values, const Lang& lang) {
    LabView view;
    try {
        Solved s = work(topic, numbers(values.numbers), lang, 1.65);
        view.head = std::move(s.head);
        view.facts = std::move(s.facts);
        view.foot = "<ol>";
        for (const auto& step : s.steps) view.foot += "<li>" + step + "</li>";
        view.foot += "</ol>";
        if (s.graph) view.graphs.push_back(std::move(*s.graph));
    } catch (const std::invalid_argument& e) {
        view.facts.emplace_back("!", e.what());
    }
    return view;
}

}  // namespace ml::material
