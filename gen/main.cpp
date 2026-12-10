#include "include/ssh_log_gen.hpp"

int main(int argc, char* argv[]){
    struct ssh_gen_state s;

    // читаем число через строковой поток
    if(argc >= 2){
        std::istringstream iss(argv[1]);
        iss >> s.count_of_lines;
    }

    generate_ssh_log(s);
    return EXIT_SUCCESS;
}