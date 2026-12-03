#pragma once
#include <iostream>
#include <string_view>
#include <cstdlib>

constexpr std::string_view PROGRAM_NAME = "msac"; 
constexpr std::string_view PROGRAM_VERSION = "0.0.1";

void print_version_flag();

void print_help_flag();

void print_try_help(std::string_view message);