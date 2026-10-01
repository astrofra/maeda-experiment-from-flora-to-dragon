/* Direct procedural translation of native-sdl2/src/flora.cpp.
   Module responsibilities and numerical operation order are retained. */
#include "flora.h"
#include "assets.h"
#include <ctype.h>
#include <errno.h>
#include <float.h>
#include <inttypes.h>
#include <limits.h>
#include <math.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

_Static_assert(FLT_RADIX == 2 && FLT_MANT_DIG == 24 && sizeof(float) == 4,
               "Flora comparison requires binary32 float");
_Static_assert(DBL_MANT_DIG == 53 && sizeof(double) == 8,
               "Flora comparison requires binary64 double");

static const int64_t duration = 2000;
static const int64_t denominator = INT64_C(2000)*2000*2000;
typedef struct { float a,b,c,d; int e,f; float g; int h,r,green,blue; } Preset;
static const Preset presets[] = {
    {15.5242f,208.079f,48.3322f,2.13347f,84,295,13.0f,257,255,175,175},
    {35.3553f,76.0592f,94.6256f,2.52134f,111,202,80.1561f,320,104,41,94},
    {30.2655f,72.2772f,125.575f,-3.84251f,104,305,58.0086f,171,0,0,255},
    {43.0f,83.1865f,107.517f,0.321751f,61,116,140.688f,310,255,200,0},
    {12.0416f,160.178f,64.2806f,2.64723f,110,244,9.21954f,218,255,0,0},
    {90.7965f,152.856f,15.8114f,0.566227f,164,249,114.983f,332,255,255,255},
    {30.0666f,260.864f,60.1664f,0.855933f,144,288,15.2643f,147,0,255,0},
    {20.6155f,50.04f,54.0833f,1.5153f,58,139,47.8853f,348,255,255,0}
};

static bool fail(char *error, const char *format, ...) {
    va_list args;
    va_start(args, format);
    vsnprintf(error, FLORA_ERROR_SIZE, format, args);
    va_end(args);
    return false;
}

static uint32_t rgb(int r, int g, int b) {
    return 0xff000000u | ((uint32_t)r<<16) | ((uint32_t)g<<8) | (uint32_t)b;
}

static int64_t floor_divide(int64_t value, int64_t divisor) {
    return value >= 0 ? value/divisor : -((-value+divisor-1)/divisor);
}

static void multiply(const float a[9], const float b[9], float result[9]) {
    const float product[9] = {
        a[0]*b[0]+a[1]*b[3]+a[2]*b[6], a[0]*b[1]+a[1]*b[4]+a[2]*b[7], 0,
        a[3]*b[0]+a[4]*b[3]+a[5]*b[6], a[3]*b[1]+a[4]*b[4]+a[5]*b[7], 0,
        a[6]*b[0]+a[7]*b[3]+a[8]*b[6], a[6]*b[1]+a[7]*b[4]+a[8]*b[7], 1
    };
    memcpy(result, product, sizeof product);
}

static void blit(Frame *frame, const Sprite *sprite, int x, int y) {
    frame_sprite(frame, x, y, sprite->width, sprite->height, sprite->pixels);
}

bool local_date(Date *date, char *error) {
    time_t now = time(NULL);
    /* This application is single-threaded. Copy the C library's borrowed value. */
    const struct tm *local = localtime(&now);
    if (!local) return fail(error, "Cannot read local date");
    *date = (Date){local->tm_mon+1, local->tm_mday};
    return true;
}

