#pragma once

#include "model.hpp"
#include <CoreGraphics/CoreGraphics.h>
#include <cstdint>
#include <string>
#include <vector>

namespace live {
class Canvas {
    std::vector<std::uint32_t> pixels;
    CGContextRef context;

    void draw(const Scene& scene, double echo);
    void label(const char* text, double x, double y, double size, double alpha);
public:
    Canvas();
    ~Canvas();
    Canvas(const Canvas&) = delete;
    Canvas& operator=(const Canvas&) = delete;
    void render(const Studio& studio, bool interface, bool icon = false);
    void save(const std::string& path);
    const std::uint32_t* data() const { return pixels.data(); }
};
}
