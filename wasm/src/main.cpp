#include "flora.hpp"
#include <SDL.h>
#include <emscripten.h>
#include <emscripten/html5.h>
#include <cmath>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

namespace {
void check(bool ok, const char* operation) {
    if (!ok) throw std::runtime_error(std::string(operation) + ": " + SDL_GetError());
}
EM_JS(void, reportError, (const char* message), {
    if (Module.onFloraError) Module.onFloraError(UTF8ToString(message));
});

struct Application {
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window{nullptr, SDL_DestroyWindow};
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer{nullptr, SDL_DestroyRenderer};
    std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)> texture{nullptr, SDL_DestroyTexture};
    flora::Calendar calendar;
    const double epoch = emscripten_date_now(), origin = emscripten_get_now();
    bool manual = false;
    int frames = 0;
    flora::Date date{1, 1};

    explicit Application(bool testMode) : manual(testMode) {
        SDL_SetMainReady();
        SDL_SetHint(SDL_HINT_EMSCRIPTEN_KEYBOARD_ELEMENT, "#canvas");
        check(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0, "SDL_Init");
        window.reset(SDL_CreateWindow("Calendar #3 \"Flora\"", 0, 0, 400, 400, 0));
        check(bool(window), "SDL_CreateWindow");
        // CPU pixels -> Canvas 2D: no WebGL or GPU extension is required.
        renderer.reset(SDL_CreateRenderer(window.get(), -1, SDL_RENDERER_SOFTWARE));
        check(bool(renderer), "SDL_CreateRenderer");
        check(SDL_RenderSetLogicalSize(renderer.get(), 400, 400) == 0, "SDL_RenderSetLogicalSize");
        texture.reset(SDL_CreateTexture(renderer.get(), SDL_PIXELFORMAT_ARGB8888,
                                       SDL_TEXTUREACCESS_STREAMING, 400, 400));
        check(bool(texture), "SDL_CreateTexture");
        check(SDL_SetTextureBlendMode(texture.get(), SDL_BLENDMODE_NONE) == 0, "SDL_SetTextureBlendMode");
    }
    void events() {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
            case SDL_MOUSEMOTION:
                calendar.mouse(event.motion.x, event.motion.y); break;
            case SDL_MOUSEBUTTONDOWN:
                calendar.mouse(event.button.x, event.button.y); break;
            case SDL_MOUSEBUTTONUP:
                calendar.mouse(event.button.x, event.button.y); calendar.release(); break;
            default: break;
            }
        }
    }
    void draw(double time, flora::Date today) {
        date = today;
        const flora::Frame& frame = calendar.render(std::int64_t(time), date);
        check(SDL_UpdateTexture(texture.get(), nullptr, frame.data(), 400 * sizeof(std::uint32_t)) == 0,
              "SDL_UpdateTexture");
        check(SDL_RenderClear(renderer.get()) == 0, "SDL_RenderClear");
        check(SDL_RenderCopy(renderer.get(), texture.get(), nullptr, nullptr) == 0, "SDL_RenderCopy");
        SDL_RenderPresent(renderer.get());
        ++frames;
    }
};
std::unique_ptr<Application> application;

void tick() {
    try {
        application->events();
        application->draw(std::floor(application->epoch + emscripten_get_now() - application->origin),
                          flora::localDate());
    } catch (const std::exception& error) {
        emscripten_cancel_main_loop();
        reportError(error.what());
    }
}
} // namespace

// Small deterministic hooks exercise the shipped binary and SDL canvas.
// --test disables automatic frames; it is used only by the browser validator.
extern "C" {
EMSCRIPTEN_KEEPALIVE int flora_test_step(double time, int x, int y, int releases, int month, int day) {
    if (!application || !application->manual) return 1;
    try {
        application->calendar.mouse(x, y);
        for (int i = 0; i < releases; ++i) application->calendar.release();
        application->draw(time, {month, day});
        return 0;
    } catch (const std::exception& error) { reportError(error.what()); return 1; }
}
EMSCRIPTEN_KEEPALIVE int flora_test_fixtures() {
    try { flora::fixtures("/scenarios.txt", "/fixtures"); return 0; }
    catch (const std::exception& error) { reportError(error.what()); return 1; }
}
EMSCRIPTEN_KEEPALIVE int flora_state(int field) {
    if (!application) return -1;
    switch (field) {
    case 0: return application->frames;
    case 1: return application->calendar.morphIndex();
    case 2: return application->calendar.mouseX();
    case 3: return application->calendar.mouseY();
    case 4: return application->date.month;
    case 5: return application->date.day;
    default: return -1;
    }
}
}

int main(int argc, char** argv) {
    try {
        application.reset(new Application(argc == 2 && std::string(argv[1]) == "--test"));
        if (!application->manual) emscripten_set_main_loop(tick, 0, false);
        return 0;
    } catch (const std::exception& error) {
        reportError(error.what());
        std::cerr << "Flora: " << error.what() << '\n';
        return 1;
    }
}
