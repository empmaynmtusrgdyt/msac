#include "include/bitio.hpp"

using namespace std;

void bit_writer(struct bit_writer_state &state_w, bool bit){
    if(!state_w.output) return; // проверка потока

    if(bit == 1){ // если бит - 1, то делаем с ним какие-то манипуляции (тк ноль он уже по умолч)
        uint32_t shift = 7u - state_w.bits_count; // считаем куда поставить новый бит (позицию)
        state_w.buffer_kit = state_w.buffer_kit | (1 << shift); // собираем новое состояние байта из нового и предыдущего состояния бита
    }

    state_w.bits_count++; // счетчик++

    if(state_w.bits_count == 8){ // если набрался полный байт
        state_w.output.put(state_w.buffer_kit); // то сбрасываем его в поток
        state_w.buffer_kit = 0; 
        state_w.bits_count = 0; // и обнулям соотв переменные
    }
}


void bit_flush(struct bit_writer_state &state_w){
    if(!state_w.output) return; // проверка потока

    if(state_w.bits_count > 0){ // если биты есть
        state_w.output.put(state_w.buffer_kit); // сбрасываем их
        state_w.buffer_kit = 0;
        state_w.bits_count = 0; // и обнул
    }
}

int bit_reader(struct bit_reader_state &state_r){
    if(state_r.bits_left == 0){ // если бит не осталось
        int ch = state_r.input.get();
        if(ch == EOF || !state_r.input){ // если EOF или пустота
            return -1; // признак конца чтения
        }
        state_r.buffer_kit = ch;
        state_r.bits_left = 8;
    }

    --state_r.bits_left; // уменш кол-во оставшхся битов
    int bit = (state_r.buffer_kit >> state_r.bits_left) & 1; // подгон нужного бита на самый правый разряд, оставляем только этот самый бит путем & 1
    return bit;
}