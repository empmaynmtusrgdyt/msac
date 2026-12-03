#pragma once
#include <iostream>
#include <string_view>
#include <cstdlib>
#include <getopt.h>

constexpr std::string_view PROGRAM_NAME = "msac"; 
constexpr std::string_view PROGRAM_VERSION = "0.0.1";

struct cli_flags{
    char which_mode = 0; // encode or decore
    char which_model = 0; // static or adaptive
};

void print_version_flag();

void print_help_flag();

void print_try_help(std::string_view message);

bool aply_flag(int opt, struct cli_flags &flags, bool &should_exit);

bool parse_flags(int argc, char* argv[], struct cli_flags &flags, bool &should_exit);