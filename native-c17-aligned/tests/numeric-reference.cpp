// Calls the unchanged original C++ implementation, not a reimplementation.
#include "flora.hpp"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <locale>

int main(int argc, char** argv) {
    if (argc != 2) return 1;
    std::ifstream input(argv[1]);
    input.imbue(std::locale::classic());
    if (!input) return 1;
    flora::FloatTween f;
    flora::IntTween i;
    std::int64_t time;
    int releases, target_i;
    float target_f;
    while (input >> time >> releases >> target_f >> target_i) {
        for (int n = 0; n < releases; ++n) { f.next(target_f); i.next(target_i); }
        const float value = f.value(time);
        std::uint32_t bits;
        static_assert(sizeof bits == sizeof value, "binary32 float required");
        std::memcpy(&bits,&value,sizeof bits);
        std::printf("%08x %d\n",unsigned(bits),i.value(time));
    }
    return input.eof() ? 0 : 1;
}
