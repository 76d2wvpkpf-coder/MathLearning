// Porte de web/analise.js (as duas têm de dar os mesmos números).
#include "ml/analysis.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace ml {
namespace {

using Function = std::function<double(double)>;

template <class Better>
double golden(const Function& f, double a, double b, Better better) {
    const double k = (std::sqrt(5.0) - 1) / 2;
    for (int i = 0; i < 60; ++i) {
        const double c = b - k * (b - a), d = a + k * (b - a);
        if (better(f(c), f(d))) b = d;
        else a = c;
    }
    return (a + b) / 2;
}

double snap(double v) {
    if (std::fabs(v) < 1e-7) return 0;
    const double whole = std::floor(v + .5);
    return std::fabs(v - whole) < 1e-6 ? whole : v;
}

double roundTo(double v, double scale) { return std::floor(v * scale + .5) / scale; }
int sign(double v) { return v > 0 ? 1 : v < 0 ? -1 : 0; }

double bisect(const Function& f, double p, double q) {
    for (int k = 0; k < 60; ++k) {
        const double m = (p + q) / 2;
        if (f(p) * f(m) <= 0) q = m;
        else p = m;
    }
    return (p + q) / 2;
}

}  // namespace

double slope(const Function& f, double x) { return (f(x + 1e-5) - f(x - 1e-5)) / 2e-5; }

