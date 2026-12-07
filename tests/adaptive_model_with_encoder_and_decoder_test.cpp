#include "include/pipeline.hpp"
#include <cassert>
#include <random>

using namespace std;

void check(const string &input, const string &content){
    {
        ofstream f(input, ios::binary);
        f.write(content.data(), content.size());
    }

    assert(run_encode_ad(input, "f_encoded.bin"));
    assert(run_decode_ad("f_encoded.bin", "f_decoded.txt"));

    assert(system(("cmp -s " + input + " f_decoded.txt").c_str()) == 0);

    remove(input.c_str());
    remove("f_encoded.bin");
    remove("f_decoded.txt");
}

int main(){
    // пустой файл
    check("f_input.txt", "");

    // 1 строка
    const string ssh_line = "2026-10-28 server-name sshd[12450]: Failed password for invalid user hacker from 203.0.113.5 port 51234 ssh2\n";
    check("f_input.txt", ssh_line);

    // 10 000 строк
    string many_ssh_lines;
    for(size_t i = 0; i < 10000; i++){
        many_ssh_lines += ssh_line;
    }
    check("f_input.txt", many_ssh_lines);

    // мусорные строки (строки не по формату)
    const string rubbish_str = "vR8#mQ2$pL9@xW4!zK7&nT5*bJ3^yH6сF1_gD0+sA=e";
    check("f_input.txt", rubbish_str);

    // 1 мб случайных данных
    mt19937 ring(8);
    string s(1024 * 1024, '\0');
    for(char &c: s){
        c = static_cast<unsigned char>(ring());
    }
    check("f_input.txt", s);

    cout << "All adaptive model with encoder and decoder tests passed!" << endl;
    return EXIT_SUCCESS;
}