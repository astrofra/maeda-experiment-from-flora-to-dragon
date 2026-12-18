#pragma once

#include "cal2panel.hpp"
#include <array>
#include <cstdint>
#include <deque>
#include <vector>

namespace live {
const int side = 960;
const int fragmentCount = 16;

struct Point {
    double x, y;
    Point(double x = 0, double y = 0) : x(x), y(y) {}
    Point operator+(Point b) const { return {x + b.x, y + b.y}; }
    Point operator-(Point b) const { return {x - b.x, y - b.y}; }
    Point operator*(double s) const { return {x * s, y * s}; }
    double length() const;
};

struct Cubic {
    Point a, b, c, d;
    Point at(double u) const;
    std::array<Cubic,2> halves() const;
};
typedef std::array<Cubic,fragmentCount> Contour;

struct Petal {
    double lo, armA, armB, angle, x, y, hi, tip;
    Petal toward(const Petal& b, double u) const;
    std::array<Cubic,4> curves() const;
    double seam() const;
};

struct Pose {
    Point center;
    double angle, scale;
    host::Color color;
    Point map(Point local) const;
};

struct Scene {
    Contour contour;
    std::vector<Pose> poses;
    double sealed = 1;
    double fill = 1;
    std::uint16_t instructions = 0;
};

struct Echo {
    Scene scene;
    double born;
};

enum class Refill { OnHold, OnRelease };

class Studio {
    const cal2panel& reference;
    const Refill refill;
    // The calendar starts with its current flower and rotates the whole
    // arrangement around the clock, even when the copies form a chain.
    bool orbit = false;
    struct Preset {
        Petal petal;
        host::Color color;
    };
    Preset initial = {};
    std::array<Preset,2> morphFrom = {};
    double morphStart = -1;
    double initialScale = 0;
    Point field, targetField, cursor, start, previous;
    double seconds = 0, spin = 0, refillAt = 0;
    double relay = 0.76, opening = 0, beforeRelay = 0, beforeOpening = 0;
    double closed = 1, sealTarget = 1;
    int pairIndex = 0, copies = 13;
    bool cutting = false, pulling = false, crossed = false, travelled = false;
    std::array<std::uint16_t, fragmentCount> lineage = {};
    int lineageLength = 1;
    double generation = 0, targetGeneration = 0;
    std::deque<Echo> ghosts;
    std::deque<Point> incision;

    // Keep only horizontal positions. All of them use the current height,
    // morph, cut and rotation when the calendar builds the next frame.
    struct HorizontalSample { double x, weight; };
    std::deque<HorizontalSample> horizontal;
    void advanceField(double dt);

    // At the foot of the page, each horizontal setting has its own reach.
    // Store both ends of a cut so closing it needs no further measurements.
    struct Reach { double open, sealed; };
    typedef std::array<Reach, 257> Profile;
    Profile profile = {}, previousProfile = {};
    double pageRadius = 0, profileStart = 0, profileDuration = 0;
    void calibrate(double duration);
    double profileProgress() const;
    double pageZoom(double x, double drive, double closure, double growth) const;
    Scene layout(Point field, double generation, double closed, double growth, bool settled) const;
    void remember();
    Preset currentPreset(int endpoint, bool settled = false) const;
    void startLineage(std::uint16_t seed);
    int firstCrossing(Point from, Point to) const;
public:
    explicit Studio(const cal2panel& reference, Refill refill = Refill::OnHold)
        : reference(reference), refill(refill) { reset(); }
    void enterFromCalendar(Point position);
    void reset();
    void advance(double dt);
    void setPageRadius(double radius);
    void steer(Point p);
    // True only on the segment that makes the first incision of a stroke.
    bool move(Point p);
    void press(Point p, bool secondary);
    bool release(Point p, bool secondary);
    void cancel();
    void changeCopies(int steps);
    void scrub(double steps);
    void nextPair();
    void seal();
    Scene scene() const;
    double now() const { return seconds; }
    int count() const { return copies; }
    int pair() const { return pairIndex; }
    double closure() const { return closed; }
    double handoff() const { return opening; }
    std::uint16_t instructions() const;
    const std::deque<Echo>& echoes() const { return ghosts; }
    const std::deque<Point>& stroke() const { return incision; }
};

Contour closeContour(const Contour& contour, double strength);
void validateModel(const cal2panel& reference);
}
