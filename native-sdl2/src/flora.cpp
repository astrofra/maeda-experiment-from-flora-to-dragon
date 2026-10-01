#include "flora.hpp"
#include "assets.hpp"
#include <algorithm>
#include <cmath>
#include <ctime>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace flora {
namespace {
const std::int64_t duration = 2000;
const std::int64_t denominator = duration * duration * duration;
struct Preset { float a,b,c,d; int e,f; float g; int h,r,green,blue; };
const Preset presets[] = {
    {15.5242f,208.079f,48.3322f,2.13347f,84,295,13.0f,257,255,175,175},
    {35.3553f,76.0592f,94.6256f,2.52134f,111,202,80.1561f,320,104,41,94},
    {30.2655f,72.2772f,125.575f,-3.84251f,104,305,58.0086f,171,0,0,255},
    {43.0f,83.1865f,107.517f,0.321751f,61,116,140.688f,310,255,200,0},
    {12.0416f,160.178f,64.2806f,2.64723f,110,244,9.21954f,218,255,0,0},
    {90.7965f,152.856f,15.8114f,0.566227f,164,249,114.983f,332,255,255,255},
    {30.0666f,260.864f,60.1664f,0.855933f,144,288,15.2643f,147,0,255,0},
    {20.6155f,50.04f,54.0833f,1.5153f,58,139,47.8853f,348,255,255,0}
};
std::uint32_t rgb(int r, int g, int b) {
    return 0xff000000u | (std::uint32_t(r) << 16) | (std::uint32_t(g) << 8) | std::uint32_t(b);
}
// Java's arithmetic shift rounds negative numbers down, unlike signed division.
// Wider intermediates avoid undefined signed shifts/overflow. All coordinates in
// this artwork are far inside the original signed 16.16 range at scale <= 0.6.
std::int64_t floorDivide(std::int64_t value, std::int64_t divisor) {
    return value >= 0 ? value / divisor : -((-value + divisor - 1) / divisor);
}
std::array<float, 9> multiply(const std::array<float, 9>& a, const std::array<float, 9>& b) {
    return {{a[0]*b[0]+a[1]*b[3]+a[2]*b[6], a[0]*b[1]+a[1]*b[4]+a[2]*b[7], 0,
             a[3]*b[0]+a[4]*b[3]+a[5]*b[6], a[3]*b[1]+a[4]*b[4]+a[5]*b[7], 0,
             a[6]*b[0]+a[7]*b[3]+a[8]*b[6], a[6]*b[1]+a[7]*b[4]+a[8]*b[7], 1}};
}
void blit(Frame& frame, const media::Sprite& sprite, int x, int y) {
    frame.sprite(x, y, sprite.width, sprite.height, sprite.pixels.data());
}
} // namespace

Date localDate() {
    std::time_t now = std::time(nullptr);
    std::tm local = {};
#if defined(_WIN32)
    if (localtime_s(&local, &now) != 0) throw std::runtime_error("Cannot read local date");
#else
    if (!localtime_r(&now, &local)) throw std::runtime_error("Cannot read local date");
#endif
    return {local.tm_mon + 1, local.tm_mday};
}

Date parseDate(const std::string& value) {
    if (value.size() != 10 || value[4] != '-' || value[7] != '-')
        throw std::runtime_error("Date must be YYYY-MM-DD");
    for (std::size_t i = 0; i < value.size(); ++i)
        if (i != 4 && i != 7 && (value[i] < '0' || value[i] > '9'))
            throw std::runtime_error("Date must be YYYY-MM-DD");
    int year = std::stoi(value.substr(0,4)), month = std::stoi(value.substr(5,2));
    int day = std::stoi(value.substr(8,2));
    int days[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    if (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)) days[1] = 29;
    if (year < 1 || month < 1 || month > 12 || day < 1 || day > days[month-1])
        throw std::runtime_error("Invalid calendar date");
    return {month, day};
}

void FloatTween::next(float value) { a_ = current_; b_ = value; current_ = value; start_ = -1; }
float FloatTween::value(std::int64_t time) {
    if (start_ == -1) { start_ = time; return a_; }
    const std::int64_t dt = time - start_;
    if (dt >= duration) return current_ = b_;
    const std::int64_t remaining = duration - dt;
    const std::int64_t top = remaining * remaining * remaining;
    return current_ = float(top) * (a_ - b_) / float(denominator) + b_;
}
void IntTween::next(int value) { a_ = current_; b_ = value; current_ = value; start_ = -1; }
int IntTween::value(std::int64_t time) {
    if (start_ == -1) { start_ = time; return a_; }
    const std::int64_t dt = time - start_;
    if (dt >= duration) return current_ = b_;
    const std::int64_t remaining = duration - dt;
    const std::int64_t top = remaining * remaining * remaining;
    return current_ = int(top * (a_ - b_) / denominator + b_);
}

