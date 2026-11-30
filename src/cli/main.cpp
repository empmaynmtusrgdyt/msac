#include <iostream>
#include <string_view>
#include <cstdlib>

using namespace std;

constexpr string_view PROGRAM_NAME = "msac"; 
constexpr string_view PROGRAM_VERSION = "0.0.1";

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