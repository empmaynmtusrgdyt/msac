#pragma once
#include <iostream>
#include <cstdint>
#include <cstdio>

struct bit_writer_state{
    std::ostream &output; // выходной поток
    uint8_t buffer_kit = 0; // накопитель текущего собираемого байта
    uint8_t bits_count = 0; // кол-во уже положенных бит
};

struct bit_reader_state{
    std::istream &input; // входной поток
    uint8_t buffer_kit = 0; // текущий прочитанный байт из которого по одному достаем биты
    uint8_t bits_left = 0; // сколько бит осталось непрочитанными
};

void bit_writer(struct bit_writer_state &state_w, bool bit); // пишет в файл

int bit_reader(struct bit_reader_state &state_r); // читает из файла

void bit_flush(struct bit_writer_state &state_w); // отправляет остаток бит в поток + нули