#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>

#include "catalog.h"
#include "gfx.h"
#include "sys.h"
#include "ui.h"

namespace {

std::string exeDir(const char* argv0) {
    std::string p = argv0 ? argv0 : "";
    size_t sl = p.rfind('/');
    return sl == std::string::npos ? "." : p.substr(0, sl);
}

ryan::Action fromButton(int btn) {
    switch (btn) {
        case SDL_GAMEPAD_BUTTON_DPAD_UP: return ryan::Action::Up;
        case SDL_GAMEPAD_BUTTON_DPAD_DOWN: return ryan::Action::Down;
        case SDL_GAMEPAD_BUTTON_DPAD_LEFT: return ryan::Action::Left;
        case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: return ryan::Action::Right;
        case SDL_GAMEPAD_BUTTON_SOUTH: return ryan::Action::Confirm;  // Physical b1 = Accept
        case SDL_GAMEPAD_BUTTON_EAST: return ryan::Action::Back;      // Physical b0 = Deny
        case SDL_GAMEPAD_BUTTON_WEST: return ryan::Action::X;
        case SDL_GAMEPAD_BUTTON_NORTH: return ryan::Action::Y;
        case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: return ryan::Action::L1;
        case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: return ryan::Action::R1;
        case SDL_GAMEPAD_BUTTON_START: return ryan::Action::Start;
        case SDL_GAMEPAD_BUTTON_BACK:
        case SDL_GAMEPAD_BUTTON_GUIDE: return ryan::Action::Select;
        case SDL_GAMEPAD_BUTTON_MISC1: return ryan::Action::Fn;
        default: return ryan::Action::None;
    }
}

ryan::Action fromKey(SDL_Keycode k) {
    switch (k) {
        case SDLK_UP: return ryan::Action::Up;
        case SDLK_DOWN: return ryan::Action::Down;
        case SDLK_LEFT: return ryan::Action::Left;
        case SDLK_RIGHT: return ryan::Action::Right;
        case SDLK_RETURN:
        case SDLK_Z: return ryan::Action::Confirm;
        case SDLK_ESCAPE:
        case SDLK_BACKSPACE:
        case SDLK_X: return ryan::Action::Back;
        case SDLK_A: return ryan::Action::X;
        case SDLK_S: return ryan::Action::Y;
        case SDLK_Q: return ryan::Action::L1;
        case SDLK_W: return ryan::Action::R1;
        case SDLK_1:
        case SDLK_PAGEUP: return ryan::Action::L2;
        case SDLK_2:
        case SDLK_PAGEDOWN: return ryan::Action::R2;
        case SDLK_SPACE: return ryan::Action::Start;
        case SDLK_TAB: return ryan::Action::Select;
        case SDLK_F:
        case SDLK_F1: return ryan::Action::Fn;
        default: return ryan::Action::None;
    }
}

bool repeatable(ryan::Action a) {
    return a == ryan::Action::Up || a == ryan::Action::Down || a == ryan::Action::Left ||
           a == ryan::Action::Right || a == ryan::Action::L1 || a == ryan::Action::R1;
}

}  // namespace

