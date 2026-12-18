#include "model.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace live {
namespace {
const double lower = -1.12, upper = 2.32;
const double refillDelay = 0.80;
const double releaseDuration = 0.18;
const std::size_t echoLimit = 5, strokeLimit = 60;
const std::array<std::array<int,2>,8> pairs = {{{4,6},{1,2},{6,7},{0,5},{3,0},{7,4},{2,5},{5,1}}};

double clamp(double x, double lo, double hi) { return std::max(lo, std::min(x, hi)); }
double mix(double a, double b, double u) { return a + (b - a) * u; }
double smooth(double s) { return s * s * (3 - 2 * s); }
Point interpolate(Point a, Point b, double u) { return a + (b - a) * u; }
double cross(Point a, Point b) { return a.x * b.y - a.y * b.x; }
Point rotate(Point p, double angle) {
    const double c = std::cos(angle), s = std::sin(angle);
    return {p.x * c - p.y * s, p.x * s + p.y * c};
}
Point bounded(Point p) { return {clamp(p.x, 0, side), clamp(p.y, 0, side)}; }

Petal preset(const cal2panel& source, int i) {
    return {source.as[i],source.bs[i],source.cs[i],source.ds[i],double(source.es[i]),
            double(source.fs[i]),source.gs[i],double(source.hs[i])};
}

Petal excursion(Petal shape, const Petal& midpoint, double u, double drive) {
    const double phase = clamp(u, 0, 1);
    const double lift = 4 * phase * (1 - phase);
    if (drive < 0) {
        // The middle of the axis detour makes the mirrored cubics retrace a line.
        const double weight = -drive * lift;
        shape.lo -= weight * midpoint.lo;
        shape.x -= weight * midpoint.x;
        shape.hi -= weight * midpoint.hi;
        shape.angle += weight * (-host::PI / 2 - midpoint.angle);
    } else {
        const double gap = drive * lift * (shape.tip - shape.y);
        shape.y += gap;
        shape.tip -= gap;
        shape.angle += 1.35 * drive * host::PI * std::sin(2 * host::PI * phase);
    }
    return shape;
}

typedef std::array<Cubic,4> Curves;

Contour read(const Curves& curves, std::uint16_t instructions) {
    Contour result = {};
    std::size_t index = 0;
    Point pen;
    for (const Cubic& cubic : curves) {
        for (const Cubic& half : cubic.halves()) {
            for (Cubic piece : half.halves()) {
                if (instructions & (1u << index)) piece = {piece.d,piece.c,piece.b,piece.a};
                const Point offset = pen - piece.a;
                result[index++] = {pen, piece.b + offset, piece.c + offset, piece.d + offset};
                pen = result[index-1].d;
            }
        }
    }
    return result;
}

template<std::size_t N>
void interpolateContour(std::array<Cubic,N>& from, const std::array<Cubic,N>& to, double weight) {
    for (std::size_t i = 0; i < from.size(); ++i) {
        Cubic& a = from[i];
        const Cubic& b = to[i];
        a = {interpolate(a.a, b.a, weight), interpolate(a.b, b.b, weight),
             interpolate(a.c, b.c, weight), interpolate(a.d, b.d, weight)};
    }
}

std::uint16_t shifted(std::uint16_t word, int steps) {
    return std::uint16_t((std::uint32_t(word) << steps) | (word >> (fragmentCount - steps)));
}

host::Color blend(host::Color a, host::Color b, double u) {
    return {int(std::round(mix(a.r,b.r,u))), int(std::round(mix(a.g,b.g,u))), int(std::round(mix(a.b,b.b,u)))};
}

void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}
}

Petal Petal::toward(const Petal& b, double u) const {
    return {mix(lo,b.lo,u), mix(armA,b.armA,u), mix(armB,b.armB,u), mix(angle,b.angle,u),
            mix(x,b.x,u), mix(y,b.y,u), mix(hi,b.hi,u), mix(tip,b.tip,u)};
}

