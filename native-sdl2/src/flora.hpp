#pragma once
#include <array>
#include <cstdint>
#include <iosfwd>
#include <string>
#include <vector>

namespace flora {
const int size = 400;
struct Date { int month, day; };
Date localDate();
Date parseDate(const std::string& value);
struct Point { int x, y; };

class FloatTween {
    float a_ = 0, b_ = 0, current_ = 0;
    std::int64_t start_ = -1;
public:
    void next(float value);
    float value(std::int64_t time);
};
class IntTween {
    int a_ = 0, b_ = 0, current_ = 0;
    std::int64_t start_ = -1;
public:
    void next(int value);
    int value(std::int64_t time);
};

class Frame {
    std::vector<std::uint32_t> pixels_;
public:
    Frame();
    void clear();
    void pixel(int x, int y, std::uint32_t color);
    void polygon(const std::vector<Point>& points, std::uint32_t color);
    void sprite(int x, int y, int width, int height, const std::uint32_t* pixels);
    void savePPM(const std::string& path) const;
    const std::uint32_t* data() const { return pixels_.data(); }
};

class Path {
    std::array<float, 9> matrix_;
    std::vector<Point> points_;
    Point map(float x, float y) const;
    void curve(std::int64_t x1, std::int64_t y1, std::int64_t x2, std::int64_t y2,
               std::int64_t x3, std::int64_t y3, std::int64_t x4, std::int64_t y4);
public:
    Path(float scale, float degrees);
    void move(float x, float y);
    void cubic(float x2, float y2, float x3, float y3, float x4, float y4);
    const std::vector<Point>& points() const { return points_; }
};

class Calendar {
    FloatTween a_, b_, c_, d_, g_;
    IntTween e_, f_, h_, red_, green_, blue_;
    int morph_ = 0, mouseX_ = 0, mouseY_ = 0;
    Frame frame_;
    void target(int index);
public:
    Calendar();
    void mouse(int x, int y) { mouseX_ = x; mouseY_ = y; }
    void release();
    int morphIndex() const { return morph_; }
    int mouseX() const { return mouseX_; }
    int mouseY() const { return mouseY_; }
    const Frame& render(std::int64_t time, Date date, std::ostream* geometry = nullptr);
};
void fixtures(const std::string& scenario, const std::string& directory);
} // namespace flora
