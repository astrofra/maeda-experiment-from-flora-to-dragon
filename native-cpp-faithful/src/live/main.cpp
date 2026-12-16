#include "cal2.hpp"
#include "canvas.hpp"
#include <SDL.h>
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

namespace {
using live::Canvas;
using live::Point;
using live::Scene;
using live::Studio;
using live::side;
void check(bool good, const char* operation) {
    if (!good) throw std::runtime_error(std::string(operation) + ": " + SDL_GetError());
}

struct Sdl {
    explicit Sdl(bool video) {
        SDL_SetMainReady();
        check(SDL_Init(video ? SDL_INIT_VIDEO | SDL_INIT_TIMER : 0) == 0,"SDL_Init");
    }
    ~Sdl() { SDL_Quit(); }
};

struct Options {
    int frames = 0;
    bool smoke = false;
    std::string snapshot;
};

const char* controls =
    "Déplacer la souris — traverser et dépasser les formes. La hauteur change leur trajectoire.\n"
    "Clic gauche — changer de couple de pétales. Glissé gauche à travers le contour — inciser.\n"
    "Maintenir le bouton gauche — refermer et remplir les pétales.\n"
    "Glissé bouton droit — ouvrir la couronne horizontalement, écarter ou rapprocher les copies verticalement.\n"
    "Clic droit — ouvrir ou refermer et remplir les contours hérités.\n"
    "Molette — parcourir les générations après une incision. Maj + molette — changer le nombre de copies.\n\n"
    "Cliquer de nouveau sur un contour permet de transmettre une autre incision. Les traces anciennes s'effacent.\n"
    "Tab — calendrier restauré. R — repartir. F — plein écran. Espace — suspendre. Échap — quitter.";

struct Session {
    Session(cal2panel& panel, SDL_Window* window) : studio(panel), calendar(panel), window(window) {}
    Studio studio;
    cal2panel& calendar;
    SDL_Window* window;
    bool running = true, original = false, paused = false, hidden = false, guideClick = false;
    double scroll = 0;

    void toggle() {
        original = !original;
        studio.cancel();
        calendar.mbutton = false;
        SDL_SetWindowTitle(window,original ? "Flora Calendar — John Maeda" : "Flora Live");
    }

    void guide() {
        studio.cancel();
        calendar.mbutton = false;
        const SDL_MessageBoxButtonData buttons[] = {
            {SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT,0,"Reprendre"},
            {0,1,original ? "Studio" : "Calendrier"}, {0,2,"Réinitialiser"}
        };
        const SDL_MessageBoxData dialog = {SDL_MESSAGEBOX_INFORMATION,window,"Flora Live",controls,3,buttons,nullptr};
        int choice = 0;
        if (SDL_ShowMessageBox(&dialog,&choice) != 0) {
            // Some SDL video drivers cannot display a native message box.
            std::cerr << controls << '\n';
            return;
        }
        if (choice == 1) toggle();
        if (choice == 2) { if (original) toggle(); studio.reset(); }
    }

    void dispatch(const SDL_Event& event) {
        switch (event.type) {
        case SDL_QUIT: running = false; break;
        case SDL_KEYDOWN:
            if (!event.key.repeat) key(event.key.keysym.sym);
            break;
        case SDL_MOUSEMOTION:
            if (original) calendar.handleEvent({event.motion.state ? 506 : 503,
                                               event.motion.x * 400 / side,event.motion.y * 400 / side});
            else studio.move({double(event.motion.x),double(event.motion.y)});
            break;
        case SDL_MOUSEBUTTONDOWN: button(event.button,true); break;
        case SDL_MOUSEBUTTONUP: button(event.button,false); break;
        case SDL_MOUSEWHEEL: if (!original) wheel(event.wheel); break;
        case SDL_WINDOWEVENT:
            if (event.window.event == SDL_WINDOWEVENT_CLOSE) running = false;
            if (event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
                studio.cancel();
                calendar.mbutton = false;
                guideClick = false;
            }
            if (event.window.event == SDL_WINDOWEVENT_MINIMIZED) hidden = true;
            if (event.window.event == SDL_WINDOWEVENT_RESTORED) hidden = false;
            break;
        default: break;
        }
    }