std::array<Cubic,4> Petal::curves() const {
    const Point a(x - armA * std::cos(angle), y - armA * std::sin(angle));
    const Point b(x + armB * std::cos(angle), y + armB * std::sin(angle));
    return {{{{0,0},{lo,0},a,{x,y}}, {{x,y},b,{hi,tip},{0,tip}},
             {{0,tip},{-hi,tip},{-b.x,b.y},{-x,y}}, {{-x,y},{-a.x,a.y},{-lo,0},{0,0}}}};
}

double Petal::seam() const {
    if (x <= 0 || lo <= 0) return 0;
    const double a = x - armA * std::cos(angle), ay = y - armA * std::sin(angle);
    if (a + 2 * std::sqrt(lo * x / 3) >= 0) return 0;
    const double root = std::sqrt(std::max(0.0, 9 * a * a - 12 * lo * x));
    const double w0 = (-3 * a - root) / (2 * x), w1 = (-3 * a + root) / (2 * x);
    const double t0 = w0 / (1 + w0), t1 = w1 / (1 + w1);
    return std::abs((3 * (1 - t1) * ay + t1 * y) * t1 * t1 -
                    (3 * (1 - t0) * ay + t0 * y) * t0 * t0);
}

double Point::length() const { return std::hypot(x,y); }
Point Cubic::at(double u) const {
    const double t = 1 - u;
    return a * (t*t*t) + b * (3*t*t*u) + c * (3*t*u*u) + d * (u*u*u);
}
std::array<Cubic,2> Cubic::halves() const {
    const Point ab = (a+b)*0.5, bc = (b+c)*0.5, cd = (c+d)*0.5;
    const Point left = (ab+bc)*0.5, right = (bc+cd)*0.5, mid = (left+right)*0.5;
    return {{{a,ab,left,mid},{mid,right,cd,d}}};
}
Point Pose::map(Point local) const { return center + rotate(local * scale, angle); }

Contour closeContour(const Contour& contour, double strength) {
    Contour closed = {};
    const Point start = contour.front().a;
    const Point drift = (contour.back().d - start) * strength;
    const double step = 1.0 / fragmentCount;
    for (int i = 0; i < fragmentCount; ++i) {
        const double s = i * step, t = (i + 1) * step;
        const double b = smooth(s) + 2 * step * s * (1 - s);
        const double c = smooth(t) - 2 * step * t * (1 - t);
        const auto& segment = contour[i];
        const Point begin = i == 0 ? start : closed[i-1].d;
        const Point end = strength == 1 && i == fragmentCount - 1 ? start : segment.d - drift * smooth(t);
        closed[i] = {begin, segment.b - drift * b, segment.c - drift * c, end};
    }
    return closed;
}

void Studio::reset() {
    horizontal.clear();
    field = targetField = cursor = {side * -lower / (upper - lower), side * .5};
    seconds = spin = 0;
    initialScale = 0;
    morphStart = -1;
    relay = .76;
    opening = 0;
    closed = sealTarget = 1;
    pairIndex = 0;
    copies = 13;
    startLineage(0);
    ghosts.clear();
    cancel();
    calibrate(0);
}

void Studio::enterFromCalendar(Point position) {
    reset();
    orbit = true;
    const auto& p = reference;
    initial.petal = {p.a->val(), p.b->val(), p.c->val(), p.d->val(), double(p.e->val()),
                     double(p.f->val()), p.g->val(), double(p.h->val())};
    initial.color = {p.colr->val(), p.colg->val(), p.colb->val()};
    initialScale = std::min(.6, .1 + std::hypot(p.mx - 200., p.my - 200.) / 400.);
    spin = (host::currentTimeMillis() % 10000) * (2 * host::PI / 10000);
    field = targetField = bounded(position);
    opening = .29;
    relay = 1.55;
}

