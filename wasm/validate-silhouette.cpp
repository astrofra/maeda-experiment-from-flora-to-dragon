// Exercise the same contour logic as the browser without a display or SDL.
#include "src/silhouette.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
void check(const char* name, dragon::Path path, double expected) {
    for (int i = 0; i < 2; ++i) {
        const auto result = dragon::silhouette(path);
        double area = 0;
        for (std::size_t j = 0; j < result.size(); ++j) {
            const auto a = result[j], b = result[(j + 1) % result.size()];
            area += a.x*b.y - b.x*a.y;
        }
        if (std::abs(std::abs(area) * .5 - expected) > .0001) throw std::runtime_error(name);
        std::reverse(path.begin(), path.end());
    }
}
}

int main() {
    check("square", {{0,0},{10,0},{10,10},{0,10},{0,0}}, 100);
    check("crossing", {{0,0},{10,10},{0,10},{10,0},{0,0}}, 50);
    check("nested loop", {{0,0},{10,0},{10,10},{0,10},{0,0},{2,2},{2,8},{8,8},{8,2},{2,2},{0,0}}, 100);
    check("open gap", {{0,0},{10,0},{10,10},{7,10},{7,2},{3,2},{3,10},{0,10},{0,0}}, 68);
    check("narrow opening", {{0,0},{10,0},{10,10},{5.25,10},{7,2},{3,2},{4.75,10},{0,10},{0,0}}, 82);
    check("shared corner", {{0,0},{10,0},{10,10},{0,10},{0,0},{0,-10},{-10,-10},{-10,0},{0,0}}, 200);
    check("overlap", {{0,0},{10,0},{8,0},{20,0},{20,10},{10,10},{10,0},{0,0}}, 100);
    check("retraced line", {{0,0},{10,0},{10,0},{0,0}}, 0);
    check("point", {{0,0},{0,0},{0,0}}, 0);
    check("empty", {}, 0);
    std::cout << "10 contour cases passed in both directions.\n";
}
