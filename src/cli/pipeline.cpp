#include "include/pipeline.hpp"
#include "include/summary.hpp"
#include <chrono>
#include <filesystem>
#include <system_error>

using namespace std;

bool run_encode(std::string input_path, std::string output_path){
    const auto start_time = chrono::steady_clock::now(); // время начала работы программы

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
    static_model model;
    init_model(model);
    build_model(model);

    // писатель
    bit_writer_state o_writer{out};

    // инициализация кодера
    coder_state coder;
    init_coder(coder);

    // кодируем каждый символ по одному
    int ch = 0;
    while((ch = in.get()) != EOF){
        encode_symbol(coder, model, static_cast<unsigned>(ch), o_writer);
        if(!out.good()){
            cerr << "Error: failed while writing encoded data\n";
            return false;
        }
    }

    // кодируем символ конца последовательности и добиваем нулями
    encode_symbol(coder, model, EOF_SYMBOL, o_writer);
    finish_encode(coder, o_writer);
    bit_flush(o_writer);

    if(!out.good()){
            cerr << "Error: failed while flushing encoded data\n";
            return false;
    }

    in.close();
    out.close();

    const auto end_time = chrono::steady_clock::now(); // время окончания работы программы
    const double execution_time = chrono::duration<double, std::milli>(end_time - start_time).count(); // меряем время работы программы 

    error_code ec_in;
    error_code ec_out;
    const uintmax_t size_in = filesystem::file_size(input_path, ec_in);
    const uintmax_t size_out = filesystem::file_size(output_path, ec_out);

    struct summary_state s;
    s.model = "static";
    s.mode = "encoding";
    s.size_before = ec_in ? 0 : size_in;
    s.size_after = ec_out ? 0 : size_out;
    s.execution_time = execution_time;
    print_summary(s);

    return true;
}

bool run_decode(std::string input_path, std::string output_path){
    const auto start_time = chrono::steady_clock::now(); // время начала работы программы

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
    static_model model;
    init_model(model);
    build_model(model);

    // читатель
    bit_reader_state i_reader{in};

    // инициализация декодера
    decoder_state decoder;
    init_decoder(decoder, i_reader);

    while(true){
        int s = decode_symbol(decoder, model, i_reader);
        if(s == EOF_SYMBOL) break;

        if(s < 0 || s > 255 || in.bad()){
            cerr << "Error: corrupted stream\n";
            return false;
        }

        out.put(static_cast<unsigned char>(s));

        if(!out.good()){
            cerr << "Error: failed while writing decoded data\n";
            return false;
        }
    }

    in.close();
    out.close();

    const auto end_time = chrono::steady_clock::now(); // время окончания работы программы
    const double execution_time = chrono::duration<double, std::milli>(end_time - start_time).count(); // меряем время работы программы 

    error_code ec_in;
    error_code ec_out;
    const uintmax_t size_in = filesystem::file_size(input_path, ec_in);
    const uintmax_t size_out = filesystem::file_size(output_path, ec_out);

    struct summary_state s;
    s.model = "static";
    s.mode = "decoding";
    s.size_before = ec_in ? 0 : size_in;
    s.size_after = ec_out ? 0 : size_out;
    s.execution_time = execution_time;
    print_summary(s);

    return true;
}