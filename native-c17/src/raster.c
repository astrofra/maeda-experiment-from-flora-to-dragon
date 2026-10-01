#include "flora.h"
#include <math.h>
#include <stdlib.h>

void frame_clear(Frame *frame) {
    for (size_t i = 0; i < FLORA_WIDTH * FLORA_HEIGHT; ++i) frame->pixels[i] = 0xff000000u;
}

void frame_pixel(Frame *frame, int x, int y, uint32_t rgb) {
    if (x >= 0 && x < FLORA_WIDTH && y >= 0 && y < FLORA_HEIGHT)
        frame->pixels[y * FLORA_WIDTH + x] = 0xff000000u | rgb;
}

void frame_image(Frame *frame, const Image *image, int x, int y) {
    for (int row = 0; row < image->height; ++row) {
        for (int col = 0; col < image->width; ++col) {
            int px = x + col, py = y + row;
            if (px < 0 || px >= FLORA_WIDTH || py < 0 || py >= FLORA_HEIGHT) continue;
            const unsigned char *s = image->rgba + 4*((size_t)row*(size_t)image->width + (size_t)col);
            uint32_t dest = frame->pixels[py * FLORA_WIDTH + px];
            uint32_t alpha = s[3], inverse = 255u - alpha;
            uint32_t r = (s[0]*alpha + ((dest >> 16)&255u)*inverse + 127u)/255u;
            uint32_t g = (s[1]*alpha + ((dest >> 8)&255u)*inverse + 127u)/255u;
            uint32_t b = (s[2]*alpha + (dest&255u)*inverse + 127u)/255u;
            frame_pixel(frame, px, py, (r << 16) | (g << 8) | b);
        }
    }
}

static int order(const void *left, const void *right) {
    double a = *(const double *)left, b = *(const double *)right;
    return (a > b) - (a < b);
}

bool frame_polygon(Frame *frame, const Path *path, uint32_t rgb) {
    if (path->count < 3) return true;
    double *crossings = malloc(path->count * sizeof *crossings);
    if (!crossings) return false;
    /* Even-odd scan conversion, sample at pixel centers. Coverage is measured
       against AWT separately from exact vertex/color correspondence. */
    for (int y = 0; y < FLORA_HEIGHT; ++y) {
        double scan = (double)y + 0.5;
        size_t count = 0;
        for (size_t i = 0, j = path->count - 1; i < path->count; j = i++) {
            Point a = path->points[j], b = path->points[i];
            if (((double)a.y <= scan && scan < (double)b.y) ||
                ((double)b.y <= scan && scan < (double)a.y)) {
                crossings[count++] = a.x + (scan - a.y) * ((double)b.x - a.x) / ((double)b.y - a.y);
            }
        }
        qsort(crossings, count, sizeof *crossings, order);
        for (size_t i = 0; i + 1 < count; i += 2) {
            double left = ceil(crossings[i] - 0.5), right = ceil(crossings[i+1] - 0.5);
            int begin = left <= 0 ? 0 : left >= FLORA_WIDTH ? FLORA_WIDTH : (int)left;
            int end = right <= 0 ? 0 : right >= FLORA_WIDTH ? FLORA_WIDTH : (int)right;
            for (int x = begin; x < end; ++x) frame_pixel(frame, x, y, rgb);
        }
    }
    free(crossings);
    return true;
}

bool frame_write(const Frame *frame, const char *filename) {
    FILE *file = fopen(filename, "wb");
    if (!file) return false;
    bool ok = fprintf(file, "P6\n%d %d\n255\n", FLORA_WIDTH, FLORA_HEIGHT) > 0;
    unsigned char row[FLORA_WIDTH * 3];
    for (int y = 0; y < FLORA_HEIGHT && ok; ++y) {
        for (int x = 0; x < FLORA_WIDTH; ++x) {
            uint32_t rgb = frame->pixels[y * FLORA_WIDTH + x];
            row[x*3] = (unsigned char)(rgb >> 16);
            row[x*3+1] = (unsigned char)(rgb >> 8);
            row[x*3+2] = (unsigned char)rgb;
        }
        ok = fwrite(row, 1, sizeof row, file) == sizeof row;
    }
    if (fclose(file) != 0) ok = false;
    return ok;
}

void frame_atlas(Frame *frame, const Assets *assets) {
    frame_clear(frame);
    for (int i = 0; i < 10; ++i) {
        frame_image(frame, &assets->black[i], 10+20*i, 20);
        frame_image(frame, &assets->red[i], 10+20*i, 60);
    }
    frame_image(frame, &assets->maeda, 10, 100);
    frame_image(frame, &assets->shiseido, 50, 100);
}
