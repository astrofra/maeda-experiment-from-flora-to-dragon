#include "flora.h"
#include "assets.h"
#include <SDL.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct {
    int frames, scale;
    bool smoke, fixed_date;
    Date date;
    const char *snapshot;
} Options;
typedef struct { bool running, pressed; } Input;

static bool check(bool ok, const char *operation, char *error) {
    if (!ok) snprintf(error,FLORA_ERROR_SIZE,"%s: %s",operation,SDL_GetError());
    return ok;
}
static bool positive(const char *value, int maximum, int *result, char *error) {
    errno = 0;
    char *end;
    long parsed = strtol(value,&end,10);
    if (errno || end == value || *end || parsed < 1 || parsed > maximum) {
        snprintf(error,FLORA_ERROR_SIZE,"Invalid positive integer: %s",value);
        return false;
    }
    *result = (int)parsed;
    return true;
}
static void input_handle(Input *input, const SDL_Event *event, Calendar *calendar) {
    switch (event->type) {
    case SDL_QUIT: input->running = false; break;
    case SDL_KEYDOWN:
        if (event->key.keysym.sym == SDLK_ESCAPE) input->running = false;
        break;
    case SDL_MOUSEMOTION: calendar_mouse(calendar,event->motion.x,event->motion.y); break;
    case SDL_MOUSEBUTTONDOWN:
        input->pressed = true; calendar_mouse(calendar,event->button.x,event->button.y); break;
    case SDL_MOUSEBUTTONUP:
        input->pressed = false; calendar_mouse(calendar,event->button.x,event->button.y);
        calendar_release(calendar); break;
    case SDL_WINDOWEVENT:
        if (event->window.event == SDL_WINDOWEVENT_CLOSE) input->running = false;
        if (event->window.event == SDL_WINDOWEVENT_FOCUS_LOST) input->pressed = false;
        break;
    default: break;
    }
}

/* Same event schedule and checks as native-sdl2/src/main.cpp. */
static bool smoke_event(int frame, SDL_Window *window, char *error) {
    SDL_Event event = {0};
    if (frame == 10) {
        event.type = SDL_MOUSEMOTION; event.motion.x = 200; event.motion.y = 200;
    } else if (frame == 20 || frame == 40) {
        event.type = SDL_MOUSEBUTTONDOWN; event.button.button = SDL_BUTTON_LEFT;
        event.button.x = 320; event.button.y = 80;
    } else if (frame == 30) {
        event.type = SDL_MOUSEBUTTONUP; event.button.button = SDL_BUTTON_LEFT;
        event.button.x = 320; event.button.y = 80;
    } else if (frame == 50) {
        event.type = SDL_WINDOWEVENT; event.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
    } else if (frame == 60) {
        SDL_SetWindowSize(window,800,600); return true;
    } else if (frame == 80) {
        SDL_MinimizeWindow(window); return true;
    } else if (frame == 90) {
        SDL_RestoreWindow(window); return true;
    } else if (frame == 450) {
        event.type = SDL_QUIT;
    } else return true;
    return check(SDL_PushEvent(&event) == 1,"SDL_PushEvent",error);
}

