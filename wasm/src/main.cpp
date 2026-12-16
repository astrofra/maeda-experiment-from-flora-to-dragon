// Browser host for the unchanged native-cpp-faithful artwork classes.
#include "cal2.hpp"
#ifdef FLORA_DRAGON
#include "dragon.hpp"
#endif
#include <SDL.h>
#include <emscripten.h>
#include <emscripten/html5.h>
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
    cal2 artwork;
    host::Frame frame;
    host::Graphics graphics{frame};
    bool manual = false;
    int frames = 0;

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
        artwork.init();
    }
    cal2panel& calendar() { return *artwork.panel; }
    void events() {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
#ifdef FLORA_DRAGON
            // The page owns the gesture until Escape returns to the calendar.
            if (calendar().npetals == 1 && event.type >= SDL_MOUSEMOTION && event.type <= SDL_MOUSEWHEEL)
                continue;
#endif
            switch (event.type) {
            case SDL_MOUSEMOTION:
                artwork.handleEvent({event.motion.state ? 506 : 503, event.motion.x, event.motion.y}); break;
            case SDL_MOUSEBUTTONDOWN:
                artwork.handleEvent({501, event.button.x, event.button.y}); break;
            case SDL_MOUSEBUTTONUP:
                artwork.handleEvent({502, event.button.x, event.button.y}); break;
            case SDL_WINDOWEVENT:
                if (event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) calendar().mbutton = false;
                break;
            default: break;
            }
        }
    }
    void draw() {
        if (!calendar().engine || !calendar().visible) return;
        calendar().run(graphics);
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
        // The shared artwork samples wall time/date at its recovered call sites.
        application->draw();
    } catch (const std::exception& error) {
        application->calendar().stop();
        emscripten_cancel_main_loop();
        reportError(error.what());
    }
}

bool visibilityChanged(int, const EmscriptenVisibilityChangeEvent* event, void* userData) {
    Application& app = *static_cast<Application*>(userData);
    if (event->hidden) {
        app.calendar().mbutton = false;
        app.calendar().hide();
    } else {
        app.calendar().show();
    }
    return false;
}
} // namespace

// Small deterministic hooks exercise the shipped binary and SDL canvas.
// --test disables automatic frames; it is used only by the browser validator.
extern "C" {
#ifdef FLORA_DRAGON
EMSCRIPTEN_KEEPALIVE void flora_dragon_enter(int active, double x, double y) {
    if (!application) return;
    auto& panel = application->calendar();
    if (active) dragon::enter(panel, x, y);
    else dragon::leave();
    panel.mbutton = false;
    panel.npetals = active ? 1 : 14;
    // Replace the calendar petals in the same event that swaps the overlay.
    // Waiting for SDL's next frame can briefly show both flowers or neither.
    application->draw();
}
#endif
EMSCRIPTEN_KEEPALIVE int flora_test_step(double time, int x, int y, int releases, int month, int day) {
    if (!application || !application->manual) return 1;
    try {
        host::useFixedTime(std::int64_t(time));
        host::useFixedDate({month, day});
        application->artwork.handleEvent({503, x, y});
        for (int i = 0; i < releases; ++i) application->artwork.handleEvent({502, x, y});
        application->draw();
        return 0;
    } catch (const std::exception& error) { reportError(error.what()); return 1; }
}
EMSCRIPTEN_KEEPALIVE int flora_test_fixtures() {
    if (!application || !application->manual) return 1;
    try { host::fixtures("/scenarios.txt", "/fixtures"); return 0; }
    catch (const std::exception& error) { reportError(error.what()); return 1; }
}
EMSCRIPTEN_KEEPALIVE int flora_state(int field) {
    if (!application) return -1;
    switch (field) {
    case 0: return application->frames;
    case 1: return application->calendar().morphc;
    case 2: return application->calendar().mx;
    case 3: return application->calendar().my;
    case 4: return application->calendar().curm;
    case 5: return application->calendar().curd;
    case 6: return application->calendar().mbutton;
    case 7: return application->calendar().visible;
    case 8: return application->calendar().engine;
    case 9: return application->calendar().nmorphs;
    default: return -1;
    }
}
}

int main(int argc, char** argv) {
    try {
        application.reset(new Application(argc == 2 && std::string(argv[1]) == "--test"));
        check(emscripten_set_visibilitychange_callback(application.get(), false, visibilityChanged) == EMSCRIPTEN_RESULT_SUCCESS,
              "visibilitychange callback");
        EmscriptenVisibilityChangeEvent visibility = {};
        check(emscripten_get_visibility_status(&visibility) == EMSCRIPTEN_RESULT_SUCCESS, "visibility status");
        visibilityChanged(0, &visibility, application.get());
        if (!application->manual) emscripten_set_main_loop(tick, 0, false);
        return 0;
    } catch (const std::exception& error) {
        reportError(error.what());
        std::cerr << "Flora: " << error.what() << '\n';
        return 1;
    }
}
