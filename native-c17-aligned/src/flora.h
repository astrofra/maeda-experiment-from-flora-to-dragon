#ifndef FLORA_H
#define FLORA_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* Same responsibilities as native-sdl2/src/flora.hpp. No method pointers. */
enum { FLORA_SIZE = 400, FLORA_ERROR_SIZE = 1024 };
typedef struct { int month, day; } Date;
bool local_date(Date *date, char *error);
bool parse_date(const char *value, Date *date, char *error);
typedef struct { int x, y; } Point;

typedef struct { float a, b, current; int64_t start; } FloatTween;
void float_tween_init(FloatTween *tween);
void float_tween_next(FloatTween *tween, float value);
float float_tween_value(FloatTween *tween, int64_t time);
typedef struct { int a, b, current; int64_t start; } IntTween;
void int_tween_init(IntTween *tween);
void int_tween_next(IntTween *tween, int value);
int int_tween_value(IntTween *tween, int64_t time);

typedef struct { uint32_t *pixels; } Frame;
bool frame_init(Frame *frame, char *error);
void frame_destroy(Frame *frame);
void frame_clear(Frame *frame);
void frame_pixel(Frame *frame, int x, int y, uint32_t color);
bool frame_polygon(Frame *frame, const Point *points, size_t count, uint32_t color, char *error);
void frame_sprite(Frame *frame, int x, int y, int width, int height, const uint32_t *pixels);
bool frame_save_ppm(const Frame *frame, const char *path, char *error);
const uint32_t *frame_data(const Frame *frame);

typedef struct { float matrix[9]; Point *points; size_t count, capacity; } Path;
bool path_init(Path *path, float scale, float degrees, char *error);
void path_destroy(Path *path);
bool path_move(Path *path, float x, float y, char *error);
bool path_cubic(Path *path, float x2, float y2, float x3, float y3, float x4, float y4, char *error);
const Point *path_points(const Path *path, size_t *count);

typedef struct {
    FloatTween a, b, c, d, g;
    IntTween e, f, h, red, green, blue;
    int morph, mouse_x, mouse_y;
    Frame frame;
} Calendar;
bool calendar_init(Calendar *calendar, char *error);
void calendar_destroy(Calendar *calendar);
void calendar_mouse(Calendar *calendar, int x, int y);
void calendar_release(Calendar *calendar);
int calendar_morph_index(const Calendar *calendar);
int calendar_mouse_x(const Calendar *calendar);
int calendar_mouse_y(const Calendar *calendar);
const Frame *calendar_render(Calendar *calendar, int64_t time, Date date, FILE *geometry, char *error);
bool fixtures(const char *scenario, const char *directory, char *error);

/* Fallible APIs require a caller-owned error buffer of FLORA_ERROR_SIZE bytes.
   Successful init transfers ownership to the record. Destroy also accepts a
   zeroed or partially initialized record. Do not copy owning records by value. */
#endif
