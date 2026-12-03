#include "include/cli_output.hpp"

using namespace std;

void print_version_flag(){
    cout << PROGRAM_NAME << " " << PROGRAM_VERSION << "\n";
    cout << "Copyright (C) 2026 Free Software Foundation, Inc.\n";
    cout << "License GPLv3+: GNU GPL version 3 or later\n";
    cout << "This is free software: you are free to change and redistribute it.\n";
    cout << "There is NO WARRANTY, to the extent permitted by law.\n\n";
    cout << "Written by Marth Scoobert\n";
}

void print_help_flag(){ // TODO
    cout << "The version will be printed here\n";
}

void print_try_help(string_view message){
    cerr << PROGRAM_NAME << ": " << message <<"\n";
    cerr << "Try '" << PROGRAM_NAME << " --help' for more information.\n";
}