    void wheel(const SDL_MouseWheelEvent& event) {
        const bool shift = (SDL_GetModState() & KMOD_SHIFT) != 0;
        // macOS may turn Shift-scroll into a horizontal wheel event.
        const double axis = shift && event.preciseY == 0 ? event.preciseX : event.preciseY;
        const double amount = event.direction == SDL_MOUSEWHEEL_FLIPPED ? -axis : axis;
        if (!shift && studio.instructions() != 0) {
            studio.scrub(amount);
        } else {
            scroll += amount;
            const int whole = static_cast<int>(std::max(-57., std::min(scroll, 57.)));
            studio.changeCopies(whole);
            scroll -= whole;
        }
    }

    void key(SDL_Keycode symbol) {
        switch (symbol) {
        case SDLK_ESCAPE:
            if (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) SDL_SetWindowFullscreen(window,0);
            else running = false;
            break;
        case SDLK_TAB: case SDLK_o: toggle(); break;
        case SDLK_F1: case SDLK_h: guide(); break;
        case SDLK_r: studio.reset(); scroll = 0; break;
        case SDLK_SPACE: paused = !paused; break;
        case SDLK_f:
            SDL_SetWindowFullscreen(window,SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
            break;
        default: break;
        }
    }

    void button(const SDL_MouseButtonEvent& event, bool down) {
        if (event.button != SDL_BUTTON_LEFT && event.button != SDL_BUTTON_RIGHT) return;
        if (original && !guideClick) {
            calendar.handleEvent({down ? 501 : 502,event.x * 400 / side,event.y * 400 / side});
            return;
        }
        const bool secondary = event.button == SDL_BUTTON_RIGHT;
        if (down && !secondary && event.x >= side - 52 && event.x <= side && event.y >= 0 && event.y <= 59) {
            guideClick = true;
            return;
        }
        if (!down && !secondary && guideClick) {
            guideClick = false;
            guide();
            return;
        }
        const Point p(event.x,event.y);
        if (down) studio.press(p,secondary);
        else studio.release(p,secondary);
    }
};

void queueButton(Point p, Uint32 type, Uint8 button) {
    SDL_Event event = {};
    event.type = type;
    event.button.button = button;
    event.button.x = int(p.x);
    event.button.y = int(p.y);
    check(SDL_PushEvent(&event) == 1,"SDL_PushEvent button");
}

void queueMotion(Point p) {
    SDL_Event e = {};
    e.type = SDL_MOUSEMOTION;
    e.motion.x = int(p.x);
    e.motion.y = int(p.y);
    check(SDL_PushEvent(&e) == 1,"SDL_PushEvent motion");
}

void queueKey(SDL_Keycode key) {
    SDL_Event e = {};
    e.type = SDL_KEYDOWN;
    e.key.keysym.sym = key;
    check(SDL_PushEvent(&e) == 1,"SDL_PushEvent key");
}

void queueWheel(float x, float y) {
    SDL_Event event = {};
    event.type = SDL_MOUSEWHEEL;
    event.wheel.preciseX = x;
    event.wheel.preciseY = y;
    check(SDL_PushEvent(&event) == 1, "SDL_PushEvent wheel");
}

std::array<Point,2> crossing(const Scene& scene) {
    const auto& pose = scene.poses.back();
    const auto& cubic = scene.contour[3];
    const Point mid = pose.map(cubic.at(.5));
    const Point tangent = pose.map(cubic.at(.6)) - pose.map(cubic.at(.4));
    const Point across(-tangent.y,tangent.x);
    const Point offset = across * (53 / std::max(1.0,across.length()));
    return {{mid-offset,mid+offset}};
}

void enqueueSmoke(int frame, const Session& session, Point& cutEnd) {
    if (frame == 2) {
        queueButton({338,480},SDL_MOUSEBUTTONDOWN,SDL_BUTTON_LEFT);
        queueButton({338,480},SDL_MOUSEBUTTONUP,SDL_BUTTON_LEFT);
    } else if (frame == 5) queueMotion({480,480});
    else if (frame == 7) {
        const auto cut = crossing(session.studio.scene());
        queueButton(cut[0],SDL_MOUSEBUTTONDOWN,SDL_BUTTON_LEFT);
        cutEnd = cut[1];
        queueMotion(cutEnd);
    } else if (frame == 102) queueWheel(0, 1);
    else if (frame == 104) queueButton(cutEnd,SDL_MOUSEBUTTONUP,SDL_BUTTON_LEFT);
    else if (frame == 110) {
        queueButton({350,380},SDL_MOUSEBUTTONDOWN,SDL_BUTTON_RIGHT);
        queueMotion({720,630});
        queueButton({720,630},SDL_MOUSEBUTTONUP,SDL_BUTTON_RIGHT);
        SDL_SetModState(KMOD_LSHIFT);
        queueWheel(9, 0);
    } else if (frame == 111) {
        SDL_SetModState(KMOD_NONE);
    } else if (frame == 121) {
        queueWheel(0, -1);
    } else if (frame == 114 || frame == 126) {
        queueButton({780,640},SDL_MOUSEBUTTONDOWN,SDL_BUTTON_RIGHT);
        queueButton({780,640},SDL_MOUSEBUTTONUP,SDL_BUTTON_RIGHT);
    } else if (frame == 132 || frame == 137) queueKey(SDLK_o);
    else if (frame == 142) SDL_SetWindowSize(session.window,760,640);
}

void smokeCheck(int frame, const Session& session, std::uint16_t& cutWord) {
    if (frame == 2) check(session.studio.pair() == 1,"Smoke: primary click");
    if (frame == 7) {
        cutWord = session.studio.instructions();
        check(cutWord != 0, "Smoke: mouse cut");
    }
    if (frame == 43) check(session.studio.scene().fill == 0 && session.studio.stroke().size() > 1,"Smoke: open held cut");
    if (frame == 101) {
        const Scene scene = session.studio.scene();
        check(scene.sealed == 1 && scene.fill == 1 && session.studio.stroke().size() > 1,
              "Smoke: filled petals while the primary button is held");
        check(session.studio.instructions() == cutWord, "Smoke: no new generation without the wheel");
    }
    if (frame == 110) {
        check(session.studio.count() == 22,"Smoke: Shift-wheel changes copy count");
        check(session.studio.handoff() == 1,"Smoke: secondary drag");
    }
    if (frame == 120) check(session.studio.instructions() != cutWord, "Smoke: wheel advances the inherited shape");
    if (frame == 132) check(session.original,"Smoke: enter restored calendar");
    if (frame == 137) check(!session.original,"Smoke: return to the studio");
    if (frame == 153) check(session.studio.instructions() == cutWord, "Smoke: reverse wheel restores the earlier shape");
}

int run(cal2panel& calendar, const Options& options) {
    using Window = std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)>;
    using Renderer = std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)>;
    using Texture = std::unique_ptr<SDL_Texture,decltype(&SDL_DestroyTexture)>;
    Window window(SDL_CreateWindow("Flora Live",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,
        options.smoke ? side : 800,options.smoke ? side : 800,SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI),SDL_DestroyWindow);
    check(bool(window),"SDL_CreateWindow");
    Renderer display(SDL_CreateRenderer(window.get(),-1,SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC),SDL_DestroyRenderer);
    if (!display) display.reset(SDL_CreateRenderer(window.get(),-1,SDL_RENDERER_SOFTWARE));
    check(bool(display),"SDL_CreateRenderer");
    check(SDL_RenderSetLogicalSize(display.get(),side,side) == 0,"SDL_RenderSetLogicalSize");
    SDL_SetWindowMinimumSize(window.get(),300,300);
    Texture live(SDL_CreateTexture(display.get(),SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,side,side),SDL_DestroyTexture);
    Texture restored(SDL_CreateTexture(display.get(),SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,400,400),SDL_DestroyTexture);
    check(bool(live) && bool(restored),"SDL_CreateTexture");
    SDL_SetTextureScaleMode(live.get(),SDL_ScaleModeLinear);
    SDL_SetTextureScaleMode(restored.get(),SDL_ScaleModeNearest);
    Canvas canvas;
    host::Frame frame;
    host::Graphics graphics(frame);
    Session session(calendar,window.get());
    const double frequency = double(SDL_GetPerformanceFrequency());
    Uint64 previous = SDL_GetPerformanceCounter();
    int frames = 0;
    Point smokeCutEnd;
    std::uint16_t smokeCutWord = 0;
    while (session.running) {
        if (options.smoke) enqueueSmoke(frames,session,smokeCutEnd);
        SDL_Event event;
        while (SDL_PollEvent(&event)) session.dispatch(event);
        if (!session.running) break;
        if (options.smoke) smokeCheck(frames,session,smokeCutWord);
        const Uint64 now = SDL_GetPerformanceCounter();
        const double elapsed = options.smoke ? 1/60.0 : std::min(.06,(now-previous)/frequency);
        previous = now;
        if (session.hidden && !options.smoke) { SDL_Delay(45); continue; }
        if (!session.paused && !session.original) session.studio.advance(elapsed);
        if (session.original) {
            calendar.run(graphics);
            check(SDL_UpdateTexture(restored.get(),nullptr,frame.data(),400*sizeof(std::uint32_t)) == 0,"Upload calendar");
        } else {
            canvas.render(session.studio,true);
            check(SDL_UpdateTexture(live.get(),nullptr,canvas.data(),side*sizeof(std::uint32_t)) == 0,"Upload studio");
        }
        SDL_SetRenderDrawColor(display.get(),0,0,0,255);
        SDL_RenderClear(display.get());
        check(SDL_RenderCopy(display.get(),session.original ? restored.get() : live.get(),nullptr,nullptr) == 0,"Present frame");
        SDL_RenderPresent(display.get());
        ++frames;
        if (options.frames && frames >= options.frames) break;
        // Bound the loop when a software driver cannot pace presentation.
        if ((SDL_GetPerformanceCounter()-now)/frequency < .002) SDL_Delay(5);
    }
    calendar.stop();
    if (!options.snapshot.empty()) {
        canvas.render(session.studio,false);
        canvas.save(options.snapshot);
    }
    if (options.smoke) std::cout << "Live SDL smoke passed: held fill, reversible wheel, Shift-wheel, hand-off, calendar and resize.\n";
    return 0;
}

