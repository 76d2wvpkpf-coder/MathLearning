#include "ml/material.h"
#include "content.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace app {
namespace {

QJsonObject read(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return {};
    return QJsonDocument::fromJson(file.readAll()).object();
}

}  // namespace

Content::Content(QString directory) : directory_(std::move(directory)) {
    const QJsonObject functions = read(directory_ + "/functions.json");
    for (auto it = functions.begin(); it != functions.end(); ++it) {
        const QJsonObject object = it.value().toObject();
        Function f{object["expression"].toString(), {}};
        for (const auto& value : object["params"].toArray()) {
            const QJsonObject p = value.toObject();
            f.params.push_back({p["name"].toString(), p["min"].toDouble(), p["max"].toDouble(), p["step"].toDouble(1),
                                p["value"].toDouble()});
        }
        functions_.insert(it.key(), f);
    }
}

namespace {

/// Os temas descritos como dados: o campo «materia» de cada tema.
std::vector<ml::material::Topic> material(const QJsonArray& topics) {
    const auto str = [](const QJsonValue& v) {
        return (v.isDouble() ? QString::number(v.toDouble()) : v.toString()).toStdString();
    };
    const auto pairs = [&](const QJsonValue& v) {
        ml::material::Pairs out;
        for (const auto& item : v.toArray()) out.emplace_back(str(item.toArray()[0]), str(item.toArray()[1]));
        return out;
    };
    const auto strings = [&](const QJsonValue& v) {
        std::vector<std::string> out;
        for (const auto& item : v.toArray()) out.push_back(str(item));
        return out;
    };
    std::vector<ml::material::Topic> all;
    for (const auto& value : topics) {
        const QJsonObject m = value.toObject()["materia"].toObject();
        if (m.isEmpty()) continue;
        ml::material::Topic t;
        t.id = str(value.toObject()["id"]);
        t.eq = str(m["eq"]);
        for (const auto& item : m["in"].toArray()) {
            const QJsonArray i = item.toArray();
            t.inputs.push_back({str(i[0]), str(i[1]), i[2].toDouble(), i[3].toDouble(), i[4].toDouble(), i[5].toDouble(1)});
        }
        t.definitions = pairs(m["def"]);
        t.checks = pairs(m["check"]);
        t.facts = pairs(m["facts"]);
        t.steps = strings(m["steps"]);
        if (const QJsonObject d = m["draw"].toObject(); !d.isEmpty()) {
            t.draw.any = true;
            t.draw.square = d["square"].toInt() != 0;
            for (const auto& item : d["seg"].toArray()) {
                const QJsonArray s = item.toArray();
                t.draw.segments.push_back({str(s[0]), str(s[1]), str(s[2]), str(s[3]), s.size() > 4 ? str(s[4]) : "0"});
            }
            t.draw.functions = strings(d["fn"]);
            for (const auto& item : d["pt"].toArray()) {
                const QJsonArray p = item.toArray();
                t.draw.points.push_back({str(p[0]), str(p[1]), str(p[2])});
            }
            for (int i = 0; i < 4; ++i) t.draw.view[i] = str(d["view"].toArray()[i]);
        }
        for (const auto& item : m["quiz"].toArray()) {
            const QJsonObject q = item.toObject();
            ml::material::Quiz quiz;
            for (const auto& range : q["v"].toArray())
                quiz.ranges.push_back({str(range.toArray()[0]), range.toArray()[1].toInt(), range.toArray()[2].toInt()});
            quiz.definitions = pairs(q["def"]);
            quiz.condition = str(q["if"]);
            quiz.question = str(q["q"]);
            quiz.answer = str(q["a"]);
            quiz.why = str(q["why"]);
            quiz.wrong = strings(q["w"]);
            t.quiz.push_back(std::move(quiz));
        }
        all.push_back(std::move(t));
    }
    return all;
}

}  // namespace

bool Content::load(const QString& language) {
    const QJsonArray topics = read(directory_ + "/" + language + ".json")["topics"].toArray();
    const QJsonObject strings = read(directory_ + "/ui.json")[language].toObject();
    if (topics.isEmpty() || strings.isEmpty()) return false;
    topics_.clear();
    for (const auto& value : topics) {
        const QJsonObject t = value.toObject();
        topics_.push_back({t["id"].toString(), t["group"].toString(), t["title"].toString(), t["sub"].toString(),
                           t["intro"].toString(), t["theory"].toString(), t["sym"].toString(), {}});
        for (const auto& y : t["thumb"].toArray()) topics_.back().thumb.push_back(y.toDouble(qQNaN()));
    }
    ml::material::set(material(topics));
    strings_.clear();
    for (auto it = strings.begin(); it != strings.end(); ++it) strings_.insert(it.key(), it.value().toString());
    lang_ = {language.toStdString(), {}, {}};
    const QJsonObject dictionary = read(directory_ + "/dict-" + language + ".json");
    for (auto it = dictionary.begin(); it != dictionary.end(); ++it)
        lang_.dictionary.emplace(it.key().toStdString(), it.value().toString().toStdString());
    return true;
}

QString Content::text(const QString& key, const QMap<QString, QString>& values) const {
    QString out = strings_.value(key, key);
    for (auto it = values.begin(); it != values.end(); ++it) out.replace('{' + it.key() + '}', it.value());
    return out;
}

const Function* Content::function(const QString& topic) const {
    const auto found = functions_.constFind(topic);
    return found == functions_.constEnd() ? nullptr : &found.value();
}

}  // namespace app
