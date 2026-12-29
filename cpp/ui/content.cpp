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