Frame::Frame() : pixels_(size * size, 0xff000000u) {}
void Frame::clear() { std::fill(pixels_.begin(), pixels_.end(), 0xff000000u); }
void Frame::pixel(int x, int y, std::uint32_t color) {
    if (x >= 0 && y >= 0 && x < size && y < size) pixels_[y * size + x] = color;
}
void Frame::sprite(int x, int y, int width, int height, const std::uint32_t* pixels) {
    // Archived GIFs are all opaque; the generator preserves their real alpha.
    for (int j = 0; j < height; ++j)
        for (int i = 0; i < width; ++i) pixel(x+i, y+j, pixels[j*width+i]);
}
void Frame::polygon(const std::vector<Point>& points, std::uint32_t color) {
    if (points.size() < 3) return;
    int ymin = size, ymax = -1;
    for (const Point& p : points) { ymin = std::min(ymin, p.y); ymax = std::max(ymax, p.y); }
    std::vector<double> intersections;
    intersections.reserve(points.size());
    for (int y = std::max(0, ymin); y <= std::min(size-1, ymax); ++y) {
        intersections.clear();
        // Integer scanlines more closely match non-antialiased AWT fillPolygon.
        // The remaining edge coverage differences are measured by validate.py.
        const double sample = y;
        for (std::size_t i = 0, j = points.size()-1; i < points.size(); j = i++) {
            const Point& a = points[j]; const Point& b = points[i];
            if ((a.y <= sample && b.y > sample) || (b.y <= sample && a.y > sample))
                intersections.push_back(a.x + (sample-a.y) * (b.x-a.x) / (b.y-a.y));
        }
        std::sort(intersections.begin(), intersections.end());
        for (std::size_t i = 0; i+1 < intersections.size(); i += 2) {
            const int left = std::max(0, int(std::ceil(intersections[i])));
            const int right = std::min(size, int(std::ceil(intersections[i+1])));
            for (int x = left; x < right; ++x) pixel(x, y, color);
        }
    }
}
void Frame::savePPM(const std::string& path) const {
    std::ofstream out(path.c_str(), std::ios::binary);
    out << "P6\n400 400\n255\n";
    for (std::uint32_t p : pixels_) {
        const char bytes[] = {char((p >> 16)&255), char((p >> 8)&255), char(p&255)};
        out.write(bytes, 3);
    }
    if (!out) throw std::runtime_error("Cannot write image: " + path);
}

Path::Path(float scale, float degrees) {
    const std::array<float, 9> translate = {{1,0,0,0,1,0,200,200,1}};
    const std::array<float, 9> scaling = {{scale,0,0,0,scale,0,0,0,1}};
    const double angle = double(degrees) * 3.14159265358979323846 / 180.0;
    const float cosine = float(std::cos(angle)), sine = float(std::sin(angle));
    const std::array<float, 9> rotation = {{cosine,sine,0,-sine,cosine,0,0,0,1}};
    matrix_ = multiply(rotation, multiply(scaling, translate));
    points_.reserve(256);
}
Point Path::map(float x, float y) const {
    return {int(x*matrix_[0]+y*matrix_[3]+matrix_[6]+0.5f),
            int(x*matrix_[1]+y*matrix_[4]+matrix_[7]+0.5f)};
}
void Path::move(float x, float y) { points_.clear(); points_.push_back(map(x,y)); }
void Path::cubic(float x2, float y2, float x3, float y3, float x4, float y4) {
    const Point a = points_.back(), b = map(x2,y2), c = map(x3,y3), d = map(x4,y4);
    curve(a.x*65536LL,a.y*65536LL,b.x*65536LL,b.y*65536LL,
          c.x*65536LL,c.y*65536LL,d.x*65536LL,d.y*65536LL);
    points_.push_back(d);
}
void Path::curve(std::int64_t x1, std::int64_t y1, std::int64_t x2, std::int64_t y2,
                 std::int64_t x3, std::int64_t y3, std::int64_t x4, std::int64_t y4) {
    const std::int64_t x12 = floorDivide(x1+x2,2), x23 = floorDivide(x2+x3,2);
    const std::int64_t x34 = floorDivide(x3+x4,2), x123 = floorDivide(x12+x23,2);
    const std::int64_t x234 = floorDivide(x23+x34,2), xm = floorDivide(x123+x234,2);
    const std::int64_t y12 = floorDivide(y1+y2,2), y23 = floorDivide(y2+y3,2);
    const std::int64_t y34 = floorDivide(y3+y4,2), y123 = floorDivide(y12+y23,2);
    const std::int64_t y234 = floorDivide(y23+y34,2), ym = floorDivide(y123+y234,2);
    if (std::abs(xm-x1)/65536 + std::abs(ym-y1)/65536 > 10)
        curve(x1,y1,x12,y12,x123,y123,xm,ym);
    points_.push_back({int(floorDivide(xm+32768,65536)),int(floorDivide(ym+32768,65536))});
    if (std::abs(x4-xm)/65536 + std::abs(y4-ym)/65536 > 10)
        curve(xm,ym,x234,y234,x34,y34,x4,y4);
}

