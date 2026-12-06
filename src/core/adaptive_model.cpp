#include "include/adaptive_model.hpp"

void init_ad_model(struct adaptive_model &m){
    for(size_t i = 0; i < NUM_OF_SYMBOLS; i++){
        m.freq[i] = 1;
    }
    rebuild_ad_cum(m);
}

void rebuild_ad_cum(struct adaptive_model &m){
    m.cum[0] = 0;
    for(size_t i = 0; i < NUM_OF_SYMBOLS; i++){
        m.cum[i + 1] = m.cum[i] + m.freq[i];
    }
}

void update_ad_model(struct adaptive_model &m, int symbol){
    if(symbol < 0 || symbol >= NUM_OF_SYMBOLS) return;
    m.freq[symbol]++;
    rebuild_ad_cum(m);
    if(static_cast<uint64_t>(m.cum[NUM_OF_SYMBOLS]) >= MAX_TOTAL){
        for(size_t i = 0; i < NUM_OF_SYMBOLS; i++){
            m.freq[i] = (m.freq[i] + 1) / 2;
        }
        rebuild_ad_cum(m);
    }
}

int find_ad_symbol(struct adaptive_model &m, uint32_t target){
    int low = 0;
    int high = NUM_OF_SYMBOLS - 1;
    while(low <= high){
        int mid = low + (high - low) / 2;
        if(m.cum[mid] <= target && target < m.cum[mid + 1]) return mid;
        else if(target < m.cum[mid]) high = mid - 1;
        else low = mid + 1;
    }
    return -1;
}