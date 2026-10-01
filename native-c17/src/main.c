#include "flora.h"
#include <SDL.h>
#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct {
    const char *assets, *scenario, *output, *snapshot;
    int month, day, scale, frames;
    int64_t fixed_time;
    bool smoke, fixed_date;
} Options;
typedef struct { int mouse_x, mouse_y; bool running, suspended; } Input;

static void usage(void) {
    puts("Flora Calendar — independent C17 / SDL 2.32.6 port\n"
         "Usage: flora-c17 [--scale 1..8] [--date YYYY-MM-DD] [--frames N]\n"
         "                 [--time MILLISECONDS] [--snapshot FILE.ppm] [--assets DIR]\n"
         "       flora-c17 --fixtures SCENARIO EXISTING_OUTPUT_DIRECTORY\n"
         "       flora-c17 --smoke-test | --version | --help\n"
         "Move the mouse to change size. Release any button to change shape. Escape quits.");
}

static bool integer(const char *text, int64_t lo, int64_t hi, int64_t *value) {
    errno = 0;
    char *end;
    intmax_t parsed = strtoimax(text, &end, 10);
    if (errno || end == text || *end || parsed < lo || parsed > hi) return false;
    *value = (int64_t)parsed;
    return true;
}

static bool valid_date(int year, int month, int day) {
    const int lengths[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
    if (year < 1 || month < 1 || month > 12) return false;
    int max = lengths[month-1];
    if (month == 2 && year%4 == 0 && (year%100 != 0 || year%400 == 0)) ++max;
    return day >= 1 && day <= max;
}

static bool date_option(const char *s, int *month, int *day) {
    if (strlen(s) != 10 || s[4] != '-' || s[7] != '-') return false;
    for (int i = 0; i < 10; ++i) if (i != 4 && i != 7 && !isdigit((unsigned char)s[i])) return false;
    int year = (s[0]-'0')*1000 + (s[1]-'0')*100 + (s[2]-'0')*10 + s[3]-'0';
    *month = (s[5]-'0')*10 + s[6]-'0'; *day = (s[8]-'0')*10 + s[9]-'0';
    return valid_date(year, *month, *day);
}

static bool options(int argc, char **argv, Options *o) {
    *o = (Options){.scale = 1, .fixed_time = -1};
    for (int i = 1; i < argc; ++i) {
        const char *arg = argv[i];
        int64_t value;
        if (!strcmp(arg, "--smoke-test")) { o->smoke = true; o->frames = 12; continue; }
        if (i + 1 >= argc) return false;
        const char *next = argv[++i];
        if (!strcmp(arg, "--date")) {
            if (!date_option(next, &o->month, &o->day)) return false;
            o->fixed_date = true;
        } else if (!strcmp(arg, "--scale")) {
            if (!integer(next, 1, 8, &value)) return false;
            o->scale = (int)value;
        } else if (!strcmp(arg, "--frames")) {
            if (!integer(next, 1, 1000000, &value)) return false;
            o->frames = (int)value;
        } else if (!strcmp(arg, "--time")) {
            if (!integer(next, 0, INT64_C(9000000000000), &o->fixed_time)) return false;
        } else if (!strcmp(arg, "--snapshot")) o->snapshot = next;
        else if (!strcmp(arg, "--assets")) o->assets = next;
        else if (!strcmp(arg, "--fixtures")) {
            if (i + 1 >= argc) return false;
            o->scenario = next; o->output = argv[++i];
        } else return false;
    }
    return true;
}

static char *join(const char *directory, const char *name, const char *suffix) {
    size_t length = strlen(directory) + strlen(name) + strlen(suffix) + 2;
    char *path = malloc(length);
    if (path) snprintf(path, length, "%s/%s%s", directory, name, suffix);
    return path;
}

static bool fixtures(const Options *o, const Assets *assets, Frame *frame, Path *path) {
    FILE *input = fopen(o->scenario, "r");
    if (!input) { fprintf(stderr, "Cannot open scenario: %s\n", o->scenario); return false; }
    Flora flora;
    flora_init(&flora);
    frame_atlas(frame, assets);
    char *atlas = join(o->output, "decoded-assets", ".ppm");
    bool ok = atlas && frame_write(frame, atlas);
    free(atlas);
    char line[1024];
    int line_number = 0;
    int64_t previous = 0;
    while (ok && fgets(line, sizeof line, input)) {
        ++line_number;
        char *field[8];
        int count = 0;
        char *token = strtok(line, " \t\r\n");
        if (!token || token[0] == '#') continue;
        while (token && count < 8) { field[count++] = token; token = strtok(NULL, " \t\r\n"); }
        int64_t v[6];
        const int64_t min[6] = {previous, -4096, -4096, 0, 1, 1};
        const int64_t max[6] = {INT64_C(9000000000000), 4096, 4096, 1000, 12, 31};
        ok = count == 7;
        for (int i = 0; i < 6 && ok; ++i) ok = integer(field[i], min[i], max[i], &v[i]);
        if (ok) ok = valid_date(2024, (int)v[4], (int)v[5]);
        if (ok) {
            for (const char *c = field[6]; *c; ++c)
                if (!isalnum((unsigned char)*c) && *c != '-' && *c != '_') ok = false;
        }
        if (!ok) { fprintf(stderr, "Invalid scenario at line %d\n", line_number); break; }
        previous = v[0];
        for (int64_t i = 0; i < v[3]; ++i) flora_release(&flora);
        bool capture = strcmp(field[6], "-") != 0;
        char *geometry = capture ? join(o->output, field[6], ".geometry") : NULL;
        FILE *trace = geometry ? fopen(geometry, "w") : NULL;
        free(geometry);
        if (capture && !trace) { ok = false; break; }
        ok = flora_render(&flora, path, frame, assets, v[0], (int)v[1], (int)v[2], (int)v[4], (int)v[5], trace);
        if (trace && fclose(trace) != 0) ok = false;
        if (capture && ok) {
            char *filename = join(o->output, field[6], ".ppm");
            ok = filename && frame_write(frame, filename);
            free(filename);
        }
    }
    if (ferror(input)) ok = false;
    if (fclose(input) != 0) ok = false;
    if (!ok) fprintf(stderr, "Fixture generation failed; check scenario, output directory and available memory.\n");
    return ok;
}

static void event(Flora *flora, Input *input, const SDL_Event *ev) {
    switch (ev->type) {
    case SDL_QUIT: input->running = false; break;
    case SDL_KEYDOWN:
        if (ev->key.keysym.sym == SDLK_ESCAPE) input->running = false;
        break;
    case SDL_MOUSEMOTION:
        input->mouse_x = ev->motion.x; input->mouse_y = ev->motion.y;
        break;
    case SDL_MOUSEBUTTONDOWN:
    case SDL_MOUSEBUTTONUP:
        input->mouse_x = ev->button.x; input->mouse_y = ev->button.y;
        if (ev->type == SDL_MOUSEBUTTONUP) flora_release(flora);
        break;
    case SDL_WINDOWEVENT:
        if (ev->window.event == SDL_WINDOWEVENT_MINIMIZED || ev->window.event == SDL_WINDOWEVENT_HIDDEN)
            input->suspended = true;
        else if (ev->window.event == SDL_WINDOWEVENT_RESTORED || ev->window.event == SDL_WINDOWEVENT_SHOWN)
            input->suspended = false;
        break;
    default: break;
    }
}

static bool event_smoke(void) {
    /* Exercise the real SDL event queue and the same handler as interactive mode. */
    Flora flora;
    flora_init(&flora);
    Input input = {.running = true};
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) { /* Discard startup events for the isolated probe. */ }
    ev = (SDL_Event){.type = SDL_MOUSEMOTION}; ev.motion.x = 123; ev.motion.y = 234;
    if (SDL_PushEvent(&ev) != 1) return false;
    while (SDL_PollEvent(&ev)) event(&flora, &input, &ev);
    if (input.mouse_x != 123 || input.mouse_y != 234) return false;
    for (int i = 0; i < 9; ++i) {
        ev = (SDL_Event){.type = SDL_MOUSEBUTTONUP};
        ev.button.button = (Uint8)(i%3 + 1); ev.button.x = 200; ev.button.y = 200;
        if (SDL_PushEvent(&ev) != 1) return false;
    }
    while (SDL_PollEvent(&ev)) event(&flora, &input, &ev);
    if (flora.preset != 1 || input.mouse_x != 200 || input.mouse_y != 200) return false;
    ev = (SDL_Event){.type = SDL_WINDOWEVENT}; ev.window.event = SDL_WINDOWEVENT_MINIMIZED;
    if (SDL_PushEvent(&ev) != 1) return false;
    while (SDL_PollEvent(&ev)) event(&flora, &input, &ev);
    if (!input.suspended) return false;
    ev = (SDL_Event){.type = SDL_WINDOWEVENT}; ev.window.event = SDL_WINDOWEVENT_RESTORED;
    if (SDL_PushEvent(&ev) != 1) return false;
    while (SDL_PollEvent(&ev)) event(&flora, &input, &ev);
    if (input.suspended) return false;
    ev = (SDL_Event){.type = SDL_KEYDOWN}; ev.key.keysym.sym = SDLK_ESCAPE;
    if (SDL_PushEvent(&ev) != 1) return false;
    while (SDL_PollEvent(&ev)) event(&flora, &input, &ev);
    if (input.running) return false;
    input.running = true;
    ev = (SDL_Event){.type = SDL_QUIT};
    if (SDL_PushEvent(&ev) != 1) return false;
    while (SDL_PollEvent(&ev)) event(&flora, &input, &ev);
    return !input.running;
}

