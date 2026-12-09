#pragma once
#include <cstdint>
#include <string>

struct summary_state{
    std::string model = ""; // стат или адапт
    std::string mode = ""; // encode или decode
    uintmax_t size_before = 0; // размер до
    uintmax_t size_after = 0; // размер после
    double execution_time = 0.0; // время выполнения
};

void print_summary(struct summary_state &s);