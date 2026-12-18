#include "dragon.hpp"
#include "silhouette.hpp"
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
std::vector<int> frame;
Point input;
std::array<float, 16> sample;

Point position(double x, double y) {
    input = Point(x, y);
    return center + input;
}

// Keep a single explicit record for the bitmap. Sample the live cubics
// before the renderer flattens them into polygons.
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

// Keep eight fractional bits through projection. Only the browser knows
// the final zoom, calendar center and pixel grid.
void writePoint(Point p) {
    frame.push_back(int(std::round(p.x * 256)));
    frame.push_back(int(std::round(p.y * 256)));
}

void writePetals(const live::Scene& scene, bool live) {
    const auto outline = dragon::flatten(scene.contour);
    const auto solid = live && scene.instructions && scene.fill > 0
        ? dragon::silhouette(outline) : dragon::Path();
    if (live) frame.push_back(int(solid.size()));
    for (const auto& pose : scene.poses) {
        const Point start = pose.center - center;
        const double c = pose.scale * std::cos(pose.angle), s = pose.scale * std::sin(pose.angle);
        auto project = [&](Point p) { writePoint(start + Point(c*p.x - s*p.y, s*p.x + c*p.y)); };
        frame.push_back((pose.color.r << 16) | (pose.color.g << 8) | pose.color.b);
        frame.push_back(int(outline.size()));
        for (Point p : outline) project(p);
        for (Point p : solid) project(p);
    }
}
}

void dragon::enter(const cal2panel& panel, double x, double y) {
    studio.reset(new live::Studio(panel, live::Refill::OnRelease));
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
EMSCRIPTEN_KEEPALIVE void flora_dragon_page_radius(double radius) { studio->setPageRadius(radius); }
EMSCRIPTEN_KEEPALIVE void flora_dragon_steer(double x, double y) {
    // Keep the sample and incision guide at the unmodified pen position.
    studio->steer(center + Point(x, y));
}
EMSCRIPTEN_KEEPALIVE void flora_dragon_next_pair() { studio->nextPair(); }
EMSCRIPTEN_KEEPALIVE void flora_dragon_press(double x, double y, int secondary) {
    studio->press(position(x, y), secondary);
}
EMSCRIPTEN_KEEPALIVE int flora_dragon_move(double x, double y) {
    return studio->move(position(x, y));
}
EMSCRIPTEN_KEEPALIVE int flora_dragon_release(double x, double y, int secondary) {
    return studio->release(position(x, y), secondary);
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
// Word 6 gives the extra fill vertex count per live petal. Each record holds
// RGB, line vertex count, line coordinates and optional fill coordinates.
EMSCRIPTEN_KEEPALIVE const int* flora_dragon_frame(double dt) {
    if (!studio) return nullptr;
    studio->advance(dt);
    const auto scene = studio->scene();
    sampleStudio(scene);
    const auto& stroke = studio->stroke();
    const auto& echoes = studio->echoes();
    frame = {scene.instructions, studio->pair(), studio->count(), int(std::round(scene.fill * 255)),
             int(stroke.size()), int(echoes.size())};
    writePetals(scene, true);
    for (const auto& p : stroke) writePoint(p - center);
    for (const auto& echo : echoes) {
        const double life = std::max(0., 1 - (studio->now() - echo.born) / 2.8);
        frame.push_back(int(255 * .17 * life * life));
        frame.push_back(int(echo.scene.poses.size()));
        writePetals(echo.scene, false);
    }
    return frame.data();
}
}