void gallery(const cal2panel& calendar, const std::string& directory) {
    Studio studio(calendar);
    Canvas canvas;
    auto capture = [&](const char* name) {
        canvas.render(studio,false);
        canvas.save(directory + "/" + name + ".png");
    };
    studio.advance(.9);
    capture("01-flora");
    studio.move({side*.70,side*.5});
    studio.advance(.8);
    capture("02-overrun");
    studio.press({330,360},true);
    studio.move({535,555});
    studio.release({535,555},true);
    studio.changeCopies(11);
    capture("03-handoff");
    const auto cut = crossing(studio.scene());
    studio.press(cut[0],false);
    studio.move(cut[1]);
    check(studio.instructions() != 0,"Gallery: incision misses the contour");
    studio.scrub(1);
    studio.advance(.6);
    capture("04-inheritance");
    studio.scrub(1.4);
    studio.advance(.6);
    studio.advance(.8);
    capture("05-rematerialization");
    studio.release(cut[1],false);
}
}

int main(int argc, char** argv) {
    try {
        const std::string mode = argc > 1 ? argv[1] : "";
        if (mode == "--help") {
            std::cout << "Flora Live — macOS C++\n" << controls << "\n"
                      << "--verify | --gallery DIR | --icon PNG | --smoke-test | --frames N [--snapshot PNG]\n";
            return 0;
        }
        const bool headless = mode == "--verify" || mode == "--gallery" || mode == "--icon";
        Sdl sdl(!headless);
        cal2 app;
        app.init();
        if (mode == "--verify" && argc == 2) {
            live::validateModel(*app.panel);
            std::cout << "Verified live parameters, subtree inheritance, relay, closure and bounds.\n";
            return 0;
        }
        if (mode == "--gallery" && argc == 3) { gallery(*app.panel,argv[2]); return 0; }
        if (mode == "--icon" && argc == 3) {
            Studio studio(*app.panel);
            studio.move({side*.698,side*.5});
            studio.advance(1.4);
            Canvas canvas;
            canvas.render(studio,false,true);
            canvas.save(argv[2]);
            return 0;
        }
        Options options;
        for (int i = 1; i < argc; ++i) {
            const std::string arg = argv[i];
            if (arg == "--smoke-test") options.smoke = true;
            else if (arg == "--frames" && i + 1 < argc) {
                const std::string value = argv[++i];
                std::size_t end = 0;
                options.frames = std::stoi(value,&end);
                if (end != value.size() || options.frames < 1 || options.frames > 10000)
                    throw std::runtime_error("Invalid frame count");
            } else if (arg == "--snapshot" && i + 1 < argc) options.snapshot = argv[++i];
            else throw std::runtime_error("Unknown or incomplete option: " + arg + " (see --help)");
        }
        if (options.smoke) {
            if (options.frames) throw std::runtime_error("Use --smoke-test without --frames");
            options.frames = 182;
        }
        return run(*app.panel,options);
    } catch (const std::exception& error) {
        std::cerr << "Flora Live: " << error.what() << '\n';
        return 1;
    }
}
