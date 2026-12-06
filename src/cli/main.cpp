#include "include/cli_arg_parser.hpp"
#include "include/pipeline.hpp"

using namespace std;

int main(int argc, char* argv[]){
    struct cli_flags flags;
    bool should_exit = false;

    if(!parse_flags(argc, argv, flags, should_exit)) return EXIT_FAILURE;

    if(should_exit) return EXIT_SUCCESS;

    if(flags.which_model == 'a'){
        cerr << "Error: adaptive model is not supported yet\n";
        return EXIT_FAILURE;
    }

    if(flags.which_mode == 'e'){
        if(!run_encode(flags.input_path, flags.output_path)){
            return EXIT_FAILURE;
        }
    }

    else if(flags.which_mode == 'd'){
        if(!run_decode(flags.input_path, flags.output_path)){
            return EXIT_FAILURE;
        }
    }

    else{
        cerr << "Error: unknown mode\n";
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}