static bool interactive(const Options *o, const Assets *assets, Frame *frame, Path *path) {
    /* Run synthetic coordinates before a live window installs logical-size
       event filtering; actual window events remain handled below. */
    if (o->smoke && !event_smoke()) {
        fputs("SDL event queue probe failed.\n", stderr);
        return false;
    }
    SDL_Window *window = SDL_CreateWindow("John Maeda — Flora Calendar (C17)",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 400*o->scale, 400*o->scale,
        SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    SDL_Renderer *renderer = window ? SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED) : NULL;
    if (!renderer && window) renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    SDL_Texture *texture = renderer ? SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING, 400, 400) : NULL;
    bool ok = texture != NULL;
    if (ok) ok = SDL_RenderSetLogicalSize(renderer, 400, 400) == 0;
    if (ok) ok = SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_NONE) == 0;
    Flora flora;
    flora_init(&flora);
    Input input = {.running = true};
    struct timespec civil;
    if (timespec_get(&civil, TIME_UTC) != TIME_UTC) ok = false;
    int64_t epoch = ok ? (int64_t)civil.tv_sec*1000 + civil.tv_nsec/1000000 : 0;
    Uint64 origin = SDL_GetPerformanceCounter(), frequency = SDL_GetPerformanceFrequency();
    Uint64 deadline = SDL_GetTicks64();
    int frames = 0;
    while (ok && input.running) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) event(&flora, &input, &ev);
        if (!input.running) break;
        if (input.suspended && !o->smoke) { SDL_Delay(20); deadline = SDL_GetTicks64(); continue; }
        Uint64 ticks = SDL_GetPerformanceCounter() - origin;
        int64_t now = o->fixed_time >= 0 ? o->fixed_time : epoch +
            (int64_t)((ticks/frequency)*1000 + (ticks%frequency)*1000/frequency);
        int month = o->month, day = o->day;
        if (!o->fixed_date) {
            time_t current = time(NULL);
            struct tm *local = localtime(&current);
            if (!local) { ok = false; break; }
            month = local->tm_mon + 1; day = local->tm_mday;
        }
        ok = flora_render(&flora, path, frame, assets, now, input.mouse_x, input.mouse_y, month, day, NULL);
        if (ok) ok = SDL_UpdateTexture(texture, NULL, frame->pixels, 400*(int)sizeof(uint32_t)) == 0;
        if (ok) ok = SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255) == 0 && SDL_RenderClear(renderer) == 0;
        if (ok) ok = SDL_RenderCopy(renderer, texture, NULL, NULL) == 0;
        if (!ok) break;
        SDL_RenderPresent(renderer);
        ++frames;
        if (o->frames && frames >= o->frames) break;
        /* 5 ms target, no cumulative sleep-after-render drift or catch-up burst.
           Geometry/easing sample elapsed time directly, just as the Java source. */
        deadline += 5;
        Uint64 current = SDL_GetTicks64();
        if (deadline > current) SDL_Delay((Uint32)(deadline - current));
        else deadline = current;
    }
    if (ok && o->snapshot) ok = frames > 0 && frame_write(frame, o->snapshot);
    if (!ok) fprintf(stderr, "Rendering, event check or snapshot failed: %s\n", SDL_GetError());
    if (texture) SDL_DestroyTexture(texture);
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    return ok;
}

