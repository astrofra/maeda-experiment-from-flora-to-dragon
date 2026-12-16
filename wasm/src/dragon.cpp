#include "dragon.hpp"
#include "live/model.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <emscripten.h>
#include <memory>
#include <vector>

namespace {
using live::Point;
const Point center(live::side / 2, live::side / 2);
std::unique_ptr<live::Studio> studio;
double wheelRemainder = 0;
Ctm polygon;
std::vector<int> frame;
Point input;
std::array<float, 16> sample;

Point position(double x, double y) {
    input = Point(x, y);
    return center + input;
}

// Keep a single explicit record for the bitmap. Sample the live cubics
// before Ctm rounds their control points to integer screen coordinates.
void sampleStudio(const live::Scene& scene) {
    const auto& pose = scene.poses.front();
    const Point a = pose.map(scene.contour[0].b) - center;
    const Point b = pose.map(scene.contour[4].c) - center;
    const Point c = pose.map(scene.contour[8].b) - center;
    // The first half changes with the gesture and its transitions. The
    // second half captures the rotating geometry at the same instant.
    sample = {{float(input.x), float(input.y), float(pose.scale), float(studio->handoff()),
               float(scene.fill), float(scene.instructions), float(studio->count()), float(studio->pair()),
               float(a.x), float(a.y), float(b.x), float(b.y), float(c.x), float(c.y),
               float(pose.angle), float(scene.contour[12].c.y)}};
}

// Give Ctm positive coordinates for its original +0.5 rounding. The points
// crossing into JavaScript are signed calendar pixels around the applet center.
const int offset = 4096;
void writePetals(const live::Scene& scene) {
    for (const auto& pose : scene.poses) {
        const Point start = pose.center - center;
        polygon.moveto(start.x + offset, start.y + offset);
        for (const auto& curve : scene.contour) {
            const Point b = pose.map(curve.b) - center;
            const Point c = pose.map(curve.c) - center;
            const Point d = pose.map(curve.d) - center;
            polygon.curveto(b.x + offset, b.y + offset, c.x + offset, c.y + offset, d.x + offset, d.y + offset);
        }
        frame.push_back((pose.color.r << 16) | (pose.color.g << 8) | pose.color.b);
        frame.push_back(polygon.npts);
        for (int i = 0; i < polygon.npts; i++) {
            frame.push_back(polygon.xpts[i] - offset);
            frame.push_back(polygon.ypts[i] - offset);
        }
    }
}
}

void dragon::enter(const cal2panel& panel, double x, double y) {
    studio.reset(new live::Studio(panel));
    studio->enterFromCalendar(position(x, y));
    wheelRemainder = 0;
}

void dragon::leave() {
    studio.reset();
    sample.fill(0);
    input = {};
}

extern "C" {
EMSCRIPTEN_KEEPALIVE const float* flora_dragon_sample() { return sample.data(); }
EMSCRIPTEN_KEEPALIVE void flora_dragon_press(double x, double y, int secondary) {
    studio->press(position(x, y), secondary);
}
EMSCRIPTEN_KEEPALIVE void flora_dragon_move(double x, double y) {
    studio->move(position(x, y));
}
EMSCRIPTEN_KEEPALIVE void flora_dragon_release(double x, double y, int secondary) {
    studio->release(position(x, y), secondary);
}
EMSCRIPTEN_KEEPALIVE void flora_dragon_cancel() { studio->cancel(); }
EMSCRIPTEN_KEEPALIVE void flora_dragon_reset() {
    studio->reset();
    sample.fill(0);
    input = {};
    wheelRemainder = 0;
}
EMSCRIPTEN_KEEPALIVE void flora_dragon_wheel(double amount, int shift) {
    if (!shift && studio->instructions()) {
        studio->scrub(amount);
    } else {
        wheelRemainder += std::max(-57., std::min(amount, 57.));
        const int steps = static_cast<int>(wheelRemainder);
        studio->changeCopies(steps);
        wheelRemainder -= steps;
    }
}

// One frame contains the live petals, the pen, then the fading outlines.
// A petal record holds RGB, vertex count and that many pairs of coordinates.
EMSCRIPTEN_KEEPALIVE const int* flora_dragon_frame(double dt) {
    if (!studio) return nullptr;
    studio->advance(dt);
    const auto scene = studio->scene();
    sampleStudio(scene);
    const auto& stroke = studio->stroke();
    const auto& echoes = studio->echoes();
    frame = {scene.instructions, studio->pair(), studio->count(), int(std::round(scene.fill * 255)),
             int(stroke.size()), int(echoes.size())};
    writePetals(scene);
    for (const auto& p : stroke) {
        frame.push_back(int(std::round(p.x - center.x)));
        frame.push_back(int(std::round(p.y - center.y)));
    }
    for (const auto& echo : echoes) {
        const double life = std::max(0., 1 - (studio->now() - echo.born) / 2.8);
        frame.push_back(int(255 * .17 * life * life));
        frame.push_back(int(echo.scene.poses.size()));
        writePetals(echo.scene);
    }
    return frame.data();
}
}
