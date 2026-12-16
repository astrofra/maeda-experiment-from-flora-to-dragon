#include "dragon.hpp"
#include "live/model.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <emscripten.h>
#include <vector>

namespace {
using live::Point;
constexpr int copies = 13;
constexpr int offset = 1024;
const double radians = host::PI / 180;
std::array<double,8> seed;
const cal2panel* reference;
host::Color seedColor;
double seedScale, seedSpin;
Ctm polygon;
std::vector<int> frame;

double mix(double a, double b, double t) { return a + (b - a) * t; }
double ease(double t) {
    t = std::max(0.0, std::min(1.0, t));
    return t * t * (3 - 2 * t);
}

void point(Point p) {
    frame.push_back(int(std::round(p.x)));
    frame.push_back(int(std::round(p.y)));
}

Point drawPetal(const live::ProfilePetal& petal, const live::Pose& pose) {
    const Point start = pose.map(petal.curves.front().a);
    polygon.moveto(start.x + offset, start.y + offset);
    for (const auto& cubic : petal.curves) {
        const Point b = pose.map(cubic.b), c = pose.map(cubic.c), d = pose.map(cubic.d);
        polygon.curveto(b.x + offset, b.y + offset, c.x + offset, c.y + offset, d.x + offset, d.y + offset);
    }
    frame.push_back(polygon.npts);
    frame.push_back((pose.color.r << 16) | (pose.color.g << 8) | pose.color.b);
    Point lip = start;
    for (int i = 0; i < polygon.npts; ++i) {
        const Point p(polygon.xpts[i] - offset, polygon.ypts[i] - offset);
        point(p);
        if (p.x > lip.x) lip = p;
    }
    return lip;
}
}

void dragon::capture(const cal2panel& p) {
    reference = &p;
    seed = {{p.a->val(), p.b->val(), p.c->val(), p.d->val(), double(p.e->val()),
             double(p.f->val()), p.g->val(), double(p.h->val())}};
    seedColor = {p.colr->val(), p.colg->val(), p.colb->val()};
    seedSpin = (host::currentTimeMillis() % 10000) * (360.0 / 10000.0);
    seedScale = std::min(.6, .1 + std::hypot(p.mx - 200., p.my - 200.) / 400.);
}

// Coordinates are relative to the flower's center, with the dragon facing right.
// Four mouth vertices precede the filled petals ([count, RGB, x, y, ...]).
extern "C" EMSCRIPTEN_KEEPALIVE const int* flora_dragon_profile(
    double elapsed, double growth, double u, double jaw) {
    if (!reference) return nullptr;
    const auto petal = live::profilePetal(*reference, seed, u, growth);
    const double relay = ease((u - 1.28) / .31) * growth;
    const double advance = std::min(70., .42 * petal.seam) * growth;
    const double size = mix(seedScale, .81, growth);
    std::array<Point,copies> origins;
    Point mean;
    for (int i = 1; i < copies; ++i) {
        const double slot = (i * 360 / (copies + 1)) * radians;
        origins[i] = origins[i-1] + Point(mix(-std::sin(slot), .32, relay),
                                          mix(std::cos(slot), i % 2 == 0 ? .14 : -.14, relay)) * advance;
        mean = mean + origins[i] * (1.0 / copies);
    }
    frame.clear();
    frame.resize(8);
    Point lip[2], root[2];
    for (int i = 1; i <= copies; ++i) {
        const double slot = i * 360 / (copies + 1);
        const double aim = mix(slot, 180., relay);
        // The browser mirrors the profile toward the text. Start with the
        // opposite rotation. Choose its turn at takeoff so it cannot snap
        // across the half-turn boundary as time or the wheel changes.
        const double home = mix(slot, 180., ease((1.39 - 1.28) / .31));
        const double startAngle = home + std::remainder(-slot - seedSpin - home, 360.) - 36 * elapsed;
        double angle = mix(startAngle, aim, growth);
        if (i == copies - 1) angle -= .75 * jaw * growth;
        if (i == copies) angle += jaw * growth;
        const double shade = double(i) / copies;
        const host::Color color{int(seedColor.r * (1 - growth) * shade),
                                int(mix(seedColor.g, 255., growth) * shade),
                                int(seedColor.b * (1 - growth) * shade)};
        const Point origin = (origins[i-1] - mean) * size;
        const Point tip = drawPetal(petal, {origin, angle * radians, size, color});
        if (i >= copies - 1) {
            lip[i - copies + 1] = tip;
            root[i - copies + 1] = origin;
        }
    }
    if (lip[0].y > lip[1].y) std::swap(lip[0], lip[1]);
    const Point hinge = (root[0] + root[1]) * .5;
    const Point edge = (lip[0] + lip[1]) * .5;
    const std::array<Point,4> mouth = {{hinge + (edge - hinge) * .52,
                                      lip[0], edge + Point(18 * growth, 0), lip[1]}};
    for (std::size_t i = 0; i < mouth.size(); ++i) {
        frame[2*i] = int(std::round(mouth[i].x));
        frame[2*i+1] = int(std::round(mouth[i].y));
    }
    return frame.data();
}

extern "C" EMSCRIPTEN_KEEPALIVE int flora_dragon_profile_size() { return int(frame.size()); }
