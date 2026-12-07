#include "include/pipeline.hpp"

using namespace std;

bool run_encode_ad(std::string input_path, std::string output_path){
    ifstream in(input_path, std::ios::binary); // открыли для чтения
    if(!in.is_open()){
        cerr << "Error: cannot open input file: " << input_path << endl;
        return false;
    }

    ofstream out(output_path, std::ios::binary); // открыли для записи
    if(!out.is_open()){
        cerr << "Error: cannot open output file: " << output_path << endl;
        return false;
    }

    // инициализация и построение модели
    adaptive_model model;
    init_ad_model(model);

    // писатель
    bit_writer_state o_writer{out};

    // инициализация кодера
    coder_state coder;
    init_coder(coder);

    // проходка по байтам входного потока
    int ch = 0;
    while((ch = in.get()) != EOF){
        encode_ad_symbol(coder, model, static_cast<unsigned>(ch), o_writer);
        update_ad_model(model, static_cast<unsigned>(ch));
        if(!out.good()){
            cerr << "Error: failed while writing encoded data\n";
            return false;
        }
    }

    // кодируем символ конца последовательности и добиваем нулями
    encode_ad_symbol(coder, model, EOF_SYMBOL, o_writer);
    update_ad_model(model, EOF_SYMBOL);
    finish_encode(coder, o_writer);
    bit_flush(o_writer);

    if(!out.good()){
            cerr << "Error: failed while flushing encoded data\n";
            return false;
    }

    return true;
}

bool run_decode_ad(std::string input_path, std::string output_path){
    ifstream in(input_path, std::ios::binary); // открыли для чтения
    if(!in.is_open()){
        cerr << "Error: cannot open input file: " << input_path << endl;
        return false;
    }

    ofstream out(output_path, std::ios::binary); // открыли для записи
    if(!out.is_open()){
        cerr << "Error: cannot open output file: " << output_path << endl;
        return false;
    }

    // инициализация и построение модели
    adaptive_model model;
    init_ad_model(model);

    // читатель
    bit_reader_state i_reader{in};

    // инициализация декодера
    decoder_state decoder;
    init_decoder(decoder, i_reader);

    while(true){
        int s = decode_ad_symbol(decoder, model, i_reader);
        if(s == EOF_SYMBOL){
            update_ad_model(model, s);
            break;
        } 

        if(s < 0 || s > 255 || in.bad()){
            cerr << "Error: corrupted stream\n";
            return false;
        }

        update_ad_model(model, s);
        out.put(static_cast<unsigned char>(s));

        if(!out.good()){
            cerr << "Error: failed while writing decoded data\n";
            return false;
        }
    }

    return true;
}