#include "include/arithmetic_coder.hpp"

void init_decoder(struct decoder_state &state, struct bit_reader_state &input){
    state.low = 0;
    state.high = TOP;
    state.value = 0;
    
    for(size_t i = 0; i < CODE_VALUE_BITS; i++){
        int bit = bit_reader(input);
        state.value = state.value * 2;

        if(bit == 1){
            state.value = state.value + 1;
        }
    }
}

int decode_symbol(struct decoder_state &state, struct static_model &model,struct bit_reader_state &input){
    uint64_t R = static_cast<uint64_t>(state.high) - state.low + 1;
    uint64_t total = model.cum[NUM_OF_SYMBOLS];
    uint64_t target = (((static_cast<uint64_t>(state.value) - state.low + 1) * total) - 1) / R;

    int symbol = find_symbol(model, static_cast<uint32_t>(target));

    uint32_t new_low = state.low + static_cast<uint32_t>(R * model.cum[symbol] / total);
    uint32_t new_high = state.low + static_cast<uint32_t>(R * model.cum[symbol + 1] / total) - 1;

    state.low = new_low;
    state.high = new_high;

    while(true){
        if(state.high < HALF){
            state.low = 2 * state.low;
            state.high = 2 * state.high + 1;
            int bit = bit_reader(input);
            state.value = 2 * state.value;
            if(bit == 1) state.value = state.value + 1; // value = 2 * value + следующий бит потока
        }

        else if(state.low >= HALF){
            state.low = state.low - HALF;
            state.high = state.high - HALF;
            state.value = state.value - HALF;

            state.low = 2 * state.low;
            state.high = 2 * state.high + 1;
            int bit = bit_reader(input);
            state.value = 2 * state.value;
            if(bit == 1) state.value = state.value + 1;
        }

        else if(QUARTER <= state.low && state.high < THREE_QUARTERS){
            state.low = state.low - QUARTER;
            state.high = state.high - QUARTER;
            state.value = state.value - QUARTER;

            state.low = 2 * state.low;
            state.high = 2 * state.high + 1;
            int bit = bit_reader(input);
            state.value = 2 * state.value;
            if(bit == 1) state.value = state.value + 1;
        }

        else break;
    }

    return symbol;
}

int decode_ad_symbol(struct decoder_state &state, struct adaptive_model &model, struct bit_reader_state &input){
    uint64_t R = static_cast<uint64_t>(state.high) - state.low + 1;
    uint64_t total = model.cum[NUM_OF_SYMBOLS];
    uint64_t target = (((static_cast<uint64_t>(state.value) - state.low + 1) * total) - 1) / R;

    int pos = find_ad_symbol(model, static_cast<uint32_t>(target));
    int symbol = model.position_to_symbol[pos];

    uint32_t new_low = state.low + static_cast<uint32_t>(R * model.cum[pos] / total);
    uint32_t new_high = state.low + static_cast<uint32_t>(R * model.cum[pos + 1] / total) - 1;

    state.low = new_low;
    state.high = new_high;

    while(true){
        if(state.high < HALF){
            state.low = 2 * state.low;
            state.high = 2 * state.high + 1;
            int bit = bit_reader(input);
            state.value = 2 * state.value;
            if(bit == 1) state.value = state.value + 1; // value = 2 * value + следующий бит потока
        }

        else if(state.low >= HALF){
            state.low = state.low - HALF;
            state.high = state.high - HALF;
            state.value = state.value - HALF;

            state.low = 2 * state.low;
            state.high = 2 * state.high + 1;
            int bit = bit_reader(input);
            state.value = 2 * state.value;
            if(bit == 1) state.value = state.value + 1;
        }

        else if(QUARTER <= state.low && state.high < THREE_QUARTERS){
            state.low = state.low - QUARTER;
            state.high = state.high - QUARTER;
            state.value = state.value - QUARTER;

            state.low = 2 * state.low;
            state.high = 2 * state.high + 1;
            int bit = bit_reader(input);
            state.value = 2 * state.value;
            if(bit == 1) state.value = state.value + 1;
        }

        else break;
    }

    return symbol;
}