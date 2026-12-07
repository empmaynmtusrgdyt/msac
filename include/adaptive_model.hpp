#pragma once
#include "include/static_model.hpp"
#include "include/arithmetic_coder.hpp"

struct adaptive_model{
    uint32_t freq[NUM_OF_SYMBOLS] = {0}; // частоты символов
    uint32_t cum[NUM_OF_SYMBOLS + 1] = {0}; // массив накопленных частот
    int symbol_to_position[NUM_OF_SYMBOLS] = {0}; // символ -> текущая позиция
    int position_to_symbol[NUM_OF_SYMBOLS] = {0}; // позиция -> символ
};

void init_ad_model(struct adaptive_model &m); // инициализация модели

void rebuild_ad_cum(struct adaptive_model &m); // ф-ция пересчета массива накопленных частот

void update_ad_model(struct adaptive_model &m, int symbol); // обновление частот модели

int find_ad_symbol(struct adaptive_model &m, uint32_t target); // бин поиск индекса символа