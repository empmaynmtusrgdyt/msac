#include "include/arithmetic_coder.hpp"

void init_coder(struct coder_state &state){
    state.low = 0;
    state.high = TOP;
    state.bits_counter = 0;
}

void encode_symbol(struct coder_state &state, struct static_model &model, int symbol, struct bit_writer_state &output){
    uint64_t R = static_cast<uint64_t>(state.high) - state.low + 1;
    uint64_t total = model.cum[NUM_OF_SYMBOLS];

    uint32_t new_low = state.low + static_cast<uint32_t>(R * model.cum[symbol] / total);
    uint32_t new_high = state.low + static_cast<uint32_t>(R * model.cum[symbol + 1] / total) - 1;

    state.low = new_low;
    state.high = new_high;

    while(true){
        if(state.high < HALF){
            bit_writer(output, 0); // вывести 0
            while(state.bits_counter > 0){
                bit_writer(output, 1); // инвер(0) = 1
                state.bits_counter--;
            }
            state.low = state.low * 2;
            state.high = 2 * state.high + 1;
        }

        else if(state.low >= HALF){
            bit_writer(output, 1); // вывести 1
            while(state.bits_counter > 0){
                bit_writer(output, 0); // инверт(1) = 0
                state.bits_counter--;
            }

            state.low = state.low - HALF;
            state.high = state.high - HALF;

            state.low = state.low * 2;
            state.high = 2 * state.high + 1;
        }

        else if(QUARTER <= state.low && state.high < THREE_QUARTERS){
            state.bits_counter++; // отложить бит

            state.low = state.low - QUARTER;
            state.high = state.high - QUARTER;

            state.low = state.low * 2;
            state.high = 2 * state.high + 1;
        }

        else break;
    }
}

void finish_encode(struct coder_state &state, struct bit_writer_state &output){
    state.bits_counter++; // увеличили счетчик отложенных битов на 1

    if(state.low < QUARTER){ // если low лежит в левой четверти изначальной шкалы
        bit_writer(output, 0); // то выводим 0
        while(state.bits_counter > 0){
            bit_writer(output, 1);
            state.bits_counter--; // а после него столько единиц какое кол-во битов лежит в отложенных
        }
    }

    else{ // иначе
        bit_writer(output, 1); // выводим 1
        while(state.bits_counter > 0){
            bit_writer(output, 0);
            state.bits_counter--; // и потом столько нулей какое кол-во лежит в отложенных
        }
    }

    if(output.bits_count % 8 != 0){ // если число выведенных битов не кратно 8
        while(output.bits_count % 8 != 0){
            bit_writer(output, 0); // дописываем столько нудей чтобы число битов делилось на 8
        }
    }
}

void encode_ad_symbol(struct coder_state &state, struct adaptive_model &model, int symbol, struct bit_writer_state &output){
    int pos = model.symbol_to_position[symbol]; // позиция нашего символа

    uint64_t R = static_cast<uint64_t>(state.high) - state.low + 1;
    uint64_t total = model.cum[NUM_OF_SYMBOLS];
    
    uint32_t new_low = state.low + static_cast<uint32_t>(R * model.cum[pos] / total);
    uint32_t new_high = state.low + static_cast<uint32_t>(R * model.cum[pos + 1] / total) - 1;

    state.low = new_low;
    state.high = new_high;

    while(true){
        if(state.high < HALF){
            bit_writer(output, 0); // вывести 0
            while(state.bits_counter > 0){
                bit_writer(output, 1); // инвер(0) = 1
                state.bits_counter--;
            }
            state.low = state.low * 2;
            state.high = 2 * state.high + 1;
        }

        else if(state.low >= HALF){
            bit_writer(output, 1); // вывести 1
            while(state.bits_counter > 0){
                bit_writer(output, 0); // инверт(1) = 0
                state.bits_counter--;
            }

            state.low = state.low - HALF;
            state.high = state.high - HALF;

            state.low = state.low * 2;
            state.high = 2 * state.high + 1;
        }

        else if(QUARTER <= state.low && state.high < THREE_QUARTERS){
            state.bits_counter++; // отложить бит

            state.low = state.low - QUARTER;
            state.high = state.high - QUARTER;

            state.low = state.low * 2;
            state.high = 2 * state.high + 1;
        }

        else break;
    }
}