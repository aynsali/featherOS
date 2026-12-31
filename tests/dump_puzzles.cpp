#include "../src/game.hpp"
#include <cstdio>
int main() {
    for (const char *k : {"print","math","vars","str","if","list","loop","while","nested","func","slice","cmd","path","files"})
        for (int i = 0; i < 1500; ++i) std::puts(puzzles::make(k, i % 2).dump().c_str());
}
