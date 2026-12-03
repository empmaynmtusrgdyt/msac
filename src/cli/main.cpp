#include "include/cli_arg_parser.hpp"

using namespace std;

int main(int argc, char* argv[]){
    struct cli_flags flags;
    bool should_exit = false;

    if(!parse_flags(argc, argv, flags, should_exit)) return EXIT_FAILURE;

    if(should_exit) return EXIT_SUCCESS;
}