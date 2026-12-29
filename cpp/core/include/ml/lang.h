#pragma once
#include <initializer_list>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace ml {

/// O idioma em que o core escreve perguntas e resoluções.
/// As frases-chave são as mesmas da versão web (em português de Portugal) e as traduções
/// vêm do mesmo sítio (web/i18n), para se corrigirem uma só vez.
struct Lang {
    std::string code = "pt-PT";
    std::map<std::string, std::string> dictionary;
    mutable std::set<std::string> missing;  // chaves sem tradução (para os testes)

    /// Traduz `key` e troca cada ⟨n⟩ pelo argumento n.
    std::string tr(const std::string& key, std::initializer_list<std::string> values = {}) const;
    /// Frases dadas em três línguas; o português do Brasil deriva do de Portugal.
    std::string L(const std::string& pt, const std::string& en, const std::string& es) const;

    /// Número com a vírgula ou o ponto do idioma, sem zeros a mais.
    std::string fmt(double n, int decimals = 3) const;
    std::string T(double n, int decimals = 3) const;  // para LaTeX
    std::string P(double n) const;                    // entre parênteses se negativo
    std::string S(double n) const;                    // "+ 3" ou "- 3"
    std::string frac(int p, int q) const;
    std::string poly(const std::vector<double>& coefficients, const std::string& x = "x") const;
    std::string complex(double a, double b) const;  // a + bi
    std::string matrix(const std::vector<std::vector<double>>& rows) const;
};

}  // namespace ml
