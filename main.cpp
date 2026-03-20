#include <iostream>
#include <string>
#include <vector>
#include "decoder.h"

int main()
{
    std::string text;

    std::cout << "A\n";
    std::cout << "Enter text: ";
    std::getline(std::cin, text);

    std::cout << "B\n";
    std::vector<std::string> frames = generate_frames(text);
    std::cout << "C\n";

    std::cout << "\nDecoding started, total units: " << frames.size() - 1 << "\n";
    for (std::size_t i = 0; i < frames.size(); ++i)
    {
        std::cout << "[" << i << "/" << frames.size() - 1 << "] "
                  << frames[i] << "\n";
    }

    std::cout << "Done.\n";
    return 0;
}