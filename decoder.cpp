#include "decoder.h"

#include <cstdlib>
#include <ctime>
#include <string>
#include <vector>

namespace
{
    // 每几帧解码 1 个字符,修改这个值可以调整解码速度,值越大解码越慢
    constexpr std::size_t FRAMES_PER_DECODE = 2;

    std::size_t utf8_char_len(unsigned char c)
    {
        if ((c & 0x80) == 0x00)
            return 1;
        if ((c & 0xE0) == 0xC0)
            return 2;
        if ((c & 0xF0) == 0xE0)
            return 3;
        if ((c & 0xF8) == 0xF0)
            return 4;
        return 1;
    }
}

bool is_ascii_byte(unsigned char c)
{
    return c < 128;
}

std::vector<Unit> split_units(const std::string &s)
{
    std::vector<Unit> units;

    for (std::size_t i = 0; i < s.size();)
    {
        unsigned char c = static_cast<unsigned char>(s[i]);
        std::size_t len = utf8_char_len(c);

        if (i + len > s.size())
        {
            len = 1;
        }

        units.push_back({s.substr(i, len), is_ascii_byte(c)});
        i += len;
    }

    return units;
}

char random_ascii_char()
{
    static const std::string charset =
        "abcdefghijklmnopqrstuvwxyz"
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "0123456789"
        "!@#$%^&*()-_=+[]{};:,.<>?/\\|~`'\"";

    return charset[std::rand() % charset.size()];
}

std::string make_garbage_unit(const Unit &u)
{
    std::string out;

    if (u.is_ascii)
    {
        out += random_ascii_char();
    }
    else
    {
        // 中文等非 ASCII 字符当前仍用 2 个 ASCII 乱码位代替
        out += random_ascii_char();
        out += random_ascii_char();
    }

    return out;
}

std::string build_frame(const std::vector<Unit> &units, std::size_t decoded_count)
{
    std::string line;

    for (std::size_t i = 0; i < units.size(); ++i)
    {
        if (i < decoded_count)
        {
            line += units[i].text;
        }
        else
        {
            line += make_garbage_unit(units[i]);
        }
    }

    return line;
}

std::vector<std::string> generate_frames(const std::string &text)
{
    static bool seeded = false;
    if (!seeded)
    {
        std::srand(static_cast<unsigned>(std::time(nullptr)));
        seeded = true;
    }

    std::vector<Unit> units = split_units(text);
    std::vector<std::string> frames;

    if (units.empty())
    {
        frames.push_back("");
        return frames;
    }

    const std::size_t total_frames = units.size() * FRAMES_PER_DECODE + 1;
    frames.reserve(total_frames);

    for (std::size_t frame_index = 0; frame_index < total_frames; ++frame_index)
    {
        std::size_t decoded_count = frame_index / FRAMES_PER_DECODE;
        if (decoded_count > units.size())
        {
            decoded_count = units.size();
        }

        frames.push_back(build_frame(units, decoded_count));
    }

    return frames;
}
