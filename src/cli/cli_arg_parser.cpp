#include "include/cli_arg_parser.hpp"

using namespace std;

void print_version_flag(){
    cout << PROGRAM_NAME << " " << PROGRAM_VERSION << "\n";
    cout << "Copyright (C) 2026 Free Software Foundation, Inc.\n";
    cout << "License GPLv3+: GNU GPL version 3 or later\n";
    cout << "This is free software: you are free to change and redistribute it.\n";
    cout << "There is NO WARRANTY, to the extent permitted by law.\n\n";
    cout << "Written by Marth Scoobert\n";
}

void print_help_flag() {
    cout << "Usage: " << PROGRAM_NAME << " [OPTION]... INPUT OUTPUT\n";
    cout << "Compress or decompress data using arithmetic coding algorithm.\n\n";
    cout << "Options:\n";
    cout << "  -s, --static              use static model\n";
    cout << "  -a, --adaptive            use adaptive model\n";
    cout << "  -e, --encode              encode input to output\n";
    cout << "  -d, --decode              decode input to output\n";
    cout << "  -h, --help                display this help and exit\n";
    cout << "  -v, --version             output version information and exit\n\n";
    cout << "Short options can be combined (for example, -se or -sd).\n";
    cout << "Options -s and -a are mutually exclusive; -e and -d are mutually exclusive.\n\n";
    cout << "Examples:\n";
    cout << "  " << PROGRAM_NAME << " -se input.txt output.bin\n";
    cout << "  " << PROGRAM_NAME << " --static --encode input.txt output.bin\n";
    cout << "  " << PROGRAM_NAME << " -sd output.bin input_2.txt\n\n";
    cout << "Report " << PROGRAM_NAME << " bugs to leammax@yandex.ru\n";
}

void print_try_help(string_view message){
    cerr << PROGRAM_NAME << ": " << message <<"\n";
    cerr << "Try '" << PROGRAM_NAME << " --help' for more information.\n";
}

bool aply_flag(int opt, struct cli_flags &flags, bool &should_exit){
    switch(opt){
        case 'h':
            print_help_flag();
            should_exit = true;
            return true;

        case 'v':
            print_version_flag();
            should_exit = true;
            return true;

        case 's':
        case 'a':
            if(flags.which_model != 0 && flags.which_model != opt){
                print_try_help("you cannot combine static and adaptive models");
                return false;
            }
            flags.which_model = static_cast<char>(opt);
            return true;

        case 'e':
        case 'd':
            if(flags.which_mode != 0 && flags.which_mode != opt){
                print_try_help("you cannot combine encode and decode modes");
                return false;
            }
            flags.which_mode = static_cast<char>(opt);
            return true;

        case '?':
        default:
            print_try_help("invalid option");
            return false;
    }
}

bool parse_flags(int argc, char* argv[], struct cli_flags &flags, bool &should_exit){
    should_exit = false;
    flags.which_mode = 0;
    flags.which_model = 0;
    flags.input_path = {};
    flags.output_path = {};

    if(argc < 2){
        print_try_help("missing operand");
        return false;
    }

    optind = 1; // сбрасывает внутренний индекс перебора argv в начало списка аргументов
    opterr = 0; // отключает стандартные сообщения об ошибках от getopt_long

    const struct option long_options[] = 
    {
        {"help",     no_argument, nullptr, 'h'},
        {"version",  no_argument, nullptr, 'v'},
        {"static",   no_argument, nullptr, 's'},
        {"adaptive", no_argument, nullptr, 'a'},
        {"encode",   no_argument, nullptr, 'e'},
        {"decode",   no_argument, nullptr, 'd'},
        {nullptr,    0,           nullptr,   0}
    };

    int opt = 0;

    while((opt = getopt_long(argc, argv, "hvsaed", long_options, nullptr)) != -1){
        if(!aply_flag(opt, flags, should_exit)) return false;

        if(should_exit) return true;    
    }

    if(flags.which_mode == 0){
        print_try_help("missing mode (--encode/-e or --decode/-d)");
        return false;
    }

    if(flags.which_model == 0){
        print_try_help("missing model (--static/-s or --adaptive/-a)");
        return false;
    }

    int positional_args_count = argc - optind;
    
    if(positional_args_count < 2){
        print_try_help("missing input or output file");
        return false;
    }

    if(positional_args_count > 2){
        print_try_help("too many file operands");
        return false;
    }

    flags.input_path = argv[optind];
    flags.output_path = argv[optind + 1];

    return true;
}