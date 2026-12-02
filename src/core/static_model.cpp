#include "include/static_model.hpp"

using namespace std;

void init_model(struct static_model &m){
    for(size_t i = 0; i < NUM_OF_SYMBOLS; i++){
        m.freq[i] = FIXED_FREQ[i];
    }
    
    for(size_t i = 0; i < NUM_OF_SYMBOLS + 1; i++){
        m.cum[i] = 0;
    }
}

void build_model(struct static_model &m){
    m.cum[0] = 0;
    for(size_t i = 0; i < NUM_OF_SYMBOLS; i++){
        m.cum[i + 1] = m.cum[i] + m.freq[i];
    }
}

int find_symbol(struct static_model &m, uint32_t target){
    int low = 0;
    int high = NUM_OF_SYMBOLS - 1;
    while(low <= high){
        int mid = low + (high - low) / 2;
        if(m.cum[mid] <= target && target < m.cum[mid + 1]) return mid;
        else if(target < m.cum[mid]) high = mid - 1;
        else if(target > m.cum[mid]) low = mid + 1;
    }
    return -1;
}