int main(int argc, char** argv) {
    std::string home = getenv("HOME") ? getenv("HOME") : "/home/player";
    std::string assetsDir = exeDir(argc > 0 ? argv[0] : "") + "/assets";

    fprintf(stderr, "ryanos: starting home=%s assets=%s\n", home.c_str(), assetsDir.c_str());
    ryan::Gfx gfx;
    if (!gfx.init(assetsDir, 640, 480)) {
        fprintf(stderr, "ryanos: Gfx::init failed\n");
        return 1;
    }

    auto drawBootProgress = [&](float pct, const std::string& label) {
        pct = std::clamp(pct, 0.f, 1.f);
        gfx.beginFrame(1.f / 60.f);
        gfx.drawWallpaper(ryan::Color::hex(0xF59E0B));
        gfx.pixelIcon("system.png", {float(gfx.W) * 0.5f - 24.f, 146.f, 48.f, 48.f}, 1.f);
        gfx.text(ryan::FontRole::Hero, "ry@n का Console", float(gfx.W) * 0.5f, 206.f, ryan::Color::hex(0xFFFFFF), 540.f, 1);
        ryan::Rect pb{float(gfx.W) * 0.5f - 122.f, 246.f, 244.f, 20.f};
        gfx.roundRect(pb, 10.f, ryan::Color::hex(0x061B20, 235));
        gfx.roundBorder(pb, 10.f, 1.f, ryan::Color::hex(0xFFFFFF, 90));
        int blocks = std::max(1, int((pb.w - 6.f) * pct / 14.f));
        for (int i = 0; i < blocks; ++i) {
            ryan::Color bc = ryan::Color::lerp(ryan::Color::hex(0xF97316), ryan::Color::hex(0xFDE047), float(i) / 16.f);
            gfx.roundRect({pb.x + 3.f + i * 14.f, pb.y + 3.f, 11.f, 14.f}, 3.f, bc);
        }
        gfx.text(ryan::FontRole::SmallBold, label + "  •  बस एक पल", float(gfx.W) * 0.5f, 282.f,
                 ryan::Color::hex(0xFFE880), 560.f, 1);
        gfx.text(ryan::FontRole::Tiny, std::to_string(int(pct * 100.f)) + "%", float(gfx.W) * 0.5f, 304.f,
                 ryan::Color::hex(0xD8ECEE), 0, 1);
        gfx.endFrame();
    };
    drawBootProgress(0.05f, "Starting ry@n OS");

    ryan::Catalog cat;
    cat.init(home, drawBootProgress);
    gfx.setTheme(ryan::Theme(cat.theme));
    fprintf(stderr, "ryanos: catalog loaded %zu games across %zu consoles (theme=%s)\n",
            cat.games.size(), cat.consoles.size(), ryan::themeName(ryan::Theme(cat.theme)));

    ryan::System sys;
    sys.init(home);

    ryan::ShellUI ui;
    ui.init(&cat, &sys, &gfx);

    // Open gamepad after first frame to keep cold boot snappy
    SDL_Gamepad* pad = nullptr;
    bool padInit = false;

    ryan::Action held = ryan::Action::None;
    double heldSince = 0.0, nextRepeat = 0.0;
    int stickX = 0, stickY = 0;
    ryan::Action stickDir = ryan::Action::None;
    int rstickX = 0, rstickY = 0;
    ryan::Action rstickDir = ryan::Action::None;
    bool l2Held = false, r2Held = false;
    double lastFnSec = -10.0;

    uint64_t lastNs = SDL_GetTicksNS();
    float smoothDt = 1.f / 60.f;
    double lastPoll = 0.0;
    bool running = true;

    auto isRep = [](ryan::Action a) {
        return repeatable(a) || a == ryan::Action::DockLeft || a == ryan::Action::DockRight;
    };
    auto press = [&](ryan::Action a) {
        if (a == ryan::Action::None) return;
        ui.handleAction(a, false);
        if (isRep(a)) {
            held = a;
            heldSince = SDL_GetTicksNS() / 1e9;
            nextRepeat = heldSince + 0.28;
        }
    };

    while (running && !ui.quitRequested) {
        uint64_t nowNs = SDL_GetTicksNS();
        float rawDt = std::clamp(float((nowNs - lastNs) / 1e9), 0.001f, 0.033f);
        smoothDt = smoothDt * 0.45f + rawDt * 0.55f;
        lastNs = nowNs;
        double nowSec = nowNs / 1e9;

        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_EVENT_QUIT) running = false;
            else if (ev.type == SDL_EVENT_GAMEPAD_ADDED) {
                if (!pad) pad = SDL_OpenGamepad(ev.gdevice.which);
            } else if (ev.type == SDL_EVENT_GAMEPAD_REMOVED) {
                if (pad && SDL_GetGamepadID(pad) == ev.gdevice.which) {
                    SDL_CloseGamepad(pad);
                    pad = nullptr;
                    held = ryan::Action::None;
                    stickDir = ryan::Action::None;
                    rstickDir = ryan::Action::None;
                }
            } else if (ev.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
                ryan::Action a = fromButton(ev.gbutton.button);
                if (a == ryan::Action::Fn) {
                    if (nowSec - lastFnSec > 0.25) { lastFnSec = nowSec; held = ryan::Action::None; stickDir = rstickDir = ryan::Action::None; press(a); }
                } else press(a);
            } else if (ev.type == SDL_EVENT_JOYSTICK_BUTTON_DOWN) {
                // GA36-MB hardware FN (BTN_MODE) is raw joystick button 10 (unmapped in panel1 SDL_GAMECONTROLLERCONFIG!)
                if (ev.jbutton.button == 10 && nowSec - lastFnSec > 0.25) {
                    lastFnSec = nowSec;
                    held = ryan::Action::None;
                    stickDir = rstickDir = ryan::Action::None;
                    press(ryan::Action::Fn);
                }
            } else if (ev.type == SDL_EVENT_GAMEPAD_BUTTON_UP) {
                if (fromButton(ev.gbutton.button) == held) held = ryan::Action::None;
            } else if (ev.type == SDL_EVENT_GAMEPAD_AXIS_MOTION) {
                if (ev.gaxis.axis == SDL_GAMEPAD_AXIS_LEFTX || ev.gaxis.axis == SDL_GAMEPAD_AXIS_LEFTY) {
                    if (ev.gaxis.axis == SDL_GAMEPAD_AXIS_LEFTX) stickX = ev.gaxis.value;
                    else stickY = ev.gaxis.value;
                    ui.setCursorAxes(stickX / 32767.f, stickY / 32767.f, rstickX / 32767.f, rstickY / 32767.f);
                    if (!ui.cursorMode()) {
                        int ax = std::abs(stickX), ay = std::abs(stickY);
                        ryan::Action next = ryan::Action::None;
                        if (std::max(ax, ay) >= 15000) {
                            next = ax >= ay ? (stickX < 0 ? ryan::Action::Left : ryan::Action::Right)
                                            : (stickY < 0 ? ryan::Action::Up : ryan::Action::Down);
                        } else if (stickDir != ryan::Action::None && std::max(ax, ay) >= 8000) {
                            next = stickDir;
                        }
                        if (next != stickDir) {
                            if (held == stickDir) held = ryan::Action::None;
                            stickDir = next;
                            press(next);
                        }
                    }
                } else if (ev.gaxis.axis == SDL_GAMEPAD_AXIS_RIGHTX || ev.gaxis.axis == SDL_GAMEPAD_AXIS_RIGHTY) {
                    if (ev.gaxis.axis == SDL_GAMEPAD_AXIS_RIGHTX) rstickX = ev.gaxis.value;
                    else rstickY = ev.gaxis.value;
                    ui.setCursorAxes(stickX / 32767.f, stickY / 32767.f, rstickX / 32767.f, rstickY / 32767.f);
                    if (!ui.cursorMode()) {
                        int rx = std::abs(rstickX), ry = std::abs(rstickY);
                        ryan::Action rnext = ryan::Action::None;
                        if (std::max(rx, ry) >= 15000) {
                            rnext = rx >= ry ? (rstickX < 0 ? ryan::Action::DockLeft : ryan::Action::DockRight)
                                             : (rstickY < 0 ? ryan::Action::DockUp : ryan::Action::DockDown);
                        } else if (rstickDir != ryan::Action::None && std::max(rx, ry) >= 8000) {
                            rnext = rstickDir;
                        }
                        if (rnext != rstickDir) {
                            if (held == rstickDir) held = ryan::Action::None;
                            rstickDir = rnext;
                            press(rnext);
                        }
                    }
                } else if (ev.gaxis.axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER) {
                    bool down = ev.gaxis.value >= 18000;
                    if (down && !l2Held) press(ryan::Action::L2);
                    l2Held = down;
                } else if (ev.gaxis.axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) {
                    bool down = ev.gaxis.value >= 18000;
                    if (down && !r2Held) press(ryan::Action::R2);
                    r2Held = down;
                }
            } else if (ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat) {
                press(fromKey(ev.key.key));
            } else if (ev.type == SDL_EVENT_KEY_UP) {
                if (fromKey(ev.key.key) == held) held = ryan::Action::None;
            }
        }

        if (held != ryan::Action::None && nowSec >= nextRepeat) {
            ui.handleAction(held, true);
            nextRepeat = nowSec + (nowSec - heldSince > 1.2 ? 0.048 : 0.082);
        }

        if (nowSec - lastPoll > 4.0) {
            lastPoll = nowSec;
            sys.poll();
        }

        ui.update(smoothDt);
        gfx.beginFrame(smoothDt);
        ui.draw(smoothDt);
        gfx.endFrame();

        if (!padInit) {
            padInit = true;
            SDL_InitSubSystem(SDL_INIT_GAMEPAD);
        }
    }

    if (pad) SDL_CloseGamepad(pad);
    ui.shutdown();
    gfx.shutdown();
    return 0;
}
