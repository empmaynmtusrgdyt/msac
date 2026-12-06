#include "include/bitio.hpp"
#include <cassert>
#include <sstream>
#include <vector>

using namespace std;

int main(){
    vector<int> bits = {1, 0, 1, 1, 0, 0, 1, 0, 1, 1, 0};
    stringstream ss;
    
    bit_writer_state state_w{ss, 0, 0};
    for(int b: bits){
        bit_writer(state_w, b != 0);
    }
    bit_flush(state_w);

    bit_reader_state state_r{ss, 0, 0};
    vector<int> output_bits;

    while(true){
        int bit = bit_reader(state_r);
        if(bit == -1) break;
        output_bits.push_back(bit);
    }

    assert(output_bits.size() >= bits.size());
    for(size_t i = 0; i < bits.size(); i++){
        assert(output_bits[i] == bits[i]);
    }

    for(size_t i = bits.size(); i < output_bits.size(); i++){
        assert(output_bits[i] == 0);
    }
    cout << "All bitio tests passed!" << endl;
    return EXIT_SUCCESS;
}