bool parse_date(const char *value, Date *date, char *error) {
    if (strlen(value) != 10 || value[4] != '-' || value[7] != '-')
        return fail(error, "Date must be YYYY-MM-DD");
    for (size_t i = 0; i < 10; ++i)
        if (i != 4 && i != 7 && (value[i] < '0' || value[i] > '9'))
            return fail(error, "Date must be YYYY-MM-DD");
    int year = (value[0]-'0')*1000+(value[1]-'0')*100+(value[2]-'0')*10+value[3]-'0';
    int month = (value[5]-'0')*10+value[6]-'0', day = (value[8]-'0')*10+value[9]-'0';
    int days[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    if (year%4 == 0 && (year%100 != 0 || year%400 == 0)) days[1] = 29;
    if (year < 1 || month < 1 || month > 12 || day < 1 || day > days[month-1])
        return fail(error, "Invalid calendar date");
    *date = (Date){month, day};
    return true;
}

void float_tween_init(FloatTween *tween) { *tween = (FloatTween){.start = -1}; }
void float_tween_next(FloatTween *tween, float value) {
    tween->a = tween->current; tween->b = value; tween->current = value; tween->start = -1;
}
float float_tween_value(FloatTween *tween, int64_t time) {
    if (tween->start == -1) { tween->start = time; return tween->a; }
    const int64_t dt = time-tween->start;
    if (dt >= duration) return tween->current = tween->b;
    const int64_t remaining = duration-dt;
    const int64_t top = remaining*remaining*remaining;
    return tween->current = (float)top*(tween->a-tween->b)/(float)denominator+tween->b;
}
void int_tween_init(IntTween *tween) { *tween = (IntTween){.start = -1}; }
void int_tween_next(IntTween *tween, int value) {
    tween->a = tween->current; tween->b = value; tween->current = value; tween->start = -1;
}
int int_tween_value(IntTween *tween, int64_t time) {
    if (tween->start == -1) { tween->start = time; return tween->a; }
    const int64_t dt = time-tween->start;
    if (dt >= duration) return tween->current = tween->b;
    const int64_t remaining = duration-dt;
    const int64_t top = remaining*remaining*remaining;
    return tween->current = (int)(top*(tween->a-tween->b)/denominator+tween->b);
}

bool frame_init(Frame *frame, char *error) {
    frame->pixels = malloc(FLORA_SIZE*FLORA_SIZE*sizeof *frame->pixels);
    if (!frame->pixels) return fail(error, "Cannot allocate framebuffer");
    frame_clear(frame);
    return true;
}
void frame_destroy(Frame *frame) { free(frame->pixels); frame->pixels = NULL; }
void frame_clear(Frame *frame) {
    for (size_t i = 0; i < FLORA_SIZE*FLORA_SIZE; ++i) frame->pixels[i] = 0xff000000u;
}
void frame_pixel(Frame *frame, int x, int y, uint32_t color) {
    if (x >= 0 && y >= 0 && x < FLORA_SIZE && y < FLORA_SIZE) frame->pixels[y*FLORA_SIZE+x] = color;
}
void frame_sprite(Frame *frame, int x, int y, int width, int height, const uint32_t *pixels) {
    /* The 22 archived GIFs are opaque; retain the C++ direct pixel copy. */
    for (int j = 0; j < height; ++j)
        for (int i = 0; i < width; ++i) frame_pixel(frame, x+i, y+j, pixels[(size_t)j*(size_t)width+(size_t)i]);
}
static int double_order(const void *left, const void *right) {
    const double a = *(const double *)left, b = *(const double *)right;
    return (a > b)-(a < b);
}
bool frame_polygon(Frame *frame, const Point *points, size_t count, uint32_t color, char *error) {
    if (count < 3) return true;
    int ymin = FLORA_SIZE, ymax = -1;
    for (size_t i = 0; i < count; ++i) {
        if (points[i].y < ymin) ymin = points[i].y;
        if (points[i].y > ymax) ymax = points[i].y;
    }
    if (count > SIZE_MAX/sizeof(double)) return fail(error, "Polygon too large");
    double *intersections = malloc(count*sizeof *intersections);
    if (!intersections) return fail(error, "Cannot allocate scanline intersections");
    int first = ymin > 0 ? ymin : 0, last = ymax < FLORA_SIZE-1 ? ymax : FLORA_SIZE-1;
    for (int y = first; y <= last; ++y) {
        size_t used = 0;
        const double sample = y; /* Same integer scanlines as C++. */
        for (size_t i = 0, j = count-1; i < count; j = i++) {
            const Point a = points[j], b = points[i];
            if ((a.y <= sample && b.y > sample) || (b.y <= sample && a.y > sample))
                intersections[used++] = a.x+(sample-a.y)*(b.x-a.x)/(b.y-a.y);
        }
        qsort(intersections, used, sizeof *intersections, double_order);
        for (size_t i = 0; i+1 < used; i += 2) {
            int left = (int)ceil(intersections[i]), right = (int)ceil(intersections[i+1]);
            if (left < 0) left = 0;
            if (right > FLORA_SIZE) right = FLORA_SIZE;
            for (int x = left; x < right; ++x) frame_pixel(frame, x, y, color);
        }
    }
    free(intersections);
    return true;
}
bool frame_save_ppm(const Frame *frame, const char *path, char *error) {
    FILE *out = fopen(path, "wb");
    if (!out) return fail(error, "Cannot write image: %s", path);
    bool ok = fprintf(out, "P6\n400 400\n255\n") > 0;
    for (size_t i = 0; i < FLORA_SIZE*FLORA_SIZE && ok; ++i) {
        const uint32_t p = frame->pixels[i];
        const unsigned char bytes[] = {(unsigned char)(p>>16), (unsigned char)(p>>8), (unsigned char)p};
        ok = fwrite(bytes, 1, 3, out) == 3;
    }
    if (fclose(out) != 0) ok = false;
    return ok || fail(error, "Cannot write image: %s", path);
}
const uint32_t *frame_data(const Frame *frame) { return frame->pixels; }

bool path_init(Path *path, float scale, float degrees, char *error) {
    *path = (Path){0};
    const float translate[9] = {1,0,0,0,1,0,200,200,1};
    const float scaling[9] = {scale,0,0,0,scale,0,0,0,1};
    const double angle = (double)degrees*3.14159265358979323846/180.0;
    const float cosine = (float)cos(angle), sine = (float)sin(angle);
    const float rotation[9] = {cosine,sine,0,-sine,cosine,0,0,0,1};
    float scratch[9];
    multiply(scaling, translate, scratch);
    multiply(rotation, scratch, path->matrix);
    path->points = malloc(256*sizeof *path->points);
    if (!path->points) return fail(error, "Cannot allocate curve points");
    path->capacity = 256;
    return true;
}
void path_destroy(Path *path) { free(path->points); *path = (Path){0}; }
static Point path_map(const Path *path, float x, float y) {
    return (Point){(int)(x*path->matrix[0]+y*path->matrix[3]+path->matrix[6]+0.5f),
                   (int)(x*path->matrix[1]+y*path->matrix[4]+path->matrix[7]+0.5f)};
}
static bool path_append(Path *path, Point point, char *error) {
    if (path->count == path->capacity) {
        if (path->capacity > SIZE_MAX/sizeof(Point)/2) return fail(error, "Curve too large");
        size_t capacity = path->capacity ? path->capacity*2 : 256;
        Point *points = realloc(path->points, capacity*sizeof *points);
        if (!points) return fail(error, "Cannot grow curve points");
        path->points = points; path->capacity = capacity;
    }
    path->points[path->count++] = point;
    return true;
}
bool path_move(Path *path, float x, float y, char *error) {
    path->count = 0;
    return path_append(path, path_map(path, x, y), error);
}
static bool path_curve(Path *path, int64_t x1, int64_t y1, int64_t x2, int64_t y2,
                       int64_t x3, int64_t y3, int64_t x4, int64_t y4, char *error) {
    const int64_t x12 = floor_divide(x1+x2,2), x23 = floor_divide(x2+x3,2);
    const int64_t x34 = floor_divide(x3+x4,2), x123 = floor_divide(x12+x23,2);
    const int64_t x234 = floor_divide(x23+x34,2), xm = floor_divide(x123+x234,2);
    const int64_t y12 = floor_divide(y1+y2,2), y23 = floor_divide(y2+y3,2);
    const int64_t y34 = floor_divide(y3+y4,2), y123 = floor_divide(y12+y23,2);
    const int64_t y234 = floor_divide(y23+y34,2), ym = floor_divide(y123+y234,2);
    if (llabs(xm-x1)/65536+llabs(ym-y1)/65536 > 10 &&
        !path_curve(path,x1,y1,x12,y12,x123,y123,xm,ym,error)) return false;
    Point midpoint = {(int)floor_divide(xm+32768,65536), (int)floor_divide(ym+32768,65536)};
    if (!path_append(path,midpoint,error)) return false;
    if (llabs(x4-xm)/65536+llabs(y4-ym)/65536 > 10 &&
        !path_curve(path,xm,ym,x234,y234,x34,y34,x4,y4,error)) return false;
    return true;
}
bool path_cubic(Path *path, float x2, float y2, float x3, float y3, float x4, float y4, char *error) {
    if (!path->count) return fail(error, "Curve needs a starting point");
    const Point a = path->points[path->count-1], b = path_map(path,x2,y2);
    const Point c = path_map(path,x3,y3), d = path_map(path,x4,y4);
    return path_curve(path,a.x*INT64_C(65536),a.y*INT64_C(65536),b.x*INT64_C(65536),b.y*INT64_C(65536),
                      c.x*INT64_C(65536),c.y*INT64_C(65536),d.x*INT64_C(65536),d.y*INT64_C(65536),error) &&
           path_append(path,d,error);
}
const Point *path_points(const Path *path, size_t *count) { *count = path->count; return path->points; }

static void calendar_target(Calendar *calendar, int index) {
    const Preset *p = &presets[index];
    float_tween_next(&calendar->a,p->a); float_tween_next(&calendar->b,p->b);
    float_tween_next(&calendar->c,p->c); float_tween_next(&calendar->d,p->d);
    int_tween_next(&calendar->e,p->e); int_tween_next(&calendar->f,p->f);
    float_tween_next(&calendar->g,p->g); int_tween_next(&calendar->h,p->h);
    int_tween_next(&calendar->red,p->r); int_tween_next(&calendar->green,p->green);
    int_tween_next(&calendar->blue,p->blue);
}
bool calendar_init(Calendar *calendar, char *error) {
    *calendar = (Calendar){0};
    float_tween_init(&calendar->a); float_tween_init(&calendar->b); float_tween_init(&calendar->c);
    float_tween_init(&calendar->d); float_tween_init(&calendar->g);
    int_tween_init(&calendar->e); int_tween_init(&calendar->f); int_tween_init(&calendar->h);
    int_tween_init(&calendar->red); int_tween_init(&calendar->green); int_tween_init(&calendar->blue);
    if (!frame_init(&calendar->frame,error)) return false;
    calendar_target(calendar,0); calendar_target(calendar,0);
    return true;
}
void calendar_destroy(Calendar *calendar) { frame_destroy(&calendar->frame); *calendar = (Calendar){0}; }
void calendar_mouse(Calendar *calendar, int x, int y) { calendar->mouse_x = x; calendar->mouse_y = y; }
void calendar_release(Calendar *calendar) {
    calendar->morph = (calendar->morph+1)%8;
    calendar_target(calendar,calendar->morph);
}
int calendar_morph_index(const Calendar *calendar) { return calendar->morph; }
int calendar_mouse_x(const Calendar *calendar) { return calendar->mouse_x; }
int calendar_mouse_y(const Calendar *calendar) { return calendar->mouse_y; }
const Frame *calendar_render(Calendar *calendar, int64_t time, Date date, FILE *geometry, char *error) {
    Frame *frame = &calendar->frame;
    frame_clear(frame);
    const Assets *assets = media_images(error,FLORA_ERROR_SIZE);
    if (!assets) return NULL;
    blit(frame,&assets->shiseido,8,FLORA_SIZE-assets->shiseido.height-8);
    blit(frame,&assets->maeda2,FLORA_SIZE-assets->maeda2.width-1,0);
    int x = FLORA_SIZE/4;
    const int y = FLORA_SIZE/4;
    char digits[12];
    snprintf(digits,sizeof digits,"%d",date.month);
    for (const char *digit = digits; *digit; ++digit) {
        const Sprite *sprite = &assets->b_digits[*digit-'0'];
        blit(frame,sprite,x,y); x += sprite->width+1;
    }
    x += 8;
    const int height = assets->b_digits[0].height;
    for (int line_y = y-height/4; line_y <= y+height+height/4; ++line_y) frame_pixel(frame,x-5,line_y,0xffffffffu);
    snprintf(digits,sizeof digits,"%d",date.day);
    for (const char *digit = digits; *digit; ++digit) {
        const Sprite *sprite = &assets->r_digits[*digit-'0'];
        blit(frame,sprite,x,y); x += sprite->width+1;
    }
    const double dx = (double)calendar->mouse_x-200, dy = (double)calendar->mouse_y-200;
    float scale = 0.1f+(float)sqrt(dx*dx+dy*dy)/(float)FLORA_SIZE;
    if (scale > 0.6f) scale = 0.6f;
    const float rotation = (float)(time%10000)*360.0f/10000.0f;
    const int red = int_tween_value(&calendar->red,time), green = int_tween_value(&calendar->green,time);
    const int blue = int_tween_value(&calendar->blue,time);
    const float a = float_tween_value(&calendar->a,time), b = float_tween_value(&calendar->b,time);
    const float c = float_tween_value(&calendar->c,time), d = float_tween_value(&calendar->d,time);
    const float g = float_tween_value(&calendar->g,time);
    const int e = int_tween_value(&calendar->e,time), f = int_tween_value(&calendar->f,time);
    const int h = int_tween_value(&calendar->h,time);
    const float ax = (float)e-(float)((double)b*cos((double)d));
    const float ay = (float)f-(float)((double)b*sin((double)d));
    const float bx = (float)e+(float)((double)c*cos((double)d));
    const float by = (float)f+(float)((double)c*sin((double)d));
    for (int i = 1; i < 14; ++i) {
        Path path;
        if (!path_init(&path,scale,(float)(i*360/14)+rotation,error)) return NULL;
        bool ok = path_move(&path,0,0,error) &&
                  path_cubic(&path,a,0,ax,ay,(float)e,(float)f,error) &&
                  path_cubic(&path,bx,by,g,(float)h,0,(float)h,error) &&
                  path_cubic(&path,-g,(float)h,-bx,by,(float)-e,(float)f,error) &&
                  path_cubic(&path,-ax,ay,-a,0,0,0,error);
        const float fraction = (float)i/13.0f;
        const uint32_t color = rgb((int)((float)red*fraction),(int)((float)green*fraction),(int)((float)blue*fraction));
        size_t count;
        const Point *points = path_points(&path,&count);
        if (ok && geometry) {
            fprintf(geometry,"%u %zu",color&0xffffffu,count);
            for (size_t j = 0; j < count; ++j) fprintf(geometry," %d %d",points[j].x,points[j].y);
            fputc('\n',geometry);
            if (ferror(geometry)) ok = fail(error,"Cannot write geometry");
        }
        if (ok) ok = frame_polygon(frame,points,count,color,error);
        path_destroy(&path);
        if (!ok) return NULL;
    }
    for (int i = 0; i < FLORA_SIZE; ++i) {
        frame_pixel(frame,i,0,0xff404040u); frame_pixel(frame,i,FLORA_SIZE-1,0xff404040u);
        frame_pixel(frame,0,i,0xff404040u); frame_pixel(frame,FLORA_SIZE-1,i,0xff404040u);
    }
    return frame;
}

/* Dynamic strings replace std::string locally; fixture ownership stays here. */
static char *fixture_path(const char *directory, const char *name, const char *suffix, char *error) {
    size_t length = strlen(directory)+strlen(name)+strlen(suffix)+2;
    char *path = malloc(length);
    if (path) snprintf(path,length,"%s/%s%s",directory,name,suffix);
    else fail(error,"Cannot allocate fixture path");
    return path;
}
static bool read_line(FILE *input, char **line, size_t *capacity, bool *eof, char *error) {
    size_t count = 0;
    int ch;
    while ((ch = fgetc(input)) != EOF && ch != '\n') {
        if (count+1 >= *capacity) {
            size_t next = *capacity ? *capacity*2 : 256;
            if (next <= *capacity) return fail(error,"Scenario line too long");
            char *buffer = realloc(*line,next);
            if (!buffer) return fail(error,"Cannot allocate scenario line");
            *line = buffer; *capacity = next;
        }
        (*line)[count++] = (char)ch;
    }
    if (ferror(input)) return fail(error,"Cannot read scenario");
    *eof = ch == EOF && count == 0;
    if (!*line) {
        *line = malloc(1); *capacity = 1;
        if (!*line) return fail(error,"Cannot allocate scenario line");
    }
    (*line)[count] = '\0';
    return true;
}
static bool row_integer(const char **cursor, int64_t min, int64_t max, int64_t *value) {
    char *end;
    errno = 0;
    intmax_t parsed = strtoimax(*cursor,&end,10);
    if (errno || end == *cursor || parsed < min || parsed > max || (*end && !isspace((unsigned char)*end))) return false;
    *cursor = end; *value = (int64_t)parsed;
    return true;
}
bool fixtures(const char *scenario, const char *directory, char *error) {
    FILE *input = fopen(scenario,"r");
    if (!input) return fail(error,"Cannot open scenarios: %s",scenario);
    Frame atlas = {0};
    Calendar calendar = {0};
    char *line = NULL;
    size_t capacity = 0;
    const Assets *assets = media_images(error,FLORA_ERROR_SIZE);
    bool ok = assets && frame_init(&atlas,error);
    if (ok) {
        for (int i = 0; i < 10; ++i) {
            blit(&atlas,&assets->b_digits[i],10+20*i,20);
            blit(&atlas,&assets->r_digits[i],10+20*i,60);
        }
        blit(&atlas,&assets->maeda2,10,100); blit(&atlas,&assets->shiseido,50,100);
        char *path = fixture_path(directory,"decoded-assets",".ppm",error);
        ok = path && frame_save_ppm(&atlas,path,error);
        free(path);
    }
    if (ok) ok = calendar_init(&calendar,error);
    int64_t previous = 0;
    while (ok) {
        bool eof;
        if (!read_line(input,&line,&capacity,&eof,error)) { ok = false; break; }
        if (eof) break;
        if (!*line || *line == '#') continue;
        const char *cursor = line;
        int64_t values[6];
        const int64_t low[] = {previous,INT_MIN,INT_MIN,0,1,1};
        const int64_t high[] = {INT64_MAX,INT_MAX,INT_MAX,100,12,31};
        for (int i = 0; i < 6 && ok; ++i) ok = row_integer(&cursor,low[i],high[i],&values[i]);
        while (isspace((unsigned char)*cursor)) ++cursor;
        char *name = (char *)cursor;
        while (*cursor && !isspace((unsigned char)*cursor)) ++cursor;
        *((char *)cursor) = '\0';
        if (!*name || strspn(name,"abcdefghijklmnopqrstuvwxyz0123456789-_") != strlen(name)) ok = false;
        if (!ok) { fail(error,"Invalid scenario row"); break; }
        previous = values[0];
        calendar_mouse(&calendar,(int)values[1],(int)values[2]);
        for (int64_t i = 0; i < values[3]; ++i) calendar_release(&calendar);
        const Date date = {(int)values[4],(int)values[5]};
        if (!strcmp(name,"-")) {
            ok = calendar_render(&calendar,values[0],date,NULL,error) != NULL;
            continue;
        }
        char *geometry_path = fixture_path(directory,name,".geometry",error);
        char *image_path = fixture_path(directory,name,".ppm",error);
        FILE *geometry = geometry_path ? fopen(geometry_path,"w") : NULL;
        if (!geometry || !image_path) ok = fail(error,"Cannot write fixtures: %s",name);
        if (ok) {
            const Frame *frame = calendar_render(&calendar,values[0],date,geometry,error);
            ok = frame && frame_save_ppm(frame,image_path,error);
        }
        if (geometry && fclose(geometry) != 0) ok = fail(error,"Cannot close geometry output");
        free(geometry_path); free(image_path);
    }
    free(line);
    calendar_destroy(&calendar); frame_destroy(&atlas);
    if (fclose(input) != 0) ok = fail(error,"Cannot close scenario input");
    return ok;
}
