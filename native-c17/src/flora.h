#ifndef FLORA_H
#define FLORA_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* Data records, with no methods, inheritance, virtual dispatch or implicit clock. */
enum { FLORA_WIDTH = 400, FLORA_HEIGHT = 400, FLORA_PRESETS = 8 };
typedef struct { int64_t start, duration; float from, to, current; bool done; } FloatEase;
typedef struct { int64_t start, duration; int32_t from, to, current; bool done; } IntEase;
typedef struct { FloatEase a, b, c, d, g; IntEase e, f, h, red, green, blue; int preset; } Flora;
typedef struct { int width, height; unsigned char *rgba; } Image;
typedef struct { Image black[10], red[10], shiseido, maeda; } Assets;
typedef struct { int32_t x, y; } Point;
typedef struct { float matrix[9]; Point *points; size_t count, capacity; bool failed; } Path;
typedef struct { uint32_t pixels[FLORA_WIDTH * FLORA_HEIGHT]; } Frame;

void float_next(FloatEase *v, float target);
void int_next(IntEase *v, int32_t target);
float float_value(FloatEase *v, int64_t now);
int32_t int_value(IntEase *v, int64_t now);
int32_t java_int(float value);
int32_t java_bits(uint32_t value);
int32_t java_shift(int32_t value, unsigned bits);

void path_init(Path *path);
void path_free(Path *path);
void matrix_identity(float matrix[9]);
void matrix_translate(float matrix[9], float x, float y);
void matrix_scale(float matrix[9], float x, float y);
void matrix_rotate(float matrix[9], float degrees);
void path_move(Path *path, float x, float y);
void path_curve(Path *path, float ax, float ay, float bx, float by, float x, float y);

bool assets_load(Assets *assets, const char *directory, char *error, size_t error_size);
void assets_free(Assets *assets);
void frame_clear(Frame *frame);
void frame_image(Frame *frame, const Image *image, int x, int y);
void frame_pixel(Frame *frame, int x, int y, uint32_t rgb);
bool frame_polygon(Frame *frame, const Path *path, uint32_t rgb);
bool frame_write(const Frame *frame, const char *filename);
void frame_atlas(Frame *frame, const Assets *assets);

void flora_init(Flora *flora);
void flora_release(Flora *flora);
bool flora_render(Flora *flora, Path *path, Frame *frame, const Assets *assets,
                  int64_t now, int mouse_x, int mouse_y, int month, int day, FILE *trace);

#endif