Calendar::Calendar() { target(0); target(0); }
void Calendar::target(int index) {
    const Preset& p = presets[index];
    a_.next(p.a); b_.next(p.b); c_.next(p.c); d_.next(p.d); e_.next(p.e);
    f_.next(p.f); g_.next(p.g); h_.next(p.h);
    red_.next(p.r); green_.next(p.green); blue_.next(p.blue);
}
void Calendar::release() { morph_ = (morph_+1)%8; target(morph_); }
const Frame& Calendar::render(std::int64_t time, Date date, std::ostream* geometry) {
    frame_.clear();
    const media::Assets& assets = media::images();
    blit(frame_, assets.shiseido, 8, size-assets.shiseido.height-8);
    blit(frame_, assets.maeda2, size-assets.maeda2.width-1, 0);
    int x = size/4; const int y = size/4;
    for (char digit : std::to_string(date.month)) {
        const media::Sprite& sprite = assets.b_digits[digit-'0'];
        blit(frame_, sprite, x, y); x += sprite.width+1;
    }
    x += 8;
    const int height = assets.b_digits[0].height;
    for (int lineY = y-height/4; lineY <= y+height+height/4; ++lineY)
        frame_.pixel(x-5, lineY, 0xffffffffu);
    for (char digit : std::to_string(date.day)) {
        const media::Sprite& sprite = assets.r_digits[digit-'0'];
        blit(frame_, sprite, x, y); x += sprite.width+1;
    }
    const double dx = double(mouseX_)-200, dy = double(mouseY_)-200;
    const float scale = std::min(0.6f, 0.1f+float(std::sqrt(dx*dx+dy*dy))/float(size));
    const float rotation = float(time%10000)*360.0f/10000.0f;
    const int red = red_.value(time), green = green_.value(time), blue = blue_.value(time);
    const float a = a_.value(time), b = b_.value(time), c = c_.value(time);
    const float d = d_.value(time), g = g_.value(time);
    const int e = e_.value(time), f = f_.value(time), h = h_.value(time);
    const float ax = float(e)-float(double(b)*std::cos(double(d)));
    const float ay = float(f)-float(double(b)*std::sin(double(d)));
    const float bx = float(e)+float(double(c)*std::cos(double(d)));
    const float by = float(f)+float(double(c)*std::sin(double(d)));
    for (int i = 1; i < 14; ++i) {
        Path path(scale, float(i*360/14)+rotation);
        path.move(0,0);
        path.cubic(a,0,ax,ay,float(e),float(f));
        path.cubic(bx,by,g,float(h),0,float(h));
        path.cubic(-g,float(h),-bx,by,float(-e),float(f));
        path.cubic(-ax,ay,-a,0,0,0);
        const float fraction = float(i)/13.0f;
        const std::uint32_t color = rgb(int(float(red)*fraction),int(float(green)*fraction),int(float(blue)*fraction));
        if (geometry) {
            *geometry << (color & 0xffffffu) << ' ' << path.points().size();
            for (const Point& p : path.points()) *geometry << ' ' << p.x << ' ' << p.y;
            *geometry << '\n';
        }
        frame_.polygon(path.points(),color);
    }
    for (int i = 0; i < size; ++i) {
        frame_.pixel(i,0,0xff404040u); frame_.pixel(i,size-1,0xff404040u);
        frame_.pixel(0,i,0xff404040u); frame_.pixel(size-1,i,0xff404040u);
    }
    return frame_;
}

void fixtures(const std::string& scenario, const std::string& directory) {
    std::ifstream in(scenario.c_str());
    if (!in) throw std::runtime_error("Cannot open scenarios: " + scenario);
    Frame atlas;
    const media::Assets& assets = media::images();
    for (int i = 0; i < 10; ++i) {
        blit(atlas,assets.b_digits[i],10+20*i,20);
        blit(atlas,assets.r_digits[i],10+20*i,60);
    }
    blit(atlas,assets.maeda2,10,100);
    blit(atlas,assets.shiseido,50,100);
    atlas.savePPM(directory+"/decoded-assets.ppm");
    Calendar calendar;
    std::string line;
    std::int64_t previous = 0;
    while (std::getline(in,line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream row(line);
        std::int64_t time; int x,y,releases; Date date; std::string name;
        if (!(row >> time >> x >> y >> releases >> date.month >> date.day >> name) ||
            time < previous || releases < 0 || releases > 100 ||
            date.month < 1 || date.month > 12 || date.day < 1 || date.day > 31 ||
            name.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-_") != std::string::npos)
            throw std::runtime_error("Invalid scenario row: " + line);
        previous = time;
        calendar.mouse(x,y);
        for (int i = 0; i < releases; ++i) calendar.release();
        if (name == "-") { calendar.render(time,date); continue; }
        const std::string base = directory + "/" + name;
        std::ofstream geometry((base+".geometry").c_str());
        if (!geometry) throw std::runtime_error("Cannot write fixtures: " + base);
        calendar.render(time,date,&geometry).savePPM(base+".ppm");
    }
}
} // namespace flora
