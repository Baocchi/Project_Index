#ifndef DECODER_H
#define DECODER_H

#include <string>
#include <vector>
#include <cstddef>

struct Unit
{
    std::string text;
    bool is_ascii;
};

bool is_ascii_byte(unsigned char c);

std::vector<Unit> split_units(const std::string &s);

char random_ascii_char();

std::string make_garbage_unit(const Unit &u);

std::string build_frame(const std::vector<Unit> &units, std::size_t decoded_count);

std::vector<std::string> generate_frames(const std::string &text);

#endif