Analysis analyse(const Function& f, double a, double b, int n) {
    const double step = (b - a) / n, infinity = std::numeric_limits<double>::infinity();
    std::vector<double> xs(n + 1), ys(n + 1);
    for (int i = 0; i <= n; ++i) xs[i] = a + i * step, ys[i] = f(xs[i]);
    Analysis out;
    out.low = infinity, out.high = -infinity;
    const auto addPole = [&](double x) {
        x = snap(x);
        for (const double p : out.poles)
            if (std::fabs(p - x) < step * 1.5) return;
        out.poles.push_back(x);
    };
    // onde a função deixa (ou passa) a existir
    const auto edge = [&](double inside, double outside) {
        for (int i = 0; i < 60; ++i) {
            const double m = (inside + outside) / 2;
            if (std::isfinite(f(m))) inside = m;
            else outside = m;
        }
        return inside;
    };
    Analysis::Pairs pieces;
    std::optional<double> start;
    for (int i = 0; i <= n; ++i) {
        const bool ok = std::isfinite(ys[i]);
        if (ok && !start) start = i == 0 ? a : edge(xs[i], xs[i - 1]);
        if (!ok && start) pieces.push_back({*start, edge(xs[i - 1], xs[i])}), start.reset();
    }
    if (start) pieces.push_back({*start, b});
    // um salto para o infinito entre duas amostras é uma assíntota vertical
    for (const auto& [lo, hi] : pieces) {
        for (const double x : {lo, hi})
            if (x > a && x < b && std::fabs(f(x)) > 1e4) addPole(x);
        for (int i = 1; i < n; ++i) {
            if (xs[i] <= lo || xs[i] >= hi || !std::isfinite(ys[i - 1]) || !std::isfinite(ys[i + 1])) continue;
            const double h = std::fabs(ys[i]);
            if (h > 20 && h >= std::fabs(ys[i - 1]) && h >= std::fabs(ys[i + 1])) {
                const double top = golden(f, xs[i - 1], xs[i + 1], [](double p, double q) { return std::fabs(p) > std::fabs(q) || !std::isfinite(p); });
                if (!(std::fabs(f(top)) < 1e6)) addPole(top);
            }
        }
        for (int i = 0; i < n; ++i) {
            if (xs[i] < lo || xs[i + 1] > hi || !(ys[i] * ys[i + 1] < 0)) continue;
            const double x = bisect(f, xs[i], xs[i + 1]);
            if (!(std::fabs(f(x)) < 1e6)) addPole(x);
        }
    }
    // na ponta do domínio a função pode disparar para o infinito (como o logaritmo)
    for (const auto& [lo, hi] : pieces)
        for (const auto& [x, d] : {std::pair{lo, 1.0}, std::pair{hi, -1.0}}) {
            if (x <= a || x >= b) continue;
            const double u = f(x + d * 1e-3), v = f(x + d * 1e-6), w = f(x + d * 1e-9);
            if (std::fabs(w - v) > 1 && std::fabs(w - v) >= .9 * std::fabs(v - u)) addPole(std::fabs(x) < 1e-7 ? 0 : x);
        }
    // os troços contínuos: o domínio partido nas assíntotas
    std::sort(out.poles.begin(), out.poles.end());
    for (const auto& [lo, hi] : pieces) {
        double from = lo;
        for (const double p : out.poles) {
            if (p < lo - step || p > hi + step) continue;
            if (p - from > step / 2) out.domain.push_back({from, p, from != lo, true});
            from = p;
        }
        if (hi - from > step / 2) out.domain.push_back({from, hi, from != lo, false});
    }
    const auto addZero = [&](double x) {
        x = snap(x);
        for (const double z : out.zeros)
            if (std::fabs(z - x) < step * 2) return;
        out.zeros.push_back(x);
    };
    for (const auto& [lo, hi, leftPole, rightPole] : out.domain) {
        const double gap = step * 1e-3, l = leftPole ? lo + gap : lo, r = rightPole ? hi - gap : hi;
        const int m = std::max(8, static_cast<int>(std::ceil((r - l) / step)));
        const double d = (r - l) / m;
        std::vector<double> px(m + 1), py(m + 1);
        for (int i = 0; i <= m; ++i) px[i] = i == m ? r : l + i * d, py[i] = f(px[i]);
        for (const double y : py)
            if (std::isfinite(y)) out.low = std::min(out.low, y), out.high = std::max(out.high, y);
        // crescer, decrescer ou constante, e os pontos onde muda
        std::vector<int> trends(m);
        for (int i = 0; i < m; ++i) {
            const double diff = py[i + 1] - py[i];
            trends[i] = std::fabs(diff) <= 1e-10 * (1 + std::fabs(py[i])) ? 0 : sign(diff);
        }
        // duas amostras à mesma altura, uma de cada lado de um extremo, não são um troço constante
        for (int i = 1; i + 1 < m; ++i)
            if (!trends[i] && trends[i - 1] && trends[i + 1]) trends[i] = trends[i - 1];
        double begin = l;
        int now = trends[0];
        const auto close = [&](double end) { (now > 0 ? out.rising : now < 0 ? out.falling : out.flat).push_back({snap(begin), snap(end)}); };
        for (int i = 1; i < m; ++i) {
            const int next = trends[i];
            if (next == now) continue;
            double at = px[i];
            if (now && next) {
                const bool top = now > 0;
                at = snap(golden(f, px[std::max(0, i - 2)], px[i + 1], [top](double p, double q) { return top ? p > q : p < q; }));
                (top ? out.maxima : out.minima).push_back({at, f(at)});
            }
            close(at);
            begin = at;
            now = next;
        }
        close(r);
        // zeros: onde muda de sinal, e onde só toca no eixo
        for (int i = 0; i <= m; ++i) {
            if (py[i] == 0 && (i == 0 || py[i - 1] != 0) && (i == m || py[i + 1] != 0)) addZero(px[i]);
            if (i < m && py[i] * py[i + 1] < 0) addZero(bisect(f, px[i], px[i + 1]));
        }
        if (!leftPole && lo > a && std::fabs(f(lo)) < 1e-6) addZero(lo);
        for (const auto* found : {&out.maxima, &out.minima})
            for (const auto& [x, y] : *found)
                if (std::fabs(y) < 1e-7) addZero(x);
        // pontos de inflexão: a concavidade troca
        const double e = std::max(1e-4, d / 4);
        const auto bend = [&](double x) { return (f(x + e) - 2 * f(x) + f(x - e)) / (e * e); };
        int side = 0, last = 0;
        for (int i = 1; i < m; ++i) {
            const double c = bend(px[i]);
            const int s = std::fabs(c) < 1e-4 ? 0 : sign(c);
            if (!s || !std::isfinite(c)) continue;
            if (side && s != side) {
                double p = px[last], q = px[i];
                for (int k = 0; k < 40; ++k) {
                    const double mid = (p + q) / 2;
                    if (sign(bend(mid)) == side) p = mid;
                    else q = mid;
                }
                const double x = snap(roundTo((p + q) / 2, 1e4));
                out.inflections.push_back({x, f(x)});
            }
            side = s;
            last = i;
        }
    }
    std::sort(out.zeros.begin(), out.zeros.end());
    // junto a uma assíntota a imagem não tem limite
    for (const double p : out.poles)
        for (const double d : {-1.0, 1.0}) {
            const double u = f(p + d * 1e-3), v = f(p + d * 1e-4), w = f(p + d * 1e-5);
            if (std::fabs(w) > std::fabs(v) && std::fabs(w - v) >= .9 * std::fabs(v - u)) {
                if (w > 0) out.high = infinity;
                else out.low = -infinity;
            }
        }
    // o sinal entre zeros e falhas
    for (const auto& piece : out.domain) {
        std::vector<double> cuts{piece.lo};
        for (const double z : out.zeros)
            if (z > piece.lo + 1e-9 && z < piece.hi - 1e-9) cuts.push_back(z);
        cuts.push_back(piece.hi);
        for (std::size_t i = 0; i + 1 < cuts.size(); ++i) {
            const double y = f((cuts[i] + cuts[i + 1]) / 2);
            const std::pair span{snap(cuts[i]), snap(cuts[i + 1])};
            if (y > 1e-12) out.positive.push_back(span);
            else if (y < -1e-12) out.negative.push_back(span);
        }
    }
    // assíntotas longe da janela: horizontais e oblíquas
    for (const double side : {-1.0, 1.0}) {
        const double p = f(side * 1e5), q = f(side * 1e6);
        if (!std::isfinite(p) || !std::isfinite(q)) continue;
        if (std::fabs(p - q) < 1e-3) {
            const double y = snap(roundTo(q, 1e3));
            if (std::fabs(f(side * 37.3) - y) > 1e-9 && std::find(out.horizontal.begin(), out.horizontal.end(), y) == out.horizontal.end())
                out.horizontal.push_back(y);
            continue;
        }
        const double m = (q - p) / (side * 9e5), c = q - m * side * 1e6, r = f(side * 1e4);
        if (std::fabs(m) > 1e-6 && std::fabs(m) < 1e4 && std::fabs(c) < 1e6 && std::fabs(r - (m * side * 1e4 + c)) < .01) {
            const std::pair line{snap(roundTo(m, 1e3)), snap(roundTo(c, 1e2))};
            bool straight = true;
            for (const double x : {3.1, 11.7}) straight = straight && std::fabs(f(side * x) - (m * side * x + c)) < 1e-3;
            if (!straight && std::find(out.oblique.begin(), out.oblique.end(), line) == out.oblique.end()) out.oblique.push_back(line);
        }
    }
    if (const double y = f(0); std::isfinite(y)) out.intercept = snap(y);
    bool even = true, odd = true;
    int tested = 0;
    for (int i = 1; i <= 40; ++i) {
        const double x = i * .2371, p = f(x), q = f(-x);
        if (!std::isfinite(p) && !std::isfinite(q)) continue;
        ++tested;
        if (!(std::fabs(p - q) < 1e-7 * (1 + std::fabs(p)))) even = false;
        if (!(std::fabs(p + q) < 1e-7 * (1 + std::fabs(p)))) odd = false;
    }
    out.parity = !tested ? "" : even ? "even" : odd ? "odd" : "";
    return out;
}

}  // namespace ml
