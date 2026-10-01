/* Ctm.java's matrix evaluation and 16.16 recursive subdivision, in C17. */
#include "flora.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

void matrix_identity(float m[9]) {
    const float identity[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    memcpy(m, identity, sizeof identity);
}

static void premultiply(float m[9], const float a[9]) {
    float b[9];
    memcpy(b, m, sizeof b);
    m[0] = a[0]*b[0] + a[1]*b[3] + a[2]*b[6];
    m[1] = a[0]*b[1] + a[1]*b[4] + a[2]*b[7];
    m[2] = 0.0f;
    m[3] = a[3]*b[0] + a[4]*b[3] + a[5]*b[6];
    m[4] = a[3]*b[1] + a[4]*b[4] + a[5]*b[7];
    m[5] = 0.0f;
    m[6] = a[6]*b[0] + a[7]*b[3] + a[8]*b[6];
    m[7] = a[6]*b[1] + a[7]*b[4] + a[8]*b[7];
    m[8] = 1.0f;
}

void matrix_translate(float m[9], float x, float y) {
    const float a[9] = {1, 0, 0, 0, 1, 0, x, y, 1};
    premultiply(m, a);
}

void matrix_scale(float m[9], float x, float y) {
    const float a[9] = {x, 0, 0, 0, y, 0, 0, 0, 1};
    premultiply(m, a);
}

void matrix_rotate(float m[9], float degrees) {
    double angle = (double)degrees * 3.14159265358979323846 / 180.0;
    float co = (float)cos(angle), si = (float)sin(angle);
    const float a[9] = {co, si, 0, -si, co, 0, 0, 0, 1};
    premultiply(m, a);
}

void path_init(Path *p) {
    *p = (Path){0};
    matrix_identity(p->matrix);
}

void path_free(Path *p) {
    free(p->points);
    *p = (Path){0};
}

static Point transform(const Path *p, float x, float y) {
    const float *m = p->matrix;
    Point point = {java_int(x*m[0] + y*m[3] + m[6] + 0.5f),
                   java_int(x*m[1] + y*m[4] + m[7] + 0.5f)};
    return point;
}

static void append(Path *p, Point point) {
    if (p->failed) return;
    if (p->count == p->capacity) {
        if (p->capacity > SIZE_MAX / sizeof(Point) - 256) { p->failed = true; return; }
        size_t capacity = p->capacity + 256;
        Point *points = realloc(p->points, capacity * sizeof *points);
        if (!points) { p->failed = true; return; }
        p->points = points;
        p->capacity = capacity;
    }
    p->points[p->count++] = point;
}

void path_move(Path *p, float x, float y) {
    p->count = 0;
    append(p, transform(p, x, y));
}

static int32_t midpoint(int32_t a, int32_t b) {
    return java_shift(java_bits((uint32_t)a + (uint32_t)b), 1);
}

static Point mid(Point a, Point b) {
    return (Point){midpoint(a.x, b.x), midpoint(a.y, b.y)};
}

static int32_t distance_part(int32_t a, int32_t b) {
    uint32_t delta = a < b ? (uint32_t)b - (uint32_t)a : (uint32_t)a - (uint32_t)b;
    return java_shift(java_bits(delta), 16);
}

static bool subdivide(Point a, Point b) {
    int32_t dx = distance_part(a.x, b.x), dy = distance_part(a.y, b.y);
    return java_bits((uint32_t)dx + (uint32_t)dy) > 10;
}

static void bezier(Path *p, Point a, Point b, Point c, Point d) {
    if (p->failed) return;
    Point ab = mid(a, b), bc = mid(b, c), cd = mid(c, d);
    Point abc = mid(ab, bc), bcd = mid(bc, cd), center = mid(abc, bcd);
    if (subdivide(a, center)) bezier(p, a, ab, abc, center);
    Point rounded = {java_shift(java_bits((uint32_t)center.x + 32768u), 16),
                     java_shift(java_bits((uint32_t)center.y + 32768u), 16)};
    append(p, rounded);
    if (subdivide(center, d)) bezier(p, center, bcd, cd, d);
}

static Point fixed(Point point) {
    return (Point){java_bits((uint32_t)point.x << 16), java_bits((uint32_t)point.y << 16)};
}

void path_curve(Path *p, float ax, float ay, float bx, float by, float x, float y) {
    if (p->failed || !p->count) return;
    Point a = transform(p, ax, ay), b = transform(p, bx, by), end = transform(p, x, y);
    bezier(p, fixed(p->points[p->count - 1]), fixed(a), fixed(b), fixed(end));
    append(p, end);
}
