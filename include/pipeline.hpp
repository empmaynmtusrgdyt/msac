#pragma once
#include "include/arithmetic_coder.hpp"
#include "include/static_model.hpp"
#include "include/adaptive_model.hpp"
#include "include/bitio.hpp"
#include <iostream>
#include <string>
#include <fstream>

bool run_encode(std::string input_path, std::string output_path);

bool run_decode(std::string input_path, std::string output_path);

bool run_encode_ad(std::string input_path, std::string output_path);

bool run_decode_ad(std::string input_path, std::string output_path);

// функции-обертки для кодера, декодера и запуска модели чтобы не засорять main