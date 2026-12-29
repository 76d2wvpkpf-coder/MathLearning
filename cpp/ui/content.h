#pragma once
#include <QMap>
#include <QString>
#include <QVector>

#include "ml/lang.h"

namespace app {

struct Topic {
    QString id, group, title, sub, intro, theory, sym;
    QVector<double> thumb;  // f(x) de -6 a 6, para a capa do tema
};

struct Parameter {
    QString name;
    double min = 0, max = 0, step = 1, value = 0;
};

struct Function {
    QString expression;
    QVector<Parameter> params;
};

/// Todos os textos vêm de ficheiros; o código não tem frases em nenhum idioma.
class Content {
public:
    explicit Content(QString directory);
    static QStringList languages() { return {"pt-PT", "pt-BR", "en", "es"}; }

    const QString& directory() const { return directory_; }
    bool load(const QString& language);  // false se faltar um ficheiro
    const QVector<Topic>& topics() const { return topics_; }
    QString text(const QString& key, const QMap<QString, QString>& values = {}) const;
    const Function* function(const QString& topic) const;
    /// O idioma para o que o core escreve (perguntas e resoluções).
    const ml::Lang& lang() const { return lang_; }

private:
    QString directory_;
    QVector<Topic> topics_;
    QMap<QString, QString> strings_;
    QMap<QString, Function> functions_;
    ml::Lang lang_;
};

}  // namespace app