int main(int argc, char **argv) {
    if (argc == 2 && !strcmp(argv[1], "--help")) { usage(); return EXIT_SUCCESS; }
    SDL_version compiled, runtime;
    SDL_VERSION(&compiled); SDL_GetVersion(&runtime);
    if (argc == 2 && !strcmp(argv[1], "--version")) {
        printf("Flora C17; SDL headers %u.%u.%u; runtime %u.%u.%u\n",
            compiled.major, compiled.minor, compiled.patch, runtime.major, runtime.minor, runtime.patch);
        return EXIT_SUCCESS;
    }
    Options o;
    if (!options(argc, argv, &o)) { usage(); return EXIT_FAILURE; }
    if (runtime.major != 2 || runtime.minor != 32 || runtime.patch != 6) {
        fputs("This comparison build requires SDL runtime 2.32.6.\n", stderr); return EXIT_FAILURE;
    }
    SDL_SetMainReady();
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
    if (SDL_Init(o.scenario ? SDL_INIT_TIMER : SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        fprintf(stderr, "SDL initialization failed: %s\n", SDL_GetError()); return EXIT_FAILURE;
    }
    char *base = o.assets ? NULL : SDL_GetBasePath();
    char *directory = base ? join(base, "assets/ims", "") : NULL;
    SDL_free(base);
    Assets assets = {0};
    Path path;
    path_init(&path);
    Frame *frame = malloc(sizeof *frame);
    char error[2048] = "Cannot allocate framebuffer or locate assets";
    bool ok = frame && (o.assets || directory) && assets_load(&assets, o.assets ? o.assets : directory, error, sizeof error);
    if (!ok) fprintf(stderr, "%s\n", error);
    if (ok) ok = o.scenario ? fixtures(&o, &assets, frame, &path) : interactive(&o, &assets, frame, &path);
    path_free(&path);
    assets_free(&assets);
    free(directory); free(frame);
    SDL_Quit();
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
