#include "include/cli_output.hpp"

using namespace std;

int main(int argc, char* argv[]){
    if(argc < 2){
        print_try_help("missing operand");
        return EXIT_FAILURE;
    }

    string_view arg = argv[1];

    if(arg == "--help" || arg == "-h"){
        print_help_flag();
        return EXIT_SUCCESS;
    }

    else if(arg == "--version" || arg == "-v"){
        print_version_flag();
        return EXIT_SUCCESS;
    }

    else{
        print_try_help("invalid argument");
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}