void Studio::advanceField(double dt) {
    const double before = field.x;
    field = interpolate(field, targetField, -std::expm1(-dt / .065));
    if (horizontal.empty()) {
        if (field.x == before) return;
        horizontal.push_back({before, 1.});
    }
    // Exponential weighting in animation time, including the shape at rest
    // before the first movement. Pause and repeated hit tests add no samples.
    const double decay = std::exp(-dt / .150);
    for (auto& sample : horizontal) sample.weight *= decay;
    if (std::abs(field.x - horizontal.back().x) < 1e-5) {
        horizontal.back().weight += 1 - decay;
        horizontal.back().x = field.x;
    } else horizontal.push_back({field.x, 1 - decay});
    while (horizontal.size() > 1 && (horizontal.front().weight < 1e-6 || horizontal.size() > 512))
        horizontal.pop_front();
    if (horizontal.size() == 1) horizontal.clear();
}

void Studio::advance(double dt) {
    const double untilRefill = refillAt - seconds;
    seconds += dt;
    if (orbit && dt > 0) advanceField(dt);
    spin = std::fmod(spin + dt * (0.36 + 0.18 * std::abs(opening)), 2 * host::PI);
    auto approachSeal = [this](double elapsed) {
        const double travel = refill == Refill::OnRelease && sealTarget == 1
            ? elapsed / releaseDuration : elapsed * 1.4;
        closed += clamp(sealTarget - closed, -travel, travel);
    };
    if (refillAt > 0 && untilRefill <= dt) {
        approachSeal(untilRefill);
        sealTarget = 1;
        approachSeal(dt - untilRefill);
        refillAt = 0;
    } else approachSeal(dt);
    if (!ghosts.empty() && seconds - ghosts.front().born > 2.8) ghosts.pop_front();
    const double gap = targetGeneration - generation;
    if (gap != 0) {
        const double speed = dt * 10;
        generation += clamp(gap * -std::expm1(-dt / .07), -speed, speed);
        if (std::abs(targetGeneration - generation) < 1e-5) generation = targetGeneration;
        const double wrap = std::floor(generation / lineageLength) * lineageLength;
        generation -= wrap;
        targetGeneration -= wrap;
    }
}

void Studio::startLineage(std::uint16_t seed) {
    // On sixteen addresses the XOR rule returns to the seed within sixteen steps.
    lineage[0] = seed;
    lineageLength = 1;
    auto word = seed;
    while (lineageLength < fragmentCount) {
        word ^= shifted(word, 1) ^ shifted(word, 3);
        if (word == seed) break;
        lineage[lineageLength++] = word;
    }
    generation = targetGeneration = 0;
}

std::uint16_t Studio::instructions() const {
    return lineage[static_cast<int>(std::round(generation)) % lineageLength];
}

void Studio::remember() {
    if (ghosts.size() == echoLimit) ghosts.pop_front();
    ghosts.push_back({scene(), seconds});
}

Studio::Preset Studio::currentPreset(int endpoint, bool settled) const {
    const int index = pairs[pairIndex][endpoint];
    const Preset to = {preset(reference, index), reference.cols[index]};
    const double elapsed = (seconds - morphStart) * 1000;
    if (settled || morphStart < 0 || elapsed >= reference.gdur) return to;
    const Preset& from = morphFrom[endpoint];
    if (elapsed == 0) return from;

    // Calendar efloat/eint easing. Keep the full angular excursion and
    // truncate the difference before adding the destination RGB channel.
    const double t = 1 - elapsed / reference.gdur;
    const double remaining = t * t * t;
    auto channel = [remaining](int a, int b) { return b + int((a - b) * remaining); };
    return {from.petal.toward(to.petal, 1 - remaining),
            {channel(from.color.r, to.color.r), channel(from.color.g, to.color.g),
             channel(from.color.b, to.color.b)}};
}

void Studio::nextPair() {
    if (orbit) {
        // Retarget both ends of the pointer range, even halfway through
        // another click. Motion and cuts keep using the live geometry.
        morphFrom = {{currentPreset(0), currentPreset(1)}};
        morphStart = seconds;
    } else remember();
    pairIndex = (pairIndex + 1) % static_cast<int>(pairs.size());
    calibrate(reference.gdur / 1000.);
}

void Studio::seal() { sealTarget = sealTarget < .5 ? 1 : 0; }
void Studio::changeCopies(int steps) {
    const int next = std::max(3, std::min(57, copies + steps));
    if (next == copies) return;
    copies = next;
    calibrate(releaseDuration);
}

void Studio::scrub(double steps) {
    if (lineageLength > 1 && steps != 0) {
        targetGeneration = generation + clamp(targetGeneration - generation + steps, -4, 4);
        calibrate(releaseDuration);
    }
}

void Studio::steer(Point p) { targetField = bounded(p); }

void Studio::press(Point p, bool secondary) {
    if (cutting || pulling) return;
    targetField = field;
    start = previous = cursor = orbit ? p : bounded(p);
    travelled = false;
    if (secondary) {
        pulling = true;
        beforeRelay = relay;
        beforeOpening = opening;
    } else {
        cutting = true;
        crossed = false;
        // The web page only starts a stroke once it has ruled out a click.
        if (refill == Refill::OnRelease) sealTarget = 0;
        else refillAt = seconds + refillDelay;
        incision = {cursor};
    }
}

bool Studio::move(Point p) {
    const bool alreadyCrossed = crossed;
    cursor = orbit ? p : bounded(p);
    if ((cursor - start).length() >= 7) travelled = true;
    if (pulling) {
        opening = clamp(beforeOpening + (cursor.x - start.x) / 270, -1, 1);
        relay = clamp(beforeRelay + (cursor.y - start.y) / 155, 0, 3.2);
    } else if (cutting) {
        if ((cursor - previous).length() >= 1) {
            if (incision.size() == strokeLimit) incision.pop_front();
            incision.push_back(cursor);
            if (!crossed) {
                const int hit = firstCrossing(previous, cursor);
                if (hit >= 0) {
                    remember();
                    // The next cut branches from the nearest inherited construction.
                    startLineage(std::uint16_t(instructions() ^ (1u << hit)));
                    calibrate(releaseDuration);
                    sealTarget = 0;
                    if (refill == Refill::OnHold) refillAt = seconds + refillDelay;
                    crossed = true;
                }
            }
            previous = cursor;
        }
    } else if (orbit) targetField = bounded(cursor);
    else field = cursor;
    return crossed && !alreadyCrossed;
}

bool Studio::release(Point p, bool secondary) {
    if (secondary ? !pulling : !cutting) return false;
    const bool hit = move(p);
    if (!travelled && !crossed) {
        if (secondary) seal();
        else if (refillAt > 0) nextPair();
    }
    cancel();
    return hit;
}

void Studio::cancel() {
    // Both release and lost pointer capture finish the temporary outline.
    if (pulling && travelled) calibrate(releaseDuration);
    if (cutting && refill == Refill::OnRelease) sealTarget = 1;
    cutting = pulling = crossed = false;
    refillAt = 0;
    incision.clear();
}

Scene Studio::layout(Point field, double generation, double closed, double growth, bool settled) const {
    const Preset a = currentPreset(0, settled), b = currentPreset(1, settled);
    const Petal midpoint = a.petal.toward(b.petal, .5);
    const double drive = 2 * field.y / side - 1;
    const double closure = smooth(clamp(closed / .78, 0, 1));
    const double pull = std::abs(opening) * growth;
    const double pullAtSeam = 23 * pull + 16 * std::max(0.0, relay - .76);
    struct Shape { Curves curves; double scale, step; };
    auto shapeAt = [&](double x) {
        const double u = mix(lower, upper, x / side);
        Petal petal = excursion(a.petal.toward(b.petal,u), midpoint, u, drive);
        const double distance = Point(x - side*.5, field.y - side*.5).length();
        double scale = .31 + .92 * clamp(distance / (side*.61), 0, 1);
        if (growth < 1) {
            petal = initial.petal.toward(petal, growth);
            scale = mix(initialScale, scale, growth);
        }
        const double split = std::min(105.0, petal.seam() * .42);
        const double step = std::min(42.0, (split + pullAtSeam) * scale * relay * .53) * growth;
        const double zoom = settled ? 1 : pageZoom(x, drive, closure, growth);
        return Shape{petal.curves(), scale * zoom, step * zoom};
    };
    Shape shape = shapeAt(field.x);
    if (!settled && !horizontal.empty()) {
        // Blend after the nonlinear excursion, seam and zoom. Subdivision,
        // incision and closure are linear, so apply them once to the four
        // averaged curves. Weight local points by their displayed scale.
        double total = horizontal.back().weight;
        for (auto it = horizontal.rbegin() + 1; it != horizontal.rend(); ++it) {
            const Shape prior = shapeAt(it->x);
            total += it->weight;
            const double w = it->weight / total;
            shape.scale = mix(shape.scale, prior.scale, w);
            shape.step = mix(shape.step, prior.step, w);
            interpolateContour(shape.curves, prior.curves, w * prior.scale / shape.scale);
        }
    }

    const double u = mix(lower, upper, field.x / side);
    host::Color base = blend(a.color, b.color, clamp(u,0,1));
    if (growth < 1) base = blend(initial.color, base, growth);
    Scene out;
    out.instructions = instructions();
    out.sealed = closure;
    out.fill = smooth(clamp((closed - .78) / (1 - .78), 0, 1));
    const int first = static_cast<int>(generation) % lineageLength;
    auto contour = read(shape.curves, lineage[first]);
    const double fraction = generation - std::floor(generation);
    if (fraction > 0) {
        const int next = (first + 1) % lineageLength;
        interpolateContour(contour, read(shape.curves, lineage[next]), fraction);
    }
    out.contour = closeContour(contour, closure);
    out.poses.reserve(copies);
    const double rotation = orbit ? spin : 0;
    Point origin, center;
    for (int i = 1; i <= copies; i++) {
        const double angle = (spin - rotation) + (i*360 / (copies+1)) * host::PI / 180;
        const double aim = opening >= 0 ? host::PI : 0;
        const Point radial(-std::sin(angle), std::cos(angle));
        const Point strand(opening >= 0 ? .42 : -.42, .16 * (i % 2 ? -1 : 1));
        const auto shade = blend(host::Color::black, base, .12 + .88 * i / copies);
        out.poses.push_back({origin, rotation + mix(angle,aim,pull), shape.scale, shade});
        center = center + origin * (1.0 / copies);
        origin = origin + interpolate(radial,strand,pull) * shape.step;
    }
    for (Pose& pose : out.poses) {
        const Point offset = pose.center - center;
        pose.center = Point(side*.5,side*.5) + (orbit ? rotate(offset, spin) : offset);
    }
    return out;
}

namespace {
// A rigid rotation leaves the distance to the calendar center unchanged.
// Measure in local coordinates so the phase of the spin cannot affect zoom.
double radiusOf(const Scene& scene, const Contour& contour) {
    std::array<Point, fragmentCount * 8 + 1> samples;
    int n = 0;
    for (const auto& curve : contour)
        for (int j = 0; j < 8; ++j) samples[n++] = curve.at(j / 8.);
    samples[n] = contour.back().d;
    double squared = 0;
    for (const auto& pose : scene.poses) {
        const Point offset = rotate(pose.center - Point(side*.5,side*.5), -pose.angle);
        for (Point p : samples) {
            const Point q = offset + p * pose.scale;
            squared = std::max(squared, q.x*q.x + q.y*q.y);
        }
    }
    return std::sqrt(squared);
}
}

void Studio::setPageRadius(double radius) {
    if (radius == pageRadius) return;
    pageRadius = radius;
    calibrate(0);
}

double Studio::profileProgress() const {
    if (profileDuration <= 0) return 1;
    const double t = 1 - clamp((seconds - profileStart) / profileDuration, 0, 1);
    return 1 - t*t*t;
}

void Studio::calibrate(double duration) {
    if (pageRadius <= 0) return;
    const double progress = profileProgress();
    const double target = std::fmod(std::fmod(targetGeneration, lineageLength) + lineageLength, lineageLength);
    auto gain = [this](double radius) {
        // Leave the large lateral extrapolations alone. The extra few pixels
        // let the moving edge cross the last row even between display frames.
        return clamp((pageRadius + 4) / std::max(1., radius), 1., 6.);
    };
    for (std::size_t i = 0; i < profile.size(); ++i) {
        auto& from = previousProfile[i];
        from = {mix(from.open, profile[i].open, progress), mix(from.sealed, profile[i].sealed, progress)};
        const Point bottom(double(i) * side / (profile.size() - 1), side);
        const Scene view = layout(bottom, target, 0, 1, true);
        const double open = gain(radiusOf(view, view.contour));
        const double sealed = lineageLength == 1 && !lineage[0] ? open
            : gain(radiusOf(view, closeContour(view.contour, 1)));
        profile[i] = {open, sealed};
    }
    // At a seam the ring can suddenly contract between two samples. Give
    // each interval the reach of its shorter neighbour on both sides.
    Reach left = profile.front();
    for (std::size_t i = 0; i < profile.size(); ++i) {
        const Reach here = profile[i], right = profile[std::min(i + 1, profile.size() - 1)];
        profile[i] = {std::max({left.open, here.open, right.open}),
                      std::max({left.sealed, here.sealed, right.sealed})};
        left = here;
    }
    profileStart = seconds;
    profileDuration = duration;
}

double Studio::pageZoom(double position, double drive, double closure, double growth) const {
    if (pageRadius <= 0 || drive <= 0) return 1;
    const double x = position / side * (profile.size() - 1);
    const std::size_t i = std::min(std::size_t(x), profile.size() - 2);
    auto sample = [&](const Profile& p) {
        auto at = [&](Reach r) { return mix(r.open, r.sealed, closure); };
        return mix(at(p[i]), at(p[i+1]), x - i);
    };
    const double gain = mix(sample(previousProfile), sample(profile), profileProgress());
    return 1 + (gain - 1) * drive * drive * growth;
}

Scene Studio::scene() const {
    const double growth = initialScale > 0 ? smooth(std::min(1., seconds / .95)) : 1;
    return layout(field, generation, closed, growth, false);
}

int Studio::firstCrossing(Point from, Point to) const {
    const Scene view = scene();
    const Point travel = to - from;
    double nearest = std::numeric_limits<double>::infinity();
    int hit = -1;
    // Search in painter's order from front to back so equal hits take the visible copy.
    for (auto pose = view.poses.rbegin(); pose != view.poses.rend(); ++pose) {
        for (int i = 0; i < fragmentCount; ++i) {
            const Cubic& curve = view.contour[i];
            Point before = pose->map(curve.a);
            for (int j = 1; j <= 6; ++j) {
                const Point p = pose->map(curve.at(j / 6.0)), edge = p - before;
                const double determinant = cross(travel,edge);
                if (std::abs(determinant) > 1e-8) {
                    const Point offset = before - from;
                    const double along = cross(offset,edge) / determinant, across = cross(offset,travel) / determinant;
                    if (along >= 0 && along <= 1 && across >= 0 && across <= 1 && along < nearest) {
                        nearest = along;
                        hit = i;
                    }
                }
                before = p;
            }
        }
    }
    return hit;
}

void validateModel(const cal2panel& reference) {
    Studio a(reference);
    require(a.scene().poses.size() == 13 && a.scene().sealed == 1, "Opening flower");
    a.changeCopies(999);
    require(a.count() == 57, "Bounded copy count");
    a.reset();
    a.move({side * (.5 - lower) / (upper - lower),0});
    for (const auto& c : a.scene().contour) {
        require(std::max(std::max(std::abs(c.a.x),std::abs(c.b.x)),std::max(std::abs(c.c.x),std::abs(c.d.x))) < 1e-9,
                "The axis detour still reaches a zero-width contour");
    }
    for (std::size_t pair = 0; pair < pairs.size(); ++pair) {
        for (double x : {0.,side*.5,double(side)}) {
            for (double y : {0.,side*.5,double(side)}) {
                a.move({x,y});
                for (const auto& c : a.scene().contour)
                    require(c.a.length() < 4000 && c.b.length() < 4000 && c.c.length() < 4000 && c.d.length() < 4000,
                            "Extreme extrapolation stays within the vector renderer's domain");
            }
        }
        a.nextPair();
    }
    a.reset();
    a.press({480,480},true);
    a.move({850,650});
    a.release({850,650},true);
    require(a.handoff() == 1 && a.pair() == 0, "Pulling the relay");
    a.press({800,700},true);
    a.release({800,700},true);
    a.advance(.8);
    require(a.scene().sealed == 0, "Secondary click opens the silhouette");
    a.seal();
    a.advance(.8);
    const auto closed = a.scene().contour;
    require((closed.front().a - closed.back().d).length() == 0, "Exact closure in the live model");
    a.reset();
    a.press({338,480},false);
    a.release({338,480},false);
    require(a.pair() == 1, "Primary click advances the pair");
    a.reset();
    // Cross a real displayed half-curve without moving its parameter field.
    a.move({480,480});
    const Scene seed = a.scene();
    const Pose pose = seed.poses.back();
    const Cubic cubic = seed.contour[3];
    const Point mid = pose.map(cubic.at(.5));
    Point tangent = pose.map(cubic.at(.6)) - pose.map(cubic.at(.4));
    const Point crosswise(-tangent.y,tangent.x);
    const Point normal = crosswise * (55 / crosswise.length());
    a.press(mid-normal,false);
    a.move(mid+normal);
    require(a.instructions() != 0, "A mouse cut writes into the visible contour");
    const auto previous = a.instructions();
    a.advance(.75);
    require(a.scene().fill == 0, "A held cut first exposes the inherited outline");
    a.advance(.85);
    require(a.scene().sealed == 1 && a.scene().fill == 1 && a.instructions() != 0,
            "The same held cut fills the altered petals");
    const auto filled = a.scene();
    a.advance(4);
    require(a.instructions() == previous && (a.scene().contour[3].c - filled.contour[3].c).length() == 0,
            "The inherited contour holds its phase without scroll input");
    a.scrub(1);
    a.advance(.03);
    const auto between = a.scene();
    require(a.instructions() == previous, "A single update has not snapped to the next generation");
    a.advance(.9);
    const auto next = a.scene();
    require(a.instructions() != previous && next.fill == 1, "The wheel advances a filled generation");
    bool intermediate = false;
    for (std::size_t i = 0; i < next.contour.size(); ++i) {
        const auto start = filled.contour[i].c, end = next.contour[i].c;
        const auto during = between.contour[i].c;
        if ((during-start).length() > 1e-6 && (during-end).length() > 1e-6) intermediate = true;
    }
    require(intermediate && between.fill == 1 && (between.contour.front().a - between.contour.back().d).length() == 0,
            "Intermediate wheel geometry stays closed and filled");
    a.scrub(-1);
    a.advance(.9);
    require(a.instructions() == previous && (a.scene().contour[3].c - filled.contour[3].c).length() < 1e-9,
            "Reversing the wheel restores the same inherited contour");
    a.scrub(-.5);
    a.advance(.9);
    a.scrub(.5);
    a.advance(.9);
    require((a.scene().contour[3].c - filled.contour[3].c).length() < 1e-9,
            "Fractional trackpad scrubbing reverses across the wrap");
    a.release(mid+normal,false);
    for (int i = 0; i < 80; ++i) a.advance(.4);
    require(a.echoes().size() <= echoLimit, "Bounded echoes");

    a.reset();
    a.move({480,480});
    a.press(mid-normal,false);
    a.move(mid+normal);
    require(a.instructions() != 0, "The quick cut hits a contour");
    a.release(mid+normal,false);
    a.advance(2);
    require(a.scene().fill == 0, "Releasing early leaves the inherited outline open");
    a.press(mid+normal,false);
    a.advance(2);
    a.release(mid+normal,false);
    require(a.scene().fill == 1 && a.pair() == 0, "A stationary hold fills without advancing the pair");
}
}
