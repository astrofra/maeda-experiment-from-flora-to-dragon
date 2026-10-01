/* Behavioral source: desktop/src/main/java/cal2panel.java, not another port. */
#include "flora.h"
#include <math.h>
#include <string.h>

typedef struct { float a, b, c, d; int e, f; float g; int h; int red, green, blue; } Preset;
static const Preset presets[FLORA_PRESETS] = {
    {15.5242f,208.079f,48.3322f,2.13347f,84,295,13.0f,257,255,175,175},
    {35.3553f,76.0592f,94.6256f,2.52134f,111,202,80.1561f,320,104,41,94},
    {30.2655f,72.2772f,125.575f,-3.84251f,104,305,58.0086f,171,0,0,255},
    {43.0f,83.1865f,107.517f,0.321751f,61,116,140.688f,310,255,200,0},
    {12.0416f,160.178f,64.2806f,2.64723f,110,244,9.21954f,218,255,0,0},
    {90.7965f,152.856f,15.8114f,0.566227f,164,249,114.983f,332,255,255,255},
    {30.0666f,260.864f,60.1664f,0.855933f,144,288,15.2643f,147,0,255,0},
    {20.6155f,50.04f,54.0833f,1.5153f,58,139,47.8853f,348,255,255,0}
};

static void target(Flora *f) {
    const Preset *p = &presets[f->preset];
    float_next(&f->a, p->a); float_next(&f->b, p->b);
    float_next(&f->c, p->c); float_next(&f->d, p->d);
    int_next(&f->e, p->e); int_next(&f->f, p->f);
    float_next(&f->g, p->g); int_next(&f->h, p->h);
    int_next(&f->red, p->red); int_next(&f->green, p->green); int_next(&f->blue, p->blue);
}

void flora_init(Flora *f) {
    *f = (Flora){0};
    f->a.duration = f->b.duration = f->c.duration = f->d.duration = f->g.duration = 2000;
    f->e.duration = f->f.duration = f->h.duration = 2000;
    f->red.duration = f->green.duration = f->blue.duration = 2000;
    /* Java addval calls mvector twice on its first invocation. */
    target(f); target(f);
}

void flora_release(Flora *f) {
    f->preset = (f->preset + 1) % FLORA_PRESETS;
    target(f);
}

static void petal(Path *p, float lo, float arma, float armb, float rot,
                  int x, int y, float hi, int hiy) {
    float ax = (float)x - (float)((double)arma * cos(rot));
    float ay = (float)y - (float)((double)arma * sin(rot));
    float bx = (float)x + (float)((double)armb * cos(rot));
    float by = (float)y + (float)((double)armb * sin(rot));
    path_move(p, 0, 0);
    path_curve(p, lo, 0, ax, ay, (float)x, (float)y);
    path_curve(p, bx, by, hi, (float)hiy, 0, (float)hiy);
    path_curve(p, -hi, (float)hiy, -bx, by, (float)-x, (float)y);
    path_curve(p, -ax, ay, -lo, 0, 0, 0);
}

static int number(Frame *frame, const Image images[10], int value, int x, int y) {
    if (value >= 10) {
        int digit = value / 10;
        frame_image(frame, &images[digit], x, y);
        x += images[digit].width + 1;
    }
    int digit = value % 10;
    frame_image(frame, &images[digit], x, y);
    return x + images[digit].width + 1;
}

bool flora_render(Flora *f, Path *p, Frame *frame, const Assets *assets,
                  int64_t now, int mx, int my, int month, int day, FILE *trace) {
    frame_clear(frame);
    frame_image(frame, &assets->shiseido, 8, FLORA_HEIGHT - assets->shiseido.height - 8);
    frame_image(frame, &assets->maeda, FLORA_WIDTH - assets->maeda.width - 1, 0);
    int x = number(frame, assets->black, month, 100, 100) + 8;
    int height = assets->black[0].height;
    for (int y = 100 - height/4; y <= 100 + height + height/4; ++y)
        frame_pixel(frame, x - 5, y, 0xffffff);
    number(frame, assets->red, day, x, 100);

    float base[9];
    matrix_identity(base);
    matrix_translate(base, 200, 200);
    /* Mouse input is bounded in main; preserve Java's int expression nonetheless. */
    uint32_t dx = (uint32_t)mx - 200u, dy = (uint32_t)my - 200u;
    int32_t dist = java_bits(dx*dx + dy*dy);
    float scale = 0.1f + (float)sqrt((double)dist) / 400.0f;
    if (scale > 0.6f) scale = 0.6f;
    matrix_scale(base, scale, scale);
    float rotation = (float)(now % 10000) * 360.0f / 10000.0f;
    int red = int_value(&f->red, now), green = int_value(&f->green, now), blue = int_value(&f->blue, now);
    float a = float_value(&f->a, now), b = float_value(&f->b, now);
    float c = float_value(&f->c, now), d = float_value(&f->d, now);
    int e = int_value(&f->e, now), ff = int_value(&f->f, now);
    float g = float_value(&f->g, now);
    int h = int_value(&f->h, now);
    for (int i = 1; i < 14; ++i) {
        memcpy(p->matrix, base, sizeof base);
        matrix_rotate(p->matrix, (float)(i*360/14) + rotation);
        float per = (float)i / 13.0f;
        uint32_t rgb = ((uint32_t)java_int((float)red * per) << 16)
                     | ((uint32_t)java_int((float)green * per) << 8)
                     | (uint32_t)java_int((float)blue * per);
        petal(p, a, b, c, d, e, ff, g, h);
        if (p->failed) return false;
        if (trace) {
            fprintf(trace, "%u %zu", rgb, p->count);
            for (size_t j = 0; j < p->count; ++j)
                fprintf(trace, " %d %d", p->points[j].x, p->points[j].y);
            fputc('\n', trace);
        }
        if (!frame_polygon(frame, p, rgb)) return false;
    }
    for (int i = 0; i < 400; ++i) {
        frame_pixel(frame, i, 0, 0x404040); frame_pixel(frame, i, 399, 0x404040);
        frame_pixel(frame, 0, i, 0x404040); frame_pixel(frame, 399, i, 0x404040);
    }
    return !trace || !ferror(trace);
}
