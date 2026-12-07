#pragma once
#include "bitio.hpp"
#include "static_model.hpp"
#include "adaptive_model.hpp"

#include <iostream>
#include <cstdint>

constexpr uint32_t CODE_VALUE_BITS = 32; // число битов в границах интервала low-high
constexpr uint64_t TOP = (uint64_t(1) << CODE_VALUE_BITS) - 1; // 0xFFFFFFFF
constexpr uint64_t QUARTER = uint64_t(1) << (CODE_VALUE_BITS - 2); // 1/4
constexpr uint64_t HALF = 2 * QUARTER; // 1/2
constexpr uint64_t THREE_QUARTERS = 3 * QUARTER; // 3/4
constexpr uint64_t MAX_TOTAL = (1u << 16) - 1; // макс допустимая суммая всех частот

struct coder_state{
    uint32_t low = 0;
    uint32_t high = TOP;
    uint32_t bits_counter = 0; // счетчик отложенных битов
};

struct decoder_state{
    uint32_t low = 0;
    uint32_t high = TOP;
    uint32_t value = 0;
};

void init_coder(struct coder_state &state); // инициализация кодера

void encode_symbol(struct coder_state &state, struct static_model &model, int symbol, struct bit_writer_state &output); // кодировка символа

void finish_encode(struct coder_state &state, struct bit_writer_state &output); // завершение кодирования

void init_decoder(struct decoder_state &state, struct bit_reader_state &input); // инициализация декодера

int decode_symbol(struct decoder_state &state, struct static_model &model, struct bit_reader_state &input); // декодирование символа

void encode_ad_symbol(struct coder_state &state, struct adaptive_model &model, int symbol, struct bit_writer_state &output); // кодирование символа адаптивной моделью

int decode_ad_symbol(struct decoder_state &state, struct adaptive_model &model, struct bit_reader_state &input); // декодирование символа адаптивной моделью