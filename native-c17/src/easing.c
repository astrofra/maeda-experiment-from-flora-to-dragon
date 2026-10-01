/* Direct translation of desktop/src/main/java/{efloat,eint}.java. */
#include "flora.h"
#include <limits.h>
#include <math.h>

int32_t java_bits(uint32_t value) {
    return value <= INT32_MAX ? (int32_t)value : -1 - (int32_t)(UINT32_MAX - value);
}

int32_t java_shift(int32_t value, unsigned bits) {
    bits &= 31u;
    if (bits == 0) return value;
    uint32_t shifted = (uint32_t)value >> bits;
    if (value < 0) shifted |= UINT32_MAX << (32u - bits);
    return java_bits(shifted);
}

int32_t java_int(float value) {
    if (isnan(value)) return 0;
    if (value >= 2147483648.0f) return INT32_MAX;
    if (value <= -2147483648.0f) return INT32_MIN;
    return (int32_t)value;
}

void float_next(FloatEase *v, float target) {
    v->from = v->current;
    v->to = target;
    v->start = -1;
    v->done = false;
    v->current = target;
}

void int_next(IntEase *v, int32_t target) {
    v->from = v->current;
    v->to = target;
    v->start = -1;
    v->done = false;
    v->current = target;
}

float float_value(FloatEase *v, int64_t now) {
    if (v->start == -1) { v->start = now; return v->from; }
    int64_t dt = now - v->start;
    if (dt >= v->duration) { v->done = true; v->current = v->to; return v->to; }
    dt = v->duration - dt;
    int64_t top = dt * dt * dt;
    int64_t bot = v->duration * v->duration * v->duration;
    v->current = (float)top * (v->from - v->to) / (float)bot + v->to;
    return v->current;
}

int32_t int_value(IntEase *v, int64_t now) {
    if (v->start == -1) { v->start = now; return v->from; }
    int64_t dt = now - v->start;
    if (dt >= v->duration) { v->done = true; v->current = v->to; return v->to; }
    dt = v->duration - dt;
    int64_t top = dt * dt * dt;
    int64_t bot = v->duration * v->duration * v->duration;
    /* Flora's duration is 2000 ms and its integer targets are 0..348. */
    v->current = (int32_t)(top * (v->from - v->to) / bot + v->to);
    return v->current;
}
