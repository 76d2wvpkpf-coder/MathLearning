#include "ml/statistics.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <numeric>
#include <stdexcept>

namespace ml {

Summary summarise(std::vector<double> data) {
    if (data.empty()) throw std::invalid_argument("sem dados");
    std::sort(data.begin(), data.end());
    const std::size_t n = data.size();
    Summary s;
    s.mean = std::accumulate(data.begin(), data.end(), 0.0) / n;
    s.median = n % 2 ? data[n / 2] : (data[n / 2 - 1] + data[n / 2]) / 2;
    s.range = data.back() - data.front();
    double squares = 0;
    for (double x : data) squares += (x - s.mean) * (x - s.mean);
    s.deviation = std::sqrt(squares / n);

    std::map<double, int> count;
    int most = 0;
    for (double x : data) most = std::max(most, ++count[x]);
    for (const auto& [value, times] : count)
        if (times == most && static_cast<std::size_t>(most) * count.size() != n) s.modes.push_back(value);
    return s;
}

}  // namespace ml
