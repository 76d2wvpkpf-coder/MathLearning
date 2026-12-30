#include "ml/inverse.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <set>
#include <vector>

namespace ml {

Branch inverseBranch(const std::string& topic) {
    if (topic == "trigfun") return Branch::Centre;
    static const std::set<std::string> last{"funcao", "grau1", "grau2", "grau3", "polinomios", "modulo",
                                            "exponencial", "logaritmo", "raiz", "racional"};
    return last.count(topic) ? Branch::Last : Branch::None;
}

std::optional<std::pair<double, double>> invertibleBranch(const std::function<double(double)>& f, Branch mode) {
    constexpr double infinity = std::numeric_limits<double>::infinity(), step = .02;
    std::vector<double> turns, breaks;
    int slope = 0;
    std::optional<double> pending;
    double previous = f(-60);
    bool any = false;
    for (int i = 1; i <= 6000; ++i) {
        const double t = -60 + i * step, y = f(t), d = y - previous;
        previous = y;
        const int sign = !std::isfinite(d) || std::fabs(d) < 1e-12 ? 0 : d > 0 ? 1 : -1;
        if (!sign) continue;
        any = true;
        if (!slope) slope = sign;
        else if (sign == slope) {
            if (pending) breaks.push_back(*pending);
            pending.reset();
        }
        // um sinal trocado uma só vez é um salto (assíntota); duas vezes seguidas, a função virou
        else if (!pending) pending = t - step;
        else {
            turns.push_back(*pending);
            slope = sign;
            pending.reset();
        }
    }
    if (!any) return std::nullopt;
    if (mode == Branch::Last) return std::make_pair(turns.empty() ? -infinity : turns.back(), infinity);
    std::vector<double> cuts = turns;
    cuts.insert(cuts.end(), breaks.begin(), breaks.end());
    std::sort(cuts.begin(), cuts.end());
    constexpr double at = .011;
    std::pair<double, double> out{-infinity, infinity};
    for (double c : cuts) {
        if (c < at) out.first = c;
        else if (c > at) {
            out.second = c;
            break;
        }
    }
    return out;
}

}  // namespace ml
