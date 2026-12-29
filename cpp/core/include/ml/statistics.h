#pragma once
#include <vector>

namespace ml {

struct Summary {
    double mean = 0, median = 0, range = 0, deviation = 0;  // desvio-padrão populacional
    std::vector<double> modes;                              // vazio se nenhum valor se repete mais
};

Summary summarise(std::vector<double> data);  // lança std::invalid_argument se vazio

}  // namespace ml