static bool run(const Options *options, char *error) {
    SDL_SetMainReady();
    if (!check(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_TIMER) == 0,"SDL_Init",error)) return false;
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,"0");
    SDL_Window *window = SDL_CreateWindow("John Maeda — Flora Calendar (C17 aligned)",
        SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,400*options->scale,400*options->scale,
        SDL_WINDOW_ALLOW_HIGHDPI|SDL_WINDOW_RESIZABLE);
    SDL_Renderer *renderer = NULL;
    SDL_Texture *texture = NULL;
    Calendar calendar = {0};
    bool ok = check(window != NULL,"SDL_CreateWindow",error);
    if (ok) {
        renderer = SDL_CreateRenderer(window,-1,SDL_RENDERER_ACCELERATED);
        if (!renderer) renderer = SDL_CreateRenderer(window,-1,SDL_RENDERER_SOFTWARE);
        ok = check(renderer != NULL,"SDL_CreateRenderer",error);
    }
    if (ok) ok = check(SDL_RenderSetLogicalSize(renderer,400,400) == 0,"SDL_RenderSetLogicalSize",error);
    if (ok) {
        texture = SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,400,400);
        ok = check(texture != NULL,"SDL_CreateTexture",error);
    }
    if (ok) ok = check(SDL_SetTextureBlendMode(texture,SDL_BLENDMODE_NONE) == 0,"SDL_SetTextureBlendMode",error);
    if (ok) ok = calendar_init(&calendar,error);
    Input input = {.running = true};
    const Uint64 origin = SDL_GetPerformanceCounter(), frequency = SDL_GetPerformanceFrequency();
    struct timespec epoch_time;
    if (ok && timespec_get(&epoch_time,TIME_UTC) != TIME_UTC) {
        snprintf(error,FLORA_ERROR_SIZE,"Cannot read system clock"); ok = false;
    }
    const int64_t epoch = ok ? (int64_t)epoch_time.tv_sec*1000+epoch_time.tv_nsec/1000000 : 0;
    int frames = 0;
    const Frame *last = NULL;
    while (ok && input.running) {
        if (options->smoke && !smoke_event(frames,window,error)) { ok = false; break; }
        SDL_Event event;
        while (SDL_PollEvent(&event)) input_handle(&input,&event,&calendar);
        if (!input.running) break;
        if (options->smoke && frames == 11 && (calendar_mouse_x(&calendar) != 200 || calendar_mouse_y(&calendar) != 200)) {
            snprintf(error,FLORA_ERROR_SIZE,"Smoke test: mouse motion not handled"); ok = false; break;
        }
        if (options->smoke && frames == 31 && calendar_morph_index(&calendar) != 1) {
            snprintf(error,FLORA_ERROR_SIZE,"Smoke test: release did not change the petal"); ok = false; break;
        }
        if (options->smoke && frames == 51 && input.pressed) {
            snprintf(error,FLORA_ERROR_SIZE,"Smoke test: focus loss left the button pressed"); ok = false; break;
        }
        const Uint64 elapsed = SDL_GetPerformanceCounter()-origin;
        const int64_t now = epoch+(int64_t)((elapsed/frequency)*1000+(elapsed%frequency)*1000/frequency);
        Date date = options->date;
        if (!options->fixed_date && !local_date(&date,error)) { ok = false; break; }
        last = calendar_render(&calendar,now,date,NULL,error);
        if (!last) { ok = false; break; }
        ok = check(SDL_UpdateTexture(texture,NULL,frame_data(last),400*(int)sizeof(uint32_t)) == 0,"SDL_UpdateTexture",error) &&
             check(SDL_SetRenderDrawColor(renderer,0,0,0,255) == 0,"SDL_SetRenderDrawColor",error) &&
             check(SDL_RenderClear(renderer) == 0,"SDL_RenderClear",error) &&
             check(SDL_RenderCopy(renderer,texture,NULL,NULL) == 0,"SDL_RenderCopy",error);
        if (!ok) break;
        SDL_RenderPresent(renderer);
        ++frames;
        if (options->frames && frames >= options->frames) break;
        SDL_Delay(5); /* Retain the C++ sleep-after-render cadence. */
    }
    if (ok && last && options->snapshot && *options->snapshot) ok = frame_save_ppm(last,options->snapshot,error);
    if (ok && options->smoke) {
        if (frames != 450 || calendar_morph_index(&calendar) != 1) {
            snprintf(error,FLORA_ERROR_SIZE,"Smoke test ended unexpectedly"); ok = false;
        } else puts("SDL smoke passed: 450 frames, mouse motion/release, focus loss, resize, minimize/restore, quit.");
    }
    calendar_destroy(&calendar);
    if (texture) SDL_DestroyTexture(texture);
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    return ok;
}

int main(int argc, char **argv) {
    Options options = {.scale = 1, .date = {1,1}};
    char error[FLORA_ERROR_SIZE] = {0};
    bool ok = true, completed = false;
    for (int i = 1; i < argc && ok; ++i) {
        const char *arg = argv[i];
        if (!strcmp(arg,"--help")) {
            puts("Flora Calendar — John Maeda (C17, C++ module boundaries)\n"
                 "Move the mouse to change size; release a mouse button to morph. Esc quits.\n"
                 "--scale 1..4  --date YYYY-MM-DD  --frames N  --snapshot FILE.ppm\n"
                 "--smoke-test  --fixtures SCENARIO EXISTING_OUTPUT_DIRECTORY  --version");
            completed = true; break;
        } else if (!strcmp(arg,"--version")) {
            SDL_version compiled, runtime;
            SDL_VERSION(&compiled); SDL_GetVersion(&runtime);
            printf("Flora C17 aligned; SDL headers %u.%u.%u; runtime %u.%u.%u\n",
                   compiled.major,compiled.minor,compiled.patch,runtime.major,runtime.minor,runtime.patch);
            completed = true; break;
        } else if (!strcmp(arg,"--fixtures") && argc == 4) {
            ok = fixtures(argv[2],argv[3],error); completed = true; break;
        } else if (!strcmp(arg,"--smoke-test")) options.smoke = true;
        else if ((!strcmp(arg,"--scale") || !strcmp(arg,"--date") || !strcmp(arg,"--frames") ||
                  !strcmp(arg,"--snapshot")) && i+1 < argc) {
            const char *value = argv[++i];
            if (!strcmp(arg,"--scale")) ok = positive(value,4,&options.scale,error);
            if (!strcmp(arg,"--frames")) ok = positive(value,10000000,&options.frames,error);
            if (!strcmp(arg,"--snapshot")) options.snapshot = value;
            if (!strcmp(arg,"--date")) { ok = parse_date(value,&options.date,error); options.fixed_date = true; }
        } else {
            snprintf(error,sizeof error,"Unknown or incomplete option: %s (see --help)",arg); ok = false;
        }
    }
    if (ok && !completed) {
        if (options.smoke && options.frames) {
            snprintf(error,sizeof error,"Use --smoke-test without --frames"); ok = false;
        } else ok = run(&options,error);
    }
    media_shutdown();
    if (!ok) fprintf(stderr,"Flora: %s\n",error);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
