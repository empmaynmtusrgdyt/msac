#pragma once
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <random>
#include <fstream>
#include <sstream>

inline constexpr std::uint64_t seed = 8; // фиксированное зерно
constexpr char path[] = "ssh_gen.log"; // фиксированный путь

struct ssh_gen_state{
    std::size_t count_of_lines = 1000; // по умолчанию - 1000, тк это мин кол-во строк (дальше их кол-во только растет)
};

void generate_ssh_log(struct ssh_gen_state &s);