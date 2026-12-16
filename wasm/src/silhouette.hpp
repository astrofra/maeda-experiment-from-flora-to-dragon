#pragma once

#include "live/model.hpp"
#include <algorithm>
#include <cmath>
#include <map>
#include <utility>
#include <vector>

namespace dragon {
using live::Point;
using Path = std::vector<Point>;

// Subdivide in the petal's own coordinates. Two copies of a moving curve
// must use the same vertices, independent of their angle on the screen.
inline Path flatten(const live::Contour& contour) {
    Path path;
    path.push_back(contour.front().a);
    for (const auto& curve : contour) {
        // The chord error is bounded by 1/8 of the maximum second
        // derivative on each interval. Aim for 1/8 of a calendar pixel.
        const double bend = std::max((curve.a - curve.b*2 + curve.c).length(),
                                     (curve.b - curve.c*2 + curve.d).length());
        const int steps = std::max(1, int(std::ceil(std::sqrt(6 * bend))));
        for (int i = 1; i < steps; ++i) path.push_back(curve.at(double(i) / steps));
        path.push_back(curve.d);
    }
    return path;
}

// A sealed incision may cross itself or retrace an edge. Split at the
// crossings and walk the unbounded face of the resulting planar graph.
// This fills all enclosed loops and leaves recesses open to the outside.
inline Path silhouette(const Path& path) {
    if (path.size() < 3) return {};
    std::map<std::pair<int,int>, int> ids;
    Path points;
    auto vertex = [&](Point p) {
        // Merge coincident intersections at subpixel precision.
        const auto key = std::make_pair(int(std::round(p.x * 65536)), int(std::round(p.y * 65536)));
        const auto entry = ids.emplace(key, int(points.size()));
        if (entry.second) points.emplace_back(key.first / 65536., key.second / 65536.);
        return entry.first->second;
    };
    struct Edge { int a, b; std::vector<int> stops; };
    std::vector<Edge> edges;
    int a = vertex(path.back());
    for (Point p : path) {
        const int b = vertex(p);
        if (a != b) edges.push_back({a, b, {a, b}});
        a = b;
    }
    if (edges.empty()) return {};
    auto cross = [](Point u, Point v) { return u.x*v.y - u.y*v.x; };
    auto dot = [](Point u, Point v) { return u.x*v.x + u.y*v.y; };
    for (std::size_t i = 0; i < edges.size(); ++i) {
        Edge& e = edges[i];
        const Point start = points[e.a], u = points[e.b] - start;
        for (std::size_t j = 0; j < i; ++j) {
            Edge& f = edges[j];
            const Point offset = points[f.a] - start, v = points[f.b] - points[f.a];
            const double det = cross(u, v);
            if (det == 0) {
                if (cross(offset, u) != 0) continue;
                // Overlapping collinear segments must share their endpoints.
                for (int k : {e.a, e.b})
                    if (dot(points[k]-points[f.a], points[k]-points[f.b]) < 0) f.stops.push_back(k);
                for (int k : {f.a, f.b})
                    if (dot(points[k]-start, points[k]-points[e.b]) < 0) e.stops.push_back(k);
                continue;
            }
            if (e.a == f.a || e.a == f.b || e.b == f.a || e.b == f.b) continue;
            const double t = cross(offset, v) / det, s = cross(offset, u) / det;
            if (t < 0 || t > 1 || s < 0 || s > 1) continue;
            const int k = vertex(start + u*t);
            e.stops.push_back(k);
            f.stops.push_back(k);
        }
    }

    std::vector<std::vector<int>> neighbors(points.size());
    for (Edge& e : edges) {
        const Point start = points[e.a], u = points[e.b] - start;
        std::sort(e.stops.begin(), e.stops.end(), [&](int l, int r) {
            return dot(points[l]-start, u) < dot(points[r]-start, u);
        });
        int prev = e.a;
        for (int k : e.stops) {
            if (prev == k) continue;
            neighbors[prev].push_back(k);
            neighbors[k].push_back(prev);
            prev = k;
        }
    }
    for (std::size_t i = 0; i < points.size(); ++i) {
        auto& around = neighbors[i];
        std::sort(around.begin(), around.end(), [&](int l, int r) {
            const Point u = points[l] - points[i], v = points[r] - points[i];
            const double left = std::atan2(u.y, u.x), right = std::atan2(v.y, v.x);
            return left == right ? l < r : left < right;
        });
        around.erase(std::unique(around.begin(), around.end()), around.end());
    }

    // At the leftmost vertex, the lowest outgoing angle borders the
    // exterior. At each junction take the next edge after the reverse edge.
    const int first = ids.begin()->second;
    int from = first, to = neighbors[first].front();
    Path outer;
    do {
        outer.push_back(points[from]);
        const auto& around = neighbors[to];
        auto next = std::find(around.begin(), around.end(), from) + 1;
        from = to;
        to = next == around.end() ? around.front() : *next;
    } while (from != first || to != neighbors[first].front());
    return outer;
}
}
