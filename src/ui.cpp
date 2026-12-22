#include "ui.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <ctime>

namespace ryan {

namespace {

constexpr float kRailX = 12.f, kRailY = 36.f, kRailW = 162.f, kRailH = 382.f;
constexpr float kRailRowH = 36.f;
constexpr float kStageX = 186.f, kStageY = 36.f, kStageW = 442.f;
constexpr float kHeroH = 236.f;
constexpr float kTitleBarH = 26.f;
constexpr float kStripY = kStageY + kHeroH + 14.f;
constexpr float kCardW = 106.f, kCardH = 132.f, kCardGap = 10.f;
constexpr int kDockCount = 6;   // Start, All, Search, Favs, Auto-Sort, Settings
constexpr int kStartCount = 8;  // Random, Jump A-Z, Search, Theme, Control Center, Extras, Reboot, Power Off
constexpr int kQuickCount = 10; // Vol, Bright, Theme, SFX, Hide Dupes, Auto-Sort, Free RAM, Log, Restart, Power Off
constexpr float kAttractIdleSec = 120.f;
constexpr float kAttractCycleSec = 4.5f;

const char* kOskRows[4] = {
    "QWERTYUIOP",
    "ASDFGHJKL<",
    "ZXCVBNM012",
    "3456789 _!",
};

const char kAzChars[] = "#ABCDEFGHIJKLMNOPQRSTUVWXYZ";
constexpr int kAzCount = 27;

struct ThemeChrome {
    Color titleL;
    Color titleR;
    Color pillL;
    Color glass;
    Color glassStrong;
    Color glassBar;
    Color dock;
    Color overlayBg;
    Color scrim;
    Color cardDark;
    Color spec;
    Color border;
    Color text;
    Color sub;
    Color dim;
    Color gold;
    Color green;
    Color red;
    Color accentBias;
    float accentMix;  // 0 = pure console accent, 1 = pure accentBias
};

ThemeChrome chromeFor(Theme t) {
    switch (t) {
        case Theme::Tigger:
            return {
                Color::hex(0x0A3540, 218), Color::hex(0x1D7888, 198), Color::hex(0x0E7490, 228),
                Color::hex(0x06191F, 200), Color::hex(0x082026, 248), Color::hex(0x05181E, 208),
                Color::hex(0x061C22, 212), Color::hex(0x031116, 148), Color::hex(0x041217, 238),
                Color::hex(0x06181E, 232), Color::hex(0xFFFFFF, 96),  Color::hex(0xFFFFFF, 74),
                Color::hex(0xFFFFFF),      Color::hex(0xD8ECEE),      Color::hex(0x98C4C8),
                Color::hex(0xFBBF24),      Color::hex(0x34D399),      Color::hex(0xF87171),
                Color::hex(0x2DD4BF),      0.18f
            };
        case Theme::Midnight:
            return {
                Color::hex(0x171F4A, 222), Color::hex(0x2A3E82, 198), Color::hex(0x4338CA, 228),
                Color::hex(0x0B1122, 196), Color::hex(0x0F172E, 248), Color::hex(0x080D1C, 208),
                Color::hex(0x0C1328, 212), Color::hex(0x040712, 152), Color::hex(0x070B18, 238),
                Color::hex(0x0B1224, 235), Color::hex(0xE0E7FF, 96),  Color::hex(0xA5B4FC, 76),
                Color::hex(0xF8FAFC),      Color::hex(0xCBD5E1),      Color::hex(0x94A3B8),
                Color::hex(0xFBBF24),      Color::hex(0x2DD4BF),      Color::hex(0xFB7185),
                Color::hex(0x818CF8),      0.20f
            };
        case Theme::Vapor:
            return {
                Color::hex(0x4C1359, 224), Color::hex(0xC02678, 198), Color::hex(0xA21CAF, 228),
                Color::hex(0x1A0B2E, 194), Color::hex(0x220F3A, 248), Color::hex(0x170928, 208),
                Color::hex(0x1E0D34, 210), Color::hex(0x11051E, 146), Color::hex(0x140724, 236),
                Color::hex(0x1B0C2E, 232), Color::hex(0xFCE7F3, 98),  Color::hex(0xF472B6, 86),
                Color::hex(0xFFF1F2),      Color::hex(0xFBCFE8),      Color::hex(0xD8B4FE),
                Color::hex(0xFDE047),      Color::hex(0x22D3EE),      Color::hex(0xFB7185),
                Color::hex(0xF472B6),      0.26f
            };
        case Theme::GameBoy:
            return {
                Color::hex(0x306230, 238), Color::hex(0x1D4B1D, 232), Color::hex(0x306230, 240),
                Color::hex(0x0F380F, 222), Color::hex(0x0F380F, 250), Color::hex(0x0F380F, 236),
                Color::hex(0x0F380F, 228), Color::hex(0x0A240A, 162), Color::hex(0x0B2B0B, 238),
                Color::hex(0x143D14, 238), Color::hex(0xCADC9F, 92),  Color::hex(0x9BBC0F, 128),
                Color::hex(0xE8F8B8),      Color::hex(0xCADC9F),      Color::hex(0x9BBC0F),
                Color::hex(0xE6F882),      Color::hex(0x9BBC0F),      Color::hex(0xD6B44C),
                Color::hex(0x9BBC0F),      0.72f
            };
        case Theme::Pokemon:
            return {
                Color::hex(0xB91C1C, 236), Color::hex(0xEF4444, 222), Color::hex(0x1D4ED8, 236),
                Color::hex(0x141923, 212), Color::hex(0x111620, 248), Color::hex(0x18141E, 218),
                Color::hex(0x141923, 224), Color::hex(0x0C070B, 152), Color::hex(0x11131C, 238),
                Color::hex(0x181D2A, 238), Color::hex(0xFFFFFF, 108), Color::hex(0xF8FAFC, 96),
                Color::hex(0xF8FAFC),      Color::hex(0xE2E8F0),      Color::hex(0xFCA5A5),
                Color::hex(0xFACC15),      Color::hex(0x4ADE80),      Color::hex(0xFB7185),
                Color::hex(0xFACC15),      0.26f
            };
        default:  // Win95 Teal
            return {
                Color::hex(0x0E2A6E, 210), Color::hex(0x1D6FB8, 185), Color::hex(0x1D4ED8, 228),
                Color::hex(0x0A1E24, 186), Color::hex(0x0C222A, 248), Color::hex(0x082228, 196),
                Color::hex(0x0C222A, 196), Color::hex(0x021418, 130), Color::hex(0x06121A, 236),
                Color::hex(0x082026, 235), Color::hex(0xFFFFFF, 92),  Color::hex(0xFFFFFF, 70),
                Color::hex(0xFFFFFF),      Color::hex(0xD8ECEE),      Color::hex(0x9CC8CC),
                Color::hex(0xFBBF24),      Color::hex(0x34D399),      Color::hex(0xF87171),
                Color::hex(0x38BDF8),      0.0f
            };
    }
}

Color dynAccent(const ThemeChrome& th, float r, float g, float b) {
    Color raw{uint8_t(std::clamp(r, 0.f, 255.f)), uint8_t(std::clamp(g, 0.f, 255.f)), uint8_t(std::clamp(b, 0.f, 255.f)), 255};
    return Color::lerp(raw, th.accentBias, th.accentMix);
}

char firstAzKey(const std::string& title) {
    for (unsigned char c : title) {
        if (std::isspace(c)) continue;
        if (std::isalpha(c)) return char(std::toupper(c));
        return '#';
    }
    return '#';
}

}  // namespace

void ShellUI::init(Catalog* cat, System* sys, Gfx* gfx) {
    cat_ = cat;
    sys_ = sys;
    gfx_ = gfx;
    sfx_.enabled = cat_ ? cat_->sfxEnabled : true;
    railIdx_ = 2;
    if (cat_ && !cat_->consoles.empty()) {
        for (size_t i = 0; i < cat_->consoles.size(); ++i) {
            if (!cat_->consoles[i].games.empty()) { railIdx_ = int(i); break; }
        }
        if (railIdx_ >= (int)cat_->consoles.size()) railIdx_ = 0;
        ambientColor_ = cat_->consoles[railIdx_].accent;
        ambientR_ = float((ambientColor_ >> 16) & 0xff);
        ambientG_ = float((ambientColor_ >> 8) & 0xff);
        ambientB_ = float(ambientColor_ & 0xff);
    }
    railPill_.set(float(railIdx_));
    railScroll_.set(0.f);
    stripScroll_.set(0.f);
    heroFade_.set(1.f);
    artCrossfade_.set(1.f);
    searchFade_.set(0.f);
    quickSlide_.set(0.f);
    startSlide_.set(0.f);
    startCursorS_.set(0.f);
    azFade_.set(0.f);
    attractFade_.set(0.f);
    attractArtFade_.set(1.f);
    hudPopFade_.set(0.f);
    launchFade_.set(0.f);
    toastFade_.set(0.f);
    dockCursorS_.set(0.f);
    dockGlow_.set(0.f);
    uiTime_ = 0.f;
    idleTimer_ = 0.f;
    if (sys_ && sys_->status.hasCrashNotice) {
        crashBannerText_ = sys_->status.lastCrashSummary;
        crashBannerTimer_ = 6.5f;
        crashBannerFade_.set(1.f);
    } else {
        crashBannerText_.clear();
        crashBannerTimer_ = 0.f;
        crashBannerFade_.set(0.f);
    }
    usbWas_ = sys_ ? sys_->status.usbConnected : false;
    syncTargets();
    if (cat_ && !cat_->consoles.empty()) {
        const auto& b = cat_->consoles[railIdx_];
        if (!b.games.empty()) curArtPath_ = cat_->games[b.games[gameIdx_]].artPath;
    }
}

void ShellUI::shutdown() {
    sfx_.close();
}

int ShellUI::nextRand(int maxExclusive) {
    if (maxExclusive <= 0) return 0;
    uint32_t x = rngState_ ^ uint32_t(uiTime_ * 1000.f + 13.f);
    if (x == 0) x = 0x9E3779B9u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rngState_ = x;
    return int(x % uint32_t(maxExclusive));
}

void ShellUI::showHudPop(const std::string& label, int val, Color col) {
    hudPopText_ = label;
    hudPopVal_ = std::clamp(val, 0, 100);
    hudPopCol_ = col;
    hudPopTimer_ = 1.4f;
    hudPopFade_.go(1.f, 18.f);
}

void ShellUI::cycleTheme(int dir) {
    if (!cat_ || !gfx_) return;
    int cnt = int(Theme::Count);
    int next = (cat_->theme + dir + cnt) % cnt;
    cat_->theme = next;
    gfx_->setTheme(Theme(next));
    cat_->saveSettings();
    toastMsg_ = std::string("Theme: ") + themeName(Theme(next));
    toastTimer_ = 2.0f;
    sfx_.play(Sfx::Sound::Confirm);
}

void ShellUI::openStartMenu() {
    focus_ = Focus::StartMenu;
    startCursor_ = 0;
    startCursorS_.set(0.f);
    startSlide_.go(1.f, 16.f);
    dockGlow_.go(0.f, 16.f);
    sfx_.play(Sfx::Sound::Confirm);
}

void ShellUI::openAzJump() {
    if (!cat_ || cat_->consoles.empty()) return;
    const auto& b = cat_->consoles[railIdx_];
    if (b.games.empty()) return;
    char curCh = firstAzKey(cat_->games[b.games[gameIdx_]].title);
    for (int i = 0; i < kAzCount; ++i) {
        if (kAzChars[i] == curCh) { azCursor_ = i; break; }
    }
    focus_ = Focus::AzJump;
    azFade_.go(1.f, 16.f);
    startSlide_.go(0.f, 18.f);
    sfx_.play(Sfx::Sound::Confirm);
}

void ShellUI::jumpToExtras() {
    if (!cat_) return;
    for (size_t i = 0; i < cat_->consoles.size(); ++i) {
        if (cat_->consoles[i].name == "Extras") {
            railIdx_ = int(i);
            syncTargets();
            focus_ = Focus::Rail;
            sfx_.play(Sfx::Sound::Confirm);
            return;
        }
    }
    toastMsg_ = "No Extras items found";
    toastTimer_ = 2.0f;
}

void ShellUI::launchRandomGame() {
    if (!cat_ || cat_->games.empty()) return;
    std::vector<int> pool;
    for (size_t i = 0; i < cat_->games.size(); ++i) {
        if (!cat_->games[i].terminal && !cat_->games[i].artPath.empty()) pool.push_back(int(i));
    }
    if (pool.empty()) {
        for (size_t i = 0; i < cat_->games.size(); ++i) {
            if (!cat_->games[i].terminal) pool.push_back(int(i));
        }
    }
    if (pool.empty()) return;
    int pick = pool[nextRand(int(pool.size()))];
    toastMsg_ = "Lucky pick: " + cat_->games[pick].title;
    toastTimer_ = 2.0f;
    startLaunch(pick);
}

void ShellUI::enterAttract() {
    if (!cat_ || cat_->games.empty()) return;
    std::vector<int> pool;
    for (size_t i = 0; i < cat_->games.size(); ++i) {
        if (!cat_->games[i].terminal && !cat_->games[i].artPath.empty()) pool.push_back(int(i));
    }
    if (pool.empty()) return;
    preAttractFocus_ = focus_;
    focus_ = Focus::Attract;
    attractGame_ = pool[nextRand(int(pool.size()))];
    prevAttractGame_ = -1;
    attractTimer_ = 0.f;
    attractFade_.go(1.f, 6.f);
    attractArtFade_.set(1.f);
}

void ShellUI::wakeAttract() {
    focus_ = preAttractFocus_;
    attractFade_.go(0.f, 14.f);
    idleTimer_ = 0.f;
    sfx_.play(Sfx::Sound::Wake);
}

int ShellUI::countAzMatches(char ch) const {
    if (!cat_ || cat_->consoles.empty()) return 0;
    const auto& b = cat_->consoles[railIdx_];
    int c = 0;
    for (int gi : b.games) {
        if (firstAzKey(cat_->games[gi].title) == ch) ++c;
    }
    return c;
}

int ShellUI::findFirstAzMatch(char ch) const {
    if (!cat_ || cat_->consoles.empty()) return -1;
    const auto& b = cat_->consoles[railIdx_];
    for (size_t i = 0; i < b.games.size(); ++i) {
        if (firstAzKey(cat_->games[b.games[i]].title) == ch) return int(i);
    }
    return -1;
}

void ShellUI::trackHeroArt() {
    if (!cat_ || cat_->consoles.empty()) return;
    const auto& b = cat_->consoles[railIdx_];
    std::string nextArt;
    if (!b.games.empty() && gameIdx_ >= 0 && gameIdx_ < int(b.games.size())) {
        nextArt = cat_->games[b.games[gameIdx_]].artPath;
    }
    if (nextArt != curArtPath_) {
        prevArtPath_ = curArtPath_;
        curArtPath_ = nextArt;
        artCrossfade_.set(0.f);
        artCrossfade_.go(1.f, 15.f);  // ~0.18s silky crossfade
    }
}

void ShellUI::syncTargets() {
    if (!cat_ || cat_->consoles.empty()) return;
    railIdx_ = std::clamp(railIdx_, 0, int(cat_->consoles.size()) - 1);
    auto& b = cat_->consoles[railIdx_];
    int n = int(b.games.size());
    gameIdx_ = n > 0 ? std::clamp(b.cursor, 0, n - 1) : 0;
    if (n == 0 && focus_ == Focus::Games) focus_ = Focus::Rail;

    float visFull = 10.f;
    float rTarget = std::clamp(float(railIdx_) - visFull * 0.5f + 0.5f, 0.f,
                               std::max(0.f, float(cat_->consoles.size()) - visFull));
    railScroll_.go(rTarget, 12.f);
    railPill_.go(float(railIdx_), 16.f);

    float sTarget = std::max(0.f, float(gameIdx_) - 1.2f);
    sTarget = std::min(sTarget, std::max(0.f, float(n) - 3.6f));
    stripScroll_.go(sTarget, 13.f);
    ambientColor_ = b.accent;
    trackHeroArt();
}

void ShellUI::refreshSearch() {
    searchResults_ = cat_->search(query_);
    searchCursor_ = 0;
    searchScroll_ = 0;
    searchCursorS_.set(0.f);
    searchScrollS_.set(0.f);
}

void ShellUI::startLaunch(int gIdx) {
    if (gIdx < 0 || gIdx >= int(cat_->games.size())) return;
    // Minimize all overlays immediately so a failed/crashed launch never lands back inside a popup!
    searchFade_.go(0.f, 18.f);
    searchFocusList_ = false;
    quickSlide_.set(0.f);
    startSlide_.set(0.f);
    azFade_.set(0.f);
    attractFade_.set(0.f);
    dockGlow_.set(0.f);
    sfx_.play(Sfx::Sound::Launch);
    focus_ = Focus::Launching;
    launching_ = true;
    launchGame_ = gIdx;
    launchDisplayIdx_ = gIdx;
    launchTimer_ = 0.f;
    idleTimer_ = 0.f;
    launchFade_.go(1.f, 11.f);
}

void ShellUI::toggleKeyboardKey(Action act) {
    if (act == Action::Up) { oskRow_ = (oskRow_ + 3) % 4; sfx_.play(Sfx::Sound::Tick); }
    else if (act == Action::Down) { oskRow_ = (oskRow_ + 1) % 4; sfx_.play(Sfx::Sound::Tick); }
    else if (act == Action::Left) { oskCol_ = (oskCol_ + 9) % 10; sfx_.play(Sfx::Sound::Tick); }
    else if (act == Action::Right) { oskCol_ = (oskCol_ + 1) % 10; sfx_.play(Sfx::Sound::Tick); }
    else if (act == Action::Confirm) {
        char ch = kOskRows[oskRow_][oskCol_];
        if (ch == '<') { if (!query_.empty()) query_.pop_back(); refreshSearch(); sfx_.play(Sfx::Sound::Back); }
        else if (ch == '_') { query_.push_back(' '); refreshSearch(); sfx_.play(Sfx::Sound::Tick); }
        else if (ch == '!') { if (!searchResults_.empty()) { searchFocusList_ = true; sfx_.play(Sfx::Sound::Confirm); } }
        else { query_.push_back(ch); refreshSearch(); sfx_.play(Sfx::Sound::Tick); }
    } else if (act == Action::X) { query_.push_back(' '); refreshSearch(); sfx_.play(Sfx::Sound::Tick); }
    else if (act == Action::Y) { query_.clear(); refreshSearch(); sfx_.play(Sfx::Sound::Back); }
    else if (act == Action::Start || act == Action::R1) { if (!searchResults_.empty()) { searchFocusList_ = true; sfx_.play(Sfx::Sound::Confirm); } }
    else if (act == Action::Back) { focus_ = Focus::Rail; searchFade_.go(0.f, 14.f); sfx_.play(Sfx::Sound::Back); }
}

void ShellUI::setCursorAxes(float lx, float ly, float rx, float ry) {
    cursorLx_ = lx; cursorLy_ = ly;
    cursorRx_ = rx; cursorRy_ = ry;
}

void ShellUI::toggleCursorMode() {
    cursorMode_ = !cursorMode_;
    if (cursorMode_) {
        toastMsg_ = "Cursor ON — Joycon to move • [A] Click • [FN] Off";
        toastTimer_ = 2.4f;
        sfx_.play(Sfx::Sound::Confirm);
    } else {
        sfx_.play(Sfx::Sound::Back);
    }
}

bool ShellUI::isHoverInteractive(float x, float y) const {
    auto inR = [&](float rx, float ry, float rw, float rh) {
        return x >= rx && x <= rx + rw && y >= ry && y <= ry + rh;
    };
    if (focus_ == Focus::CrashLog) return true;
    if (focus_ == Focus::StartMenu) return inR(54.f, 480.f - 62.f - 276.f, 252.f, 276.f);
    if (focus_ == Focus::AzJump) return inR(64.f, 156.f, 512.f, 146.f);
    if (focus_ == Focus::Quick) return inR(640.f - 298.f, 34.f, 286.f, 386.f);
    if (focus_ == Focus::Search) return inR(52.f, 34.f, 536.f, 398.f);
    // Top bar interactive targets
    if (inR(50.f, 0.f, 75.f, 26.f) || inR(126.f, 0.f, 65.f, 26.f) || inR(470.f, 0.f, 170.f, 26.f)) return true;
    // Left Rail
    if (inR(kRailX, kRailY, kRailW, kRailH)) return true;
    // Hero card
    if (inR(kStageX, kStageY, kStageW, kHeroH)) return true;
    // Game strip
    if (inR(kStageX, kStripY, kStageW, kCardH)) return true;
    // Dock (Start + 5 icons)
    if (inR(54.f, 426.f, 532.f, 46.f)) return true;
    return false;
}

void ShellUI::clickAt(float x, float y) {
    clickRippleX_ = x;
    clickRippleY_ = y;
    clickRippleT_ = 0.28f;
    auto inR = [&](float rx, float ry, float rw, float rh) {
        return x >= rx && x <= rx + rw && y >= ry && y <= ry + rh;
    };

    if (focus_ == Focus::CrashLog) {
        focus_ = Focus::Quick;
        sfx_.play(Sfx::Sound::Back);
        return;
    }

    if (focus_ == Focus::StartMenu) {
        float mw = 252.f, mh = 276.f, mx = 54.f, my = 480.f - 62.f - mh;
        if (!inR(mx, my, mw, mh)) { focus_ = Focus::Rail; startSlide_.go(0.f, 16.f); sfx_.play(Sfx::Sound::Back); return; }
        int row = std::clamp(int((y - (my + 14.f)) / 31.f), 0, kStartCount - 1);
        startCursor_ = row;
        startCursorS_.go(float(row), 18.f);
        if (row == 0) launchRandomGame();
        else if (row == 1) openAzJump();
        else if (row == 2) { startSlide_.go(0.f, 18.f); focus_ = Focus::Search; searchFocusList_ = false; query_.clear(); refreshSearch(); searchFade_.go(1.f, 14.f); sfx_.play(Sfx::Sound::Confirm); }
        else if (row == 3) cycleTheme(1);
        else if (row == 4) { startSlide_.go(0.f, 18.f); focus_ = Focus::Quick; quickCursor_ = 0; quickCursorS_.set(0.f); quickSlide_.go(1.f, 14.f); sfx_.play(Sfx::Sound::Confirm); }
        else if (row == 5) { startSlide_.go(0.f, 18.f); jumpToExtras(); }
        else if (row == 6) { toastMsg_ = "Restarting... बस एक पल"; toastTimer_ = 3.f; sys_->reboot(); }
        else if (row == 7) { toastMsg_ = "Powering off... अलविदा!"; toastTimer_ = 3.f; sys_->powerOff(); }
        return;
    }

    if (focus_ == Focus::AzJump) {
        Rect box{64.f, 156.f, 512.f, 146.f};
        if (!inR(box.x, box.y, box.w, box.h)) {
            focus_ = (cat_ && !cat_->consoles.empty() && !cat_->consoles[railIdx_].games.empty()) ? Focus::Games : Focus::Rail;
            azFade_.go(0.f, 16.f); sfx_.play(Sfx::Sound::Back); return;
        }
        float x0 = box.x + 14.f, y0 = box.y + 42.f;
        for (int i = 0; i < kAzCount; ++i) {
            int r = i / 14, c = i % 14;
            if (inR(x0 + c * 35.f, y0 + r * 42.f, 31.f, 34.f)) {
                azCursor_ = i;
                int hit = findFirstAzMatch(kAzChars[i]);
                if (hit >= 0) {
                    auto& b = cat_->consoles[railIdx_];
                    b.cursor = gameIdx_ = hit;
                    heroFade_.set(0.35f); heroFade_.go(1.f, 12.f);
                    focus_ = Focus::Games;
                    azFade_.go(0.f, 16.f);
                    syncTargets();
                    sfx_.play(Sfx::Sound::Confirm);
                } else {
                    toastMsg_ = std::string("No games under '") + kAzChars[i] + "'";
                    toastTimer_ = 1.6f;
                    sfx_.play(Sfx::Sound::Back);
                }
                return;
            }
        }
        return;
    }

    if (focus_ == Focus::Quick) {
        float dw = 286.f, dh = 386.f, dx = 640.f - dw - 12.f, dy = 34.f;
        if (!inR(dx, dy, dw, dh)) { focus_ = Focus::Rail; quickSlide_.go(0.f, 14.f); sfx_.play(Sfx::Sound::Back); return; }
        float y0 = dy + 64.f;
        if (y < y0 || y >= y0 + kQuickCount * 28.f) return;
        int row = std::clamp(int((y - y0) / 28.f), 0, kQuickCount - 1);
        quickCursor_ = row;
        quickCursorS_.go(float(row), 16.f);
        if (row == 0 && x >= dx + 134.f && x <= dx + 232.f) {
            int target = std::clamp(int((x - (dx + 140.f)) * 100.f / 86.f), 0, 100);
            sys_->adjustVolume(target - sys_->status.volumePct);
            showHudPop("Volume", sys_->status.volumePct, Color::hex(0x38BDF8));
            sfx_.play(Sfx::Sound::Tick);
        } else if (row == 1 && x >= dx + 134.f && x <= dx + 232.f) {
            int target = std::clamp(int((x - (dx + 140.f)) * 100.f / 86.f), 0, 100);
            sys_->adjustBrightness(target - sys_->status.brightnessPct);
            showHudPop("Brightness", sys_->status.brightnessPct, Color::hex(0xFBBF24));
            sfx_.play(Sfx::Sound::Tick);
        } else if (row == 2) cycleTheme(1);
        else if (row == 3) { cat_->sfxEnabled = !cat_->sfxEnabled; sfx_.enabled = cat_->sfxEnabled; cat_->saveSettings(); if (sfx_.enabled) sfx_.play(Sfx::Sound::Confirm); }
        else if (row == 4) { cat_->hideDupes = !cat_->hideDupes; cat_->saveSettings(); cat_->reload(); syncTargets(); toastMsg_ = cat_->hideDupes ? "Duplicate regions hidden!" : "All regions shown"; toastTimer_ = 2.0f; sfx_.play(Sfx::Sound::Confirm); }
        else if (row == 5) { int moved = cat_->autoArrangeRoms(); cat_->reload(); syncTargets(); toastMsg_ = moved > 0 ? ("Sorted " + std::to_string(moved) + " new games और refreshed!") : "Library refreshed — सब sorted है!"; toastTimer_ = 2.4f; sfx_.play(Sfx::Sound::Confirm); }
        else if (row == 6) { sys_->freeMemory(); toastMsg_ = "RAM cleaned और cache free!"; toastTimer_ = 2.4f; sfx_.play(Sfx::Sound::Confirm); }
        else if (row == 7) { focus_ = Focus::CrashLog; sfx_.play(Sfx::Sound::Confirm); }
        else if (row == 8) { toastMsg_ = "Restarting... बस एक पल"; toastTimer_ = 3.f; sys_->reboot(); }
        else if (row == 9) { toastMsg_ = "Powering off... अलविदा!"; toastTimer_ = 3.f; sys_->powerOff(); }
        return;
    }

    if (focus_ == Focus::Search) {
        Rect box{52.f, 34.f, 536.f, 398.f};
        if (!inR(box.x, box.y, box.w, box.h)) { focus_ = Focus::Rail; searchFade_.go(0.f, 14.f); sfx_.play(Sfx::Sound::Back); return; }
        Rect list{box.x + 22, box.y + 88, box.w - 44, 142};
        if (inR(list.x, list.y, list.w, list.h) && !searchResults_.empty()) {
            int row = int((y - list.y) / 35.f + searchScrollS_.value);
            if (row >= 0 && row < int(searchResults_.size())) {
                searchCursor_ = row;
                startLaunch(searchResults_[row]);
                return;
            }
        }
        float kx0 = box.x + 22, ky0 = box.y + 242, kw = 45.f, kh = 31.f, kg = 4.5f;
        for (int r = 0; r < 4; ++r) {
            for (int c = 0; c < 10; ++c) {
                if (inR(kx0 + c * (kw + kg), ky0 + r * (kh + kg), kw, kh)) {
                    oskRow_ = r; oskCol_ = c;
                    searchFocusList_ = false;
                    toggleKeyboardKey(Action::Confirm);
                    return;
                }
            }
        }
        return;
    }

    // Top bar clicks
    if (y < 26.f) {
        if (inR(50.f, 0.f, 75.f, 26.f)) { focus_ = Focus::Rail; sfx_.play(Sfx::Sound::Confirm); }
        else if (inR(126.f, 0.f, 65.f, 26.f)) { focus_ = Focus::Search; searchFocusList_ = false; query_.clear(); refreshSearch(); searchFade_.go(1.f, 14.f); sfx_.play(Sfx::Sound::Confirm); }
        else if (inR(470.f, 0.f, 170.f, 26.f)) { focus_ = Focus::Quick; quickCursor_ = 0; quickCursorS_.set(0.f); quickSlide_.go(1.f, 14.f); sfx_.play(Sfx::Sound::Confirm); }
        return;
    }

    // Bottom Dock clicks
    float dw = 532.f, dh = 46.f, dx = (640.f - dw) * 0.5f, dy = 480.f - dh - 8.f;
    if (inR(dx, dy, dw, dh)) {
        if (inR(dx + 10.f, dy + 8.f, 76.f, 30.f)) { dockIdx_ = 0; openStartMenu(); return; }
        float ix0 = dx + 108.f;
        for (int i = 0; i < 5; ++i) {
            if (inR(ix0 + i * 34.f - 4.f, dy + 4.f, 34.f, 38.f)) {
                dockIdx_ = i + 1;
                if (i == 0) { if (cat_->consoles.size() > 2) { railIdx_ = 2; syncTargets(); } focus_ = Focus::Rail; sfx_.play(Sfx::Sound::Confirm); }
                else if (i == 1) { focus_ = Focus::Search; searchFocusList_ = false; query_.clear(); refreshSearch(); searchFade_.go(1.f, 14.f); sfx_.play(Sfx::Sound::Confirm); }
                else if (i == 2) { if (cat_->consoles.size() > 1) { railIdx_ = 1; syncTargets(); } focus_ = Focus::Rail; sfx_.play(Sfx::Sound::Confirm); }
                else if (i == 3) { int moved = cat_->autoArrangeRoms(); cat_->reload(); syncTargets(); toastMsg_ = moved > 0 ? ("Sorted " + std::to_string(moved) + " new games और refreshed!") : "Library synced — सब sorted है!"; toastTimer_ = 2.4f; sfx_.play(Sfx::Sound::Confirm); }
                else if (i == 4) { focus_ = Focus::Quick; quickCursor_ = 0; quickCursorS_.set(0.f); quickSlide_.go(1.f, 14.f); sfx_.play(Sfx::Sound::Confirm); }
                return;
            }
        }
        return;
    }

    if (!cat_ || cat_->consoles.empty()) return;

    // Left Rail clicks
    if (inR(kRailX, kRailY, kRailW, kRailH)) {
        int idx = int(std::floor((y - (kRailY + 10.f)) / kRailRowH + railScroll_.value));
        if (idx >= 0 && idx < int(cat_->consoles.size())) {
            bool same = (idx == railIdx_);
            railIdx_ = idx;
            heroFade_.set(0.35f); heroFade_.go(1.f, 11.f);
            syncTargets();
            focus_ = (same && !cat_->consoles[railIdx_].games.empty()) ? Focus::Games : Focus::Rail;
            sfx_.play(Sfx::Sound::Confirm);
        }
        return;
    }

    auto& b = cat_->consoles[railIdx_];
    // Hero card & PLAY button
    if (inR(kStageX, kStageY, kStageW, kHeroH) && !b.games.empty()) {
        startLaunch(b.games[gameIdx_]);
        return;
    }

    // Bottom Game Strip clicks
    if (inR(kStageX, kStripY, kStageW, kCardH) && !b.games.empty()) {
        int idx = int(std::floor((x - kStageX) / (kCardW + kCardGap) + stripScroll_.value));
        if (idx >= 0 && idx < int(b.games.size())) {
            bool same = (idx == gameIdx_ && focus_ == Focus::Games);
            b.cursor = gameIdx_ = idx;
            heroFade_.set(0.35f); heroFade_.go(1.f, 12.f);
            focus_ = Focus::Games;
            syncTargets();
            if (same) startLaunch(b.games[gameIdx_]);
            else sfx_.play(Sfx::Sound::Confirm);
        }
        return;
    }
}

void ShellUI::drawCursor() {
    Gfx& g = *gfx_;
    ThemeChrome th = chromeFor(g.theme());
    Color acc = dynAccent(th, ambientR_, ambientG_, ambientB_);
    if (clickRippleT_ > 0.f) {
        float p = 1.f - clickRippleT_ / 0.28f;
        float rad = 6.f + p * 22.f;
        g.roundBorder({clickRippleX_ - rad, clickRippleY_ - rad, rad * 2.f, rad * 2.f},
                      rad, 2.f, acc.withAlpha((1.f - p) * 0.9f));
    }
    // Compact floating pill hint while cursor mode is active
    std::string hint = "CURSOR [A] / [FN]";
    float hw = g.measure(FontRole::Tiny, hint) + 18.f;
    Rect hr{14.f, 32.f, hw, 20.f};
    if (cursorX_ < hw + 28.f && cursorY_ < 64.f) hr.y = 480.f - 82.f;
    g.roundRect(hr, 10.f, th.glassStrong.withAlpha(0.92f));
    g.roundBorder(hr, 10.f, 1.f, acc.withAlpha(0.85f));
    g.text(FontRole::Tiny, hint, hr.x + 10.f, hr.y + 5.f, th.text);

    g.pixelCursor(cursorX_, cursorY_, acc, cursorHover_);
}

void ShellUI::handleAction(Action act, bool repeat) {
    if (launching_) return;
    if (focus_ == Focus::Attract) {
        if (!repeat) wakeAttract();
        return;
    }
    idleTimer_ = 0.f;

    // FN toggles the joycon-controllable pointer cursor from ANY screen!
    if (act == Action::Fn && !repeat) {
        toggleCursorMode();
        return;
    }
    if (cursorMode_) {
        const float step = repeat ? 12.f : 16.f;
        if (act == Action::Up)    { cursorY_ = std::max(2.f, cursorY_ - step); return; }
        if (act == Action::Down)  { cursorY_ = std::min(476.f, cursorY_ + step); return; }
        if (act == Action::Left)  { cursorX_ = std::max(2.f, cursorX_ - step); return; }
        if (act == Action::Right) { cursorX_ = std::min(636.f, cursorX_ + step); return; }
        if (act == Action::Confirm && !repeat) { clickAt(cursorX_, cursorY_); return; }
        if (act == Action::Back && !repeat) { cursorMode_ = false; sfx_.play(Sfx::Sound::Back); return; }
        if (act == Action::DockLeft || act == Action::DockRight || act == Action::DockUp || act == Action::DockDown) return;
    }

    if (focus_ == Focus::CrashLog) {
        if (act == Action::Back || act == Action::Confirm || act == Action::Start) {
            focus_ = Focus::Quick;
            sfx_.play(Sfx::Sound::Back);
        }
        return;
    }

    if (focus_ == Focus::StartMenu) {
        switch (act) {
            case Action::Up:
                startCursor_ = (startCursor_ + kStartCount - 1) % kStartCount;
                startCursorS_.go(float(startCursor_), 18.f);
                sfx_.play(Sfx::Sound::Tick);
                break;
            case Action::Down:
                startCursor_ = (startCursor_ + 1) % kStartCount;
                startCursorS_.go(float(startCursor_), 18.f);
                sfx_.play(Sfx::Sound::Tick);
                break;
            case Action::Left:
                if (startCursor_ == 3) cycleTheme(-1);
                break;
            case Action::Right:
                if (startCursor_ == 3) cycleTheme(1);
                break;
            case Action::Confirm:
                if (repeat) break;
                if (startCursor_ == 0) launchRandomGame();
                else if (startCursor_ == 1) openAzJump();
                else if (startCursor_ == 2) {
                    startSlide_.go(0.f, 18.f);
                    focus_ = Focus::Search; searchFocusList_ = false; query_.clear(); refreshSearch(); searchFade_.go(1.f, 14.f);
                    sfx_.play(Sfx::Sound::Confirm);
                } else if (startCursor_ == 3) {
                    cycleTheme(1);
                } else if (startCursor_ == 4) {
                    startSlide_.go(0.f, 18.f);
                    focus_ = Focus::Quick; quickCursor_ = 0; quickCursorS_.set(0.f); quickSlide_.go(1.f, 14.f);
                    sfx_.play(Sfx::Sound::Confirm);
                } else if (startCursor_ == 5) {
                    startSlide_.go(0.f, 18.f);
                    jumpToExtras();
                } else if (startCursor_ == 6) {
                    toastMsg_ = "Restarting... बस एक पल"; toastTimer_ = 3.f; sys_->reboot();
                } else if (startCursor_ == 7) {
                    toastMsg_ = "Powering off... अलविदा!"; toastTimer_ = 3.f; sys_->powerOff();
                }
                break;
            case Action::Back:
            case Action::Start:
            case Action::Select:
                focus_ = Focus::Rail;
                startSlide_.go(0.f, 16.f);
                sfx_.play(Sfx::Sound::Back);
                break;
            default: break;
        }
        return;
    }

    if (focus_ == Focus::AzJump) {
        switch (act) {
            case Action::Left:  azCursor_ = (azCursor_ + kAzCount - 1) % kAzCount; sfx_.play(Sfx::Sound::Tick); break;
            case Action::Right: azCursor_ = (azCursor_ + 1) % kAzCount; sfx_.play(Sfx::Sound::Tick); break;
            case Action::Up:    azCursor_ = (azCursor_ >= 14) ? (azCursor_ - 14) : std::min(kAzCount - 1, azCursor_ + 14); sfx_.play(Sfx::Sound::Tick); break;
            case Action::Down:  azCursor_ = (azCursor_ + 14 < kAzCount) ? (azCursor_ + 14) : (azCursor_ % 14); sfx_.play(Sfx::Sound::Tick); break;
            case Action::L1:
            case Action::L2:    azCursor_ = (azCursor_ + kAzCount - 5) % kAzCount; sfx_.play(Sfx::Sound::Tick); break;
            case Action::R1:
            case Action::R2:    azCursor_ = (azCursor_ + 5) % kAzCount; sfx_.play(Sfx::Sound::Tick); break;
            case Action::Confirm: {
                if (repeat) break;
                int hit = findFirstAzMatch(kAzChars[azCursor_]);
                if (hit >= 0) {
                    auto& b = cat_->consoles[railIdx_];
                    b.cursor = gameIdx_ = hit;
                    heroFade_.set(0.35f); heroFade_.go(1.f, 12.f);
                    focus_ = Focus::Games;
                    azFade_.go(0.f, 16.f);
                    syncTargets();
                    sfx_.play(Sfx::Sound::Confirm);
                } else {
                    toastMsg_ = std::string("No games under '") + kAzChars[azCursor_] + "'";
                    toastTimer_ = 1.6f;
                    sfx_.play(Sfx::Sound::Back);
                }
                break;
            }
            case Action::Back:
            case Action::Start:
            case Action::Select:
                focus_ = Focus::Games;
                if (cat_ && !cat_->consoles.empty() && cat_->consoles[railIdx_].games.empty()) focus_ = Focus::Rail;
                azFade_.go(0.f, 16.f);
                sfx_.play(Sfx::Sound::Back);
                break;
            default: break;
        }
        return;
    }

    if (focus_ == Focus::Quick) {
        switch (act) {
            case Action::Up:
                quickCursor_ = std::max(0, quickCursor_ - 1);
                quickCursorS_.go(float(quickCursor_), 16.f);
                sfx_.play(Sfx::Sound::Tick);
                break;
            case Action::Down:
                quickCursor_ = std::min(kQuickCount - 1, quickCursor_ + 1);
                quickCursorS_.go(float(quickCursor_), 16.f);
                sfx_.play(Sfx::Sound::Tick);
                break;
            case Action::Left:
                if (quickCursor_ == 0) {
                    sys_->adjustVolume(-5);
                    showHudPop("Volume", sys_->status.volumePct, Color::hex(0x38BDF8));
                    sfx_.play(Sfx::Sound::Tick);
                } else if (quickCursor_ == 1) {
                    sys_->adjustBrightness(-10);
                    showHudPop("Brightness", sys_->status.brightnessPct, Color::hex(0xFBBF24));
                    sfx_.play(Sfx::Sound::Tick);
                } else if (quickCursor_ == 2) {
                    cycleTheme(-1);
                } else if (quickCursor_ == 3) {
                    cat_->sfxEnabled = !cat_->sfxEnabled;
                    sfx_.enabled = cat_->sfxEnabled;
                    cat_->saveSettings();
                    if (sfx_.enabled) sfx_.play(Sfx::Sound::Confirm);
                } else if (quickCursor_ == 4) {
                    cat_->hideDupes = !cat_->hideDupes;
                    cat_->saveSettings();
                    cat_->reload();
                    syncTargets();
                    toastMsg_ = cat_->hideDupes ? "Duplicate regions hidden!" : "All regions shown";
                    toastTimer_ = 2.0f;
                    sfx_.play(Sfx::Sound::Confirm);
                }
                break;
            case Action::Right:
                if (quickCursor_ == 0) {
                    sys_->adjustVolume(5);
                    showHudPop("Volume", sys_->status.volumePct, Color::hex(0x38BDF8));
                    sfx_.play(Sfx::Sound::Tick);
                } else if (quickCursor_ == 1) {
                    sys_->adjustBrightness(10);
                    showHudPop("Brightness", sys_->status.brightnessPct, Color::hex(0xFBBF24));
                    sfx_.play(Sfx::Sound::Tick);
                } else if (quickCursor_ == 2) {
                    cycleTheme(1);
                } else if (quickCursor_ == 3) {
                    cat_->sfxEnabled = !cat_->sfxEnabled;
                    sfx_.enabled = cat_->sfxEnabled;
                    cat_->saveSettings();
                    if (sfx_.enabled) sfx_.play(Sfx::Sound::Confirm);
                } else if (quickCursor_ == 4) {
                    cat_->hideDupes = !cat_->hideDupes;
                    cat_->saveSettings();
                    cat_->reload();
                    syncTargets();
                    toastMsg_ = cat_->hideDupes ? "Duplicate regions hidden!" : "All regions shown";
                    toastTimer_ = 2.0f;
                    sfx_.play(Sfx::Sound::Confirm);
                }
                break;
            case Action::Confirm:
                if (repeat) break;
                if (quickCursor_ == 2) {
                    cycleTheme(1);
                } else if (quickCursor_ == 3) {
                    cat_->sfxEnabled = !cat_->sfxEnabled;
                    sfx_.enabled = cat_->sfxEnabled;
                    cat_->saveSettings();
                    if (sfx_.enabled) sfx_.play(Sfx::Sound::Confirm);
                } else if (quickCursor_ == 4) {
                    cat_->hideDupes = !cat_->hideDupes;
                    cat_->saveSettings();
                    cat_->reload();
                    syncTargets();
                    toastMsg_ = cat_->hideDupes ? "Duplicate regions hidden!" : "All regions shown";
                    toastTimer_ = 2.0f;
                    sfx_.play(Sfx::Sound::Confirm);
                } else if (quickCursor_ == 5) {
                    int moved = cat_->autoArrangeRoms();
                    cat_->reload();
                    syncTargets();
                    toastMsg_ = moved > 0 ? ("Sorted " + std::to_string(moved) + " new games और refreshed!")
                                          : "Library refreshed — सब sorted है!";
                    toastTimer_ = 2.4f;
                    sfx_.play(Sfx::Sound::Confirm);
                } else if (quickCursor_ == 6) {
                    sys_->freeMemory();
                    toastMsg_ = "RAM cleaned और cache free!";
                    toastTimer_ = 2.4f;
                    sfx_.play(Sfx::Sound::Confirm);
                } else if (quickCursor_ == 7) {
                    focus_ = Focus::CrashLog;
                    sfx_.play(Sfx::Sound::Confirm);
                } else if (quickCursor_ == 8) {
                    toastMsg_ = "Restarting... बस एक पल"; toastTimer_ = 3.f; sys_->reboot();
                } else if (quickCursor_ == 9) {
                    toastMsg_ = "Powering off... अलविदा!"; toastTimer_ = 3.f; sys_->powerOff();
                }
                break;
            case Action::Back:
            case Action::Start:
            case Action::Select:
                focus_ = Focus::Rail;
                quickSlide_.go(0.f, 14.f);
                sfx_.play(Sfx::Sound::Back);
                break;
            default: break;
        }
        return;
    }

    if (focus_ == Focus::Search) {
        if (!searchFocusList_) { toggleKeyboardKey(act); return; }
        int n = int(searchResults_.size());
        switch (act) {
            case Action::Up:    searchCursor_ = std::max(0, searchCursor_ - 1); sfx_.play(Sfx::Sound::Tick); break;
            case Action::Down:  searchCursor_ = std::min(std::max(0, n - 1), searchCursor_ + 1); sfx_.play(Sfx::Sound::Tick); break;
            case Action::L1:    searchCursor_ = std::max(0, searchCursor_ - 5); sfx_.play(Sfx::Sound::Tick); break;
            case Action::R1:    searchCursor_ = std::min(std::max(0, n - 1), searchCursor_ + 5); sfx_.play(Sfx::Sound::Tick); break;
            case Action::Back:
            case Action::Start: searchFocusList_ = false; sfx_.play(Sfx::Sound::Back); break;
            case Action::Confirm: if (n > 0 && !repeat) startLaunch(searchResults_[searchCursor_]); break;
            case Action::Y:
                if (n > 0 && !repeat) {
                    cat_->toggleFavorite(cat_->games[searchResults_[searchCursor_]].id);
                    toastMsg_ = cat_->games[searchResults_[searchCursor_]].favorite ? "Favorite में added!" : "Favorite से removed";
                    toastTimer_ = 1.8f;
                    sfx_.play(Sfx::Sound::Fav);
                }
                break;
            default: break;
        }
        if (searchCursor_ < searchScroll_) searchScroll_ = searchCursor_;
        if (searchCursor_ >= searchScroll_ + 4) searchScroll_ = searchCursor_ - 3;
        searchCursorS_.go(float(searchCursor_), 16.f);
        searchScrollS_.go(float(searchScroll_), 13.f);
        return;
    }

    // Right Joystick directly enters & glides along the lower taskbar Dock from anywhere on Home!
    if (act == Action::DockLeft || act == Action::DockRight || act == Action::DockDown) {
        if (focus_ != Focus::Dock) {
            focus_ = Focus::Dock;
            dockGlow_.go(1.f, 16.f);
            if (act == Action::DockRight) dockIdx_ = std::min(kDockCount - 1, dockIdx_ + 1);
            else if (act == Action::DockLeft) dockIdx_ = std::max(0, dockIdx_ - 1);
        } else {
            if (act == Action::DockLeft) dockIdx_ = (dockIdx_ + kDockCount - 1) % kDockCount;
            else if (act == Action::DockRight) dockIdx_ = (dockIdx_ + 1) % kDockCount;
        }
        dockCursorS_.go(float(dockIdx_), 18.f);
        sfx_.play(Sfx::Sound::Tick);
        return;
    }
    if (act == Action::DockUp && focus_ == Focus::Dock) {
        focus_ = Focus::Rail;
        dockGlow_.go(0.f, 16.f);
        sfx_.play(Sfx::Sound::Back);
        return;
    }

    // SELECT toggles focus directly to/from the lower taskbar Dock!
    if (act == Action::Select && !repeat) {
        if (focus_ == Focus::Dock) {
            focus_ = Focus::Rail;
            dockGlow_.go(0.f, 16.f);
            sfx_.play(Sfx::Sound::Back);
        } else {
            focus_ = Focus::Dock;
            dockGlow_.go(1.f, 16.f);
            dockCursorS_.go(float(dockIdx_), 18.f);
            sfx_.play(Sfx::Sound::Confirm);
        }
        return;
    }

    if (focus_ == Focus::Dock) {
        switch (act) {
            case Action::Left:
                dockIdx_ = (dockIdx_ + kDockCount - 1) % kDockCount;
                dockCursorS_.go(float(dockIdx_), 18.f);
                sfx_.play(Sfx::Sound::Tick);
                break;
            case Action::Right:
                dockIdx_ = (dockIdx_ + 1) % kDockCount;
                dockCursorS_.go(float(dockIdx_), 18.f);
                sfx_.play(Sfx::Sound::Tick);
                break;
            case Action::Up:
            case Action::Back:
                focus_ = Focus::Rail;
                dockGlow_.go(0.f, 16.f);
                sfx_.play(Sfx::Sound::Back);
                break;
            case Action::Confirm:
                if (repeat) break;
                dockGlow_.go(0.f, 16.f);
                if (dockIdx_ == 0) {
                    openStartMenu();
                } else if (dockIdx_ == 5) {
                    focus_ = Focus::Quick; quickCursor_ = 0; quickCursorS_.set(0.f); quickSlide_.go(1.f, 14.f);
                    sfx_.play(Sfx::Sound::Confirm);
                } else if (dockIdx_ == 1) {
                    if (cat_->consoles.size() > 2) { railIdx_ = 2; syncTargets(); }
                    focus_ = Focus::Rail;
                    sfx_.play(Sfx::Sound::Confirm);
                } else if (dockIdx_ == 2) {
                    focus_ = Focus::Search; searchFocusList_ = false; query_.clear(); refreshSearch(); searchFade_.go(1.f, 14.f);
                    sfx_.play(Sfx::Sound::Confirm);
                } else if (dockIdx_ == 3) {
                    if (cat_->consoles.size() > 1) { railIdx_ = 1; syncTargets(); }
                    focus_ = Focus::Rail;
                    sfx_.play(Sfx::Sound::Confirm);
                } else if (dockIdx_ == 4) {
                    int moved = cat_->autoArrangeRoms();
                    cat_->reload();
                    syncTargets();
                    focus_ = Focus::Rail;
                    toastMsg_ = moved > 0 ? ("Sorted " + std::to_string(moved) + " new games और refreshed!")
                                          : "Library synced — सब sorted है!";
                    toastTimer_ = 2.4f;
                    sfx_.play(Sfx::Sound::Confirm);
                }
                break;
            default: break;
        }
        return;
    }

    if (act == Action::Start && !repeat) {
        focus_ = Focus::Quick;
        quickCursor_ = 0;
        quickCursorS_.set(0.f);
        quickSlide_.go(1.f, 14.f);
        sfx_.play(Sfx::Sound::Confirm);
        return;
    }
    if (act == Action::X && !repeat) {
        focus_ = Focus::Search;
        searchFocusList_ = false;
        query_.clear();
        refreshSearch();
        searchFade_.go(1.f, 14.f);
        sfx_.play(Sfx::Sound::Confirm);
        return;
    }
    if ((act == Action::L2 || act == Action::R2) && !repeat) {
        openAzJump();
        return;
    }

    if (!cat_ || cat_->consoles.empty()) return;
    auto& b = cat_->consoles[railIdx_];
    int gn = int(b.games.size());

    if (focus_ == Focus::Rail) {
        switch (act) {
            case Action::Up:
                if (railIdx_ > 0) { --railIdx_; heroFade_.set(repeat ? std::min(heroFade_.value, 0.72f) : 0.35f); heroFade_.go(1.f, 11.f); syncTargets(); sfx_.play(Sfx::Sound::Tick); }
                break;
            case Action::Down:
                if (railIdx_ + 1 < int(cat_->consoles.size())) { ++railIdx_; heroFade_.set(repeat ? std::min(heroFade_.value, 0.72f) : 0.35f); heroFade_.go(1.f, 11.f); syncTargets(); sfx_.play(Sfx::Sound::Tick); }
                break;
            case Action::Right:
            case Action::Confirm:
                if (gn > 0 && !repeat) { focus_ = Focus::Games; sfx_.play(Sfx::Sound::Confirm); }
                else if (gn == 0 && !repeat) { toastMsg_ = "Empty — drag ROMs into " + b.dirHint; toastTimer_ = 2.2f; sfx_.play(Sfx::Sound::Back); }
                break;
            case Action::L1: railIdx_ = std::max(0, railIdx_ - 4); heroFade_.set(repeat ? std::min(heroFade_.value, 0.72f) : 0.35f); heroFade_.go(1.f, 11.f); syncTargets(); sfx_.play(Sfx::Sound::Tick); break;
            case Action::R1: railIdx_ = std::min(int(cat_->consoles.size()) - 1, railIdx_ + 4); heroFade_.set(repeat ? std::min(heroFade_.value, 0.72f) : 0.35f); heroFade_.go(1.f, 11.f); syncTargets(); sfx_.play(Sfx::Sound::Tick); break;
            default: break;
        }
        return;
    }

    switch (act) {
        case Action::Left:
            if (gameIdx_ > 0) { b.cursor = --gameIdx_; heroFade_.set(repeat ? std::min(heroFade_.value, 0.72f) : 0.35f); heroFade_.go(1.f, 12.f); syncTargets(); sfx_.play(Sfx::Sound::Tick); }
            else { focus_ = Focus::Rail; sfx_.play(Sfx::Sound::Back); }
            break;
        case Action::Right:
            if (gameIdx_ + 1 < gn) { b.cursor = ++gameIdx_; heroFade_.set(repeat ? std::min(heroFade_.value, 0.72f) : 0.35f); heroFade_.go(1.f, 12.f); syncTargets(); sfx_.play(Sfx::Sound::Tick); }
            break;
        case Action::Up:
            if (railIdx_ > 0) { --railIdx_; heroFade_.set(repeat ? std::min(heroFade_.value, 0.72f) : 0.35f); heroFade_.go(1.f, 11.f); syncTargets(); sfx_.play(Sfx::Sound::Tick); }
            break;
        case Action::Down:
            if (railIdx_ + 1 < int(cat_->consoles.size())) { ++railIdx_; heroFade_.set(repeat ? std::min(heroFade_.value, 0.72f) : 0.35f); heroFade_.go(1.f, 11.f); syncTargets(); sfx_.play(Sfx::Sound::Tick); }
            break;
        case Action::L1:
            if (gn > 0) { b.cursor = gameIdx_ = std::max(0, gameIdx_ - 4); heroFade_.set(repeat ? std::min(heroFade_.value, 0.72f) : 0.35f); heroFade_.go(1.f, 11.f); syncTargets(); sfx_.play(Sfx::Sound::Tick); }
            break;
        case Action::R1:
            if (gn > 0) { b.cursor = gameIdx_ = std::min(gn - 1, gameIdx_ + 4); heroFade_.set(repeat ? std::min(heroFade_.value, 0.72f) : 0.35f); heroFade_.go(1.f, 11.f); syncTargets(); sfx_.play(Sfx::Sound::Tick); }
            break;
        case Action::Back: focus_ = Focus::Rail; sfx_.play(Sfx::Sound::Back); break;
        case Action::Confirm: if (gn > 0 && !repeat) startLaunch(b.games[gameIdx_]); break;
        case Action::Y:
            if (gn > 0 && !repeat) {
                auto& g = cat_->games[b.games[gameIdx_]];
                cat_->toggleFavorite(g.id);
                toastMsg_ = g.favorite ? "Favorite में added!" : "Favorite से removed";
                toastTimer_ = 1.8f;
                sfx_.play(Sfx::Sound::Fav);
                syncTargets();
            }
            break;
        default: break;
    }
}

void ShellUI::update(float dt) {
    uiTime_ += dt;
    railScroll_.step(dt);
    railPill_.step(dt);
    stripScroll_.step(dt);
    heroFade_.step(dt);
    artCrossfade_.step(dt);
    searchFade_.step(dt);
    quickSlide_.step(dt);
    startSlide_.step(dt);
    startCursorS_.step(dt);
    azFade_.step(dt);
    attractFade_.step(dt);
    attractArtFade_.step(dt);
    launchFade_.step(dt);
    searchCursorS_.step(dt);
    searchScrollS_.step(dt);
    quickCursorS_.step(dt);
    dockCursorS_.step(dt);
    dockGlow_.step(dt);

    float k = 1.f - std::exp(-7.f * std::clamp(dt, 0.f, 0.033f));
    ambientR_ += (float((ambientColor_ >> 16) & 0xff) - ambientR_) * k;
    ambientG_ += (float((ambientColor_ >> 8) & 0xff) - ambientG_) * k;
    ambientB_ += (float(ambientColor_ & 0xff) - ambientB_) * k;

    if (toastTimer_ > 0.f) { toastTimer_ -= dt; toastFade_.go(1.f, 14.f); }
    else toastFade_.go(0.f, 10.f);
    toastFade_.step(dt);

    if (hudPopTimer_ > 0.f) { hudPopTimer_ -= dt; hudPopFade_.go(1.f, 16.f); }
    else hudPopFade_.go(0.f, 10.f);
    hudPopFade_.step(dt);

    if (crashBannerTimer_ > 0.f && focus_ != Focus::Launching) {
        crashBannerTimer_ -= dt;
        crashBannerFade_.go(crashBannerTimer_ > 0.f ? 1.f : 0.f, 10.f);
        if (crashBannerTimer_ <= 0.f && sys_) {
            crashBannerTimer_ = 0.f;
            sys_->dismissCrashNotice();
        }
    } else {
        crashBannerFade_.go(0.f, 10.f);
    }
    crashBannerFade_.step(dt);

    // Smooth 360-deg analog joycon movement in FN Cursor Mode (either stick moves the pointer!)
    if (cursorMode_ && !launching_) {
        float vx = (std::fabs(cursorLx_) >= std::fabs(cursorRx_)) ? cursorLx_ : cursorRx_;
        float vy = (std::fabs(cursorLy_) >= std::fabs(cursorRy_)) ? cursorLy_ : cursorRy_;
        auto dz = [](float v) -> float {
            float a = std::fabs(v);
            if (a < 0.14f) return 0.f;
            float n = (a - 0.14f) / 0.86f;
            return (v < 0.f ? -1.f : 1.f) * std::pow(std::min(1.f, n), 1.35f);
        };
        vx = dz(vx); vy = dz(vy);
        if (vx != 0.f || vy != 0.f) {
            idleTimer_ = 0.f;
            cursorX_ = std::clamp(cursorX_ + vx * 320.f * dt, 2.f, 636.f);
            cursorY_ = std::clamp(cursorY_ + vy * 320.f * dt, 2.f, 476.f);
        }
        cursorHover_ = isHoverInteractive(cursorX_, cursorY_);
    }
    if (clickRippleT_ > 0.f) clickRippleT_ = std::max(0.f, clickRippleT_ - dt);

    // Idle Arcade Attract Mode trigger & rotation
    if (!launching_ && (focus_ == Focus::Rail || focus_ == Focus::Games || focus_ == Focus::Dock)) {
        idleTimer_ += dt;
        if (idleTimer_ >= kAttractIdleSec) enterAttract();
    } else if (focus_ == Focus::Attract && cat_ && !cat_->games.empty()) {
        attractTimer_ += dt;
        if (attractTimer_ >= kAttractCycleSec) {
            attractTimer_ = 0.f;
            std::vector<int> pool;
            for (size_t i = 0; i < cat_->games.size(); ++i) {
                if (!cat_->games[i].terminal && !cat_->games[i].artPath.empty()) pool.push_back(int(i));
            }
            if (!pool.empty()) {
                prevAttractGame_ = attractGame_;
                attractGame_ = pool[nextRand(int(pool.size()))];
                attractArtFade_.set(0.f);
                attractArtFade_.go(1.f, 6.f);
            }
        }
    }

    if (sys_ && cat_) {
        bool usbNow = sys_->status.usbConnected;
        if (usbNow && !usbWas_) {
            toastMsg_ = "USB connected — drag ROMs into HOME/roms!";
            toastTimer_ = 2.6f;
        } else if (!usbNow && usbWas_) {
            int moved = cat_->autoArrangeRoms();
            cat_->reload();
            syncTargets();
            toastMsg_ = moved > 0 ? ("USB synced और sorted " + std::to_string(moved) + " new games!")
                                  : "USB disconnected और library refreshed";
            toastTimer_ = 2.8f;
        }
        usbWas_ = usbNow;
    }

    if (launching_) {
        launchTimer_ += dt;
        if (launchTimer_ > 0.42f && launchGame_ >= 0) {
            int gi = launchGame_;
            launchGame_ = -1;
            // Release ALSA audio stream BEFORE handing control to RetroArch/ECWolf/DraStic!
            sfx_.close();
            std::string launchErr;
            if (!sys_->launchGame(cat_->games[gi], &launchErr)) {
                launching_ = false;
                searchFade_.set(0.f);
                searchFocusList_ = false;
                quickSlide_.set(0.f);
                startSlide_.set(0.f);
                azFade_.set(0.f);
                dockGlow_.set(0.f);
                bool hasGames = cat_ && !cat_->consoles.empty() && railIdx_ >= 0 &&
                                railIdx_ < int(cat_->consoles.size()) && !cat_->consoles[railIdx_].games.empty();
                focus_ = hasGames ? Focus::Games : Focus::Rail;
                launchFade_.go(0.f, 12.f);
                toastMsg_ = launchErr.empty() ? "Launch failed — check START log" : launchErr;
                toastTimer_ = 3.6f;
            }
        }
        if (launchTimer_ > 3.0f) {
            launching_ = false;
            searchFade_.set(0.f);
            searchFocusList_ = false;
            quickSlide_.set(0.f);
            startSlide_.set(0.f);
            azFade_.set(0.f);
            dockGlow_.set(0.f);
            bool hasGames = cat_ && !cat_->consoles.empty() && railIdx_ >= 0 &&
                            railIdx_ < int(cat_->consoles.size()) && !cat_->consoles[railIdx_].games.empty();
            focus_ = hasGames ? Focus::Games : Focus::Rail;
            launchFade_.go(0.f, 12.f);
            if (sys_) {
                sys_->loadCrashInfo();
                if (sys_->status.hasCrashNotice) {
                    crashBannerText_ = sys_->status.lastCrashSummary;
                    crashBannerTimer_ = 6.5f;
                    crashBannerFade_.go(1.f, 12.f);
                }
            }
            toastMsg_ = "Game launch failed या crashed — check START log";
            toastTimer_ = 3.4f;
        }
    }
}

void ShellUI::draw(float dt) {
    Gfx& g = *gfx_;
    ThemeChrome th = chromeFor(g.theme());
    Color acc = dynAccent(th, ambientR_, ambientG_, ambientB_);

    g.drawWallpaper(acc);
    g.drawParticles(uiTime_, acc, 0.92f);

    drawTopBar();
    drawRail(dt);
    drawHeroAndStrip(dt);
    drawBottomBar();

    if (crashBannerFade_.value > 0.02f && focus_ != Focus::Launching && !crashBannerText_.empty()) drawCrashBanner();
    if (startSlide_.value > 0.01f) drawStartMenu();
    if (azFade_.value > 0.01f) drawAzOverlay();
    if (searchFade_.value > 0.01f) drawSearchOverlay(dt);
    if (quickSlide_.value > 0.01f) drawQuickDrawer(dt);
    if (focus_ == Focus::CrashLog) drawCrashLogOverlay();

    if (hudPopFade_.value > 0.02f && !hudPopText_.empty()) drawHudPop();

    if (toastFade_.value > 0.02f && !toastMsg_.empty()) {
        float tf = toastFade_.value;
        float tw = std::min(460.f, g.measure(FontRole::SmallBold, toastMsg_) + 34.f);
        Rect tr{(g.W - tw) * 0.5f, 34.f - 8.f * (1.f - tf), tw, 28.f};
        g.roundRect(tr, 12.f, th.glassStrong.withAlpha(tf));
        g.roundBorder(tr, 12.f, 1.2f, acc.withAlpha(0.82f * tf));
        g.text(FontRole::SmallBold, toastMsg_, tr.x + tr.w * 0.5f, tr.y + 7.f, th.text.withAlpha(tf), tr.w - 16.f, 1);
    }

    if (attractFade_.value > 0.01f) drawAttractOverlay();
    if (launchFade_.value > 0.01f) drawLaunchSplash();
    if (cursorMode_ && !launching_ && focus_ != Focus::Attract) drawCursor();
}

void ShellUI::drawTopBar() {
    Gfx& g = *gfx_;
    ThemeChrome th = chromeFor(g.theme());
    const auto& st = sys_->status;
    Color acc = dynAccent(th, ambientR_, ambientG_, ambientB_);
    g.fillRect({0, 0, float(g.W), 26.f}, th.glassBar);
    g.fillRect({0, 26.f, float(g.W), 1.f}, Color::lerp(th.border, acc, 0.72f));

    g.pixelBanana(12.f, 5.f, 16.f);
    g.text(FontRole::SmallBold, ":)", 33, 7, th.text);
    g.text(FontRole::Small, "Consoles", 58, 7, th.sub);
    g.text(FontRole::Small, "Search", 132, 7, th.dim);

    float nw = g.measure(FontRole::SmallBold, "ry@n ");
    float hw = g.measure(FontRole::SmallBold, "<3");
    float cx = (g.W - (nw + hw)) * 0.5f;
    g.text(FontRole::SmallBold, "ry@n ", cx, 7, th.text);
    g.text(FontRole::SmallBold, "<3", cx + nw, 7,
           g.theme() == Theme::GameBoy ? Color::hex(0xE6F882) :
           g.theme() == Theme::Pokemon ? Color::hex(0xFACC15) :
                                         Color::hex(0xFF7B93));
    if (g.theme() == Theme::Pokemon) {
        g.pokeBall(cx - 11.f, 13.f, 6.f, 1.f);
        g.pokeBall(cx + nw + hw + 11.f, 13.f, 6.f, 1.f);
    }

    g.text(FontRole::SmallBold, st.clockStr, float(g.W) - 12.f, 7, th.text, 0, 2);
    g.text(FontRole::Small, std::to_string(st.batteryPct) + "%", float(g.W) - 62.f, 7, th.sub, 0, 2);

    // Crisp pixel battery bar + tiny positive nub + charging lightning bolt
    Color batCol = st.charging ? th.gold : (st.batteryPct <= 15 ? th.red : th.green);
    float bx = float(g.W) - 114.f, by = 8.f;
    g.fillRect({bx, by, 16.f, 10.f}, th.border.withAlpha(0.55f));
    g.fillRect({bx + 1.f, by + 1.f, 14.f, 8.f}, th.cardDark);
    g.fillRect({bx + 16.f, by + 3.f, 2.f, 4.f}, th.border.withAlpha(0.75f));
    int segs = std::clamp((st.batteryPct + 12) / 25, 1, 4);
    for (int s = 0; s < segs; ++s) {
        g.fillRect({bx + 2.f + s * 3.f, by + 2.f, 2.f, 6.f}, batCol);
    }
    if (st.charging) {
        // Tiny crisp pixel bolt above center of battery
        g.fillRect({bx + 7.f, by + 1.f, 2.f, 3.f}, th.text);
        g.fillRect({bx + 6.f, by + 4.f, 4.f, 2.f}, th.text);
        g.fillRect({bx + 7.f, by + 6.f, 2.f, 3.f}, th.text);
    }

    g.text(FontRole::Small, std::to_string(st.memAvailMb) + "M", float(g.W) - 124.f, 7, th.dim, 0, 2);
    g.roundRect({float(g.W) - 170.f, 10, 6, 6}, 3.f, st.memAvailMb < 90 ? th.gold : th.green);
    if (st.usbConnected) {
        g.text(FontRole::Tiny, "USB", float(g.W) - 184.f, 8, acc, 0, 2);
    }
}

void ShellUI::drawRail(float) {
    Gfx& g = *gfx_;
    ThemeChrome th = chromeFor(g.theme());
    Rect panel{kRailX, kRailY, kRailW, kRailH};
    Color acc = dynAccent(th, ambientR_, ambientG_, ambientB_);
    bool rf = (focus_ == Focus::Rail);
    g.roundRect({panel.x, panel.y + 4, panel.w, panel.h}, 16.f, Color::hex(0x000A10, 75));
    g.roundRect(panel, 16.f, th.glass);
    g.roundBorder(panel, 16.f, rf ? 1.6f : 1.f,
                  rf ? acc.withAlpha(0.95f) : Color::lerp(th.border, acc.withAlpha(0.55f), 0.55f));
    g.fillRect({panel.x + 18, panel.y + 1, panel.w - 36, 1}, Color::lerp(th.spec, acc.withAlpha(0.75f), 0.5f));

    if (!cat_ || cat_->consoles.empty()) return;
    g.pushClip({panel.x + 4, panel.y + 8, panel.w - 8, panel.h - 16});

    float baseY = panel.y + 10.f;
    float sc = railScroll_.value;

    float py = baseY + (railPill_.value - sc) * kRailRowH;
    Rect pill{panel.x + 8, py + 1, panel.w - 16, 32};
    g.roundGradH(pill, 10.f, th.pillL.withAlpha(rf ? 0.94f : 0.62f), acc.withAlpha(rf ? 0.86f : 0.48f));
    g.roundBorder(pill, 10.f, 1.f, Color::lerp(th.text, acc, 0.35f).withAlpha(rf ? 0.85f : 0.45f));

    int first = std::max(0, int(std::floor(sc)) - 1);
    int last = std::min(int(cat_->consoles.size()) - 1, int(std::ceil(sc)) + 11);
    for (int i = first; i <= last; ++i) {
        const auto& b = cat_->consoles[i];
        float ry = baseY + (i - sc) * kRailRowH;
        bool sel = (i == railIdx_);
        g.pixelIcon(consoleIconFile(b.fullName), {panel.x + 15, ry + 5, 24, 24}, sel ? 1.f : 0.92f);
        g.text(sel ? FontRole::SmallBold : FontRole::Small, b.name, panel.x + 45, ry + 11,
               sel ? th.text : th.sub, 68);
        if (!b.games.empty()) {
            g.text(FontRole::Tiny, std::to_string(b.games.size()), panel.x + panel.w - 14, ry + 13,
                   sel ? Color::hex(0xFFF3B0) : th.dim, 0, 2);
        }
    }
    g.popClip();
}

void ShellUI::drawHeroAndStrip(float) {
    Gfx& g = *gfx_;
    ThemeChrome th = chromeFor(g.theme());
    if (!cat_ || cat_->consoles.empty()) return;
    const auto& b = cat_->consoles[railIdx_];
    Color acc = Color::lerp(Color::hex(b.accent), th.accentBias, th.accentMix);
    Color dAcc = dynAccent(th, ambientR_, ambientG_, ambientB_);
    Rect hero{kStageX, kStageY, kStageW, kHeroH};

    // Soft ambient accent halo behind the hero cover card
    g.glow(hero.x + hero.w * 0.5f, hero.y + hero.h * 0.5f, hero.w * 0.56f, hero.h * 0.62f, dAcc.withAlpha(0.24f));
    g.roundRect({hero.x, hero.y + 5, hero.w, hero.h}, 16.f, Color::hex(0x000A10, 95));
    g.roundRect(hero, 16.f, th.glass);

    if (b.games.empty()) {
        g.glow(hero.x + hero.w * 0.5f, hero.y + 108.f, 120.f, 75.f, acc.withAlpha(0.28f));
        g.pixelIcon(consoleIconFile(b.fullName), {hero.x + hero.w * 0.5f - 24.f, hero.y + 56.f, 48.f, 48.f});
        g.text(FontRole::Hero, b.fullName, hero.x + hero.w * 0.5f, hero.y + 118.f, th.text, hero.w - 40.f, 1);
        g.text(FontRole::Small, "अभी कोई game नहीं — drag ROMs या USB sync!",
               hero.x + hero.w * 0.5f, hero.y + 152.f, th.sub, hero.w - 40.f, 1);
        g.roundRect({hero.x + hero.w * 0.5f - 110.f, hero.y + 180.f, 220.f, 30.f}, 10.f, th.cardDark);
        g.roundBorder({hero.x + hero.w * 0.5f - 110.f, hero.y + 180.f, 220.f, 30.f}, 10.f, 1.f, acc.withAlpha(0.65f));
        g.text(FontRole::SmallBold, b.dirHint, hero.x + hero.w * 0.5f, hero.y + 188.f, acc, 200.f, 1);

        for (int i = 0; i < 4; ++i) {
            Rect c{kStageX + i * (kCardW + kCardGap), kStripY, kCardW, kCardH};
            g.roundRect(c, 14.f, th.glass.withAlpha(0.65f));
            g.roundBorder(c, 14.f, 1.f, th.border.withAlpha(0.55f));
        }
    } else {
        const Game& gm = cat_->games[b.games[gameIdx_]];
        float hf = heroFade_.value;
        float cf = artCrossfade_.value;
        // Interior strictly BELOW the 26px titlebar so ZERO pixels of art are ever hidden!
        Rect heroBody{hero.x, hero.y + kTitleBarH, hero.w, hero.h - kTitleBarH};
        Rect artBox{hero.x + 12.f, hero.y + kTitleBarH + 8.f, 186.f, hero.h - kTitleBarH - 16.f};

        // Soft faded ambient backdrop of active cover across the entire hero interior
        if (cf < 0.99f && !prevArtPath_.empty()) {
            const ArtTex* prevArt = g.getArt(prevArtPath_, false);
            if (prevArt && prevArt->tex) {
                g.imageRounded(prevArt->tex, heroBody, 16.f, prevArt->ready * (1.f - cf) * 0.24f, prevArt->w, prevArt->h);
            }
        }
        const ArtTex* art = g.getArt(gm.artPath, true);
        if (art && art->tex) {
            g.imageRounded(art->tex, heroBody, 16.f, art->ready * cf * 0.24f, art->w, art->h);
        }
        g.roundGradH(heroBody, 16.f, th.scrim.withAlpha(0.62f), th.scrim.withAlpha(0.86f), false, true);

        // Full, UNCROPPED showcase cover art on the left (100% of every logo, border, and rating visible!)
        g.roundRect({artBox.x + 2.f, artBox.y + 3.f, artBox.w, artBox.h}, 10.f, Color::hex(0x00060C, 120));
        g.roundRect(artBox, 10.f, th.cardDark.withAlpha(0.75f));
        if (cf < 0.99f && !prevArtPath_.empty()) {
            const ArtTex* prevArt = g.getArt(prevArtPath_, false);
            if (prevArt && prevArt->tex) {
                g.imageContainRounded(prevArt->tex, artBox, 10.f, prevArt->ready * (1.f - cf), prevArt->w, prevArt->h, 3.f, false);
            }
        }
        if (art && art->tex) {
            g.imageContainRounded(art->tex, artBox, 10.f, art->ready * cf, art->w, art->h, 3.f, false);
        } else {
            g.roundGradV(artBox, 10.f, acc.withAlpha(0.38f), th.cardDark);
            g.pixelIcon(consoleIconFile(gm.console), {artBox.x + artBox.w * 0.5f - 32.f, artBox.y + artBox.h * 0.5f - 32.f, 64.f, 64.f}, 0.95f);
        }
        g.roundBorder(artBox, 10.f, 1.2f, acc.withAlpha(0.72f));

        // Clean Right Info Column (ZERO text overlapping cover art!)
        float ix = artBox.x + artBox.w + 14.f;
        float iw = (hero.x + hero.w) - ix - 14.f;
        float by = hero.y + kTitleBarH + 16.f;

        float bw = g.measure(FontRole::Tiny, gm.tag) + 18.f;
        g.roundRect({ix, by, bw, 18.f}, 9.f, acc);
        g.text(FontRole::Tiny, gm.tag, ix + bw * 0.5f, by + 4.f, Color::hex(0x0A141A), 0, 1);
        float pillX = ix + bw + 6.f;
        if (gm.favorite) {
            g.roundRect({pillX, by, 38.f, 18.f}, 9.f, th.gold.withAlpha(0.28f));
            g.roundBorder({pillX, by, 38.f, 18.f}, 9.f, 1.f, th.gold.withAlpha(0.85f));
            g.text(FontRole::Tiny, "FAV", pillX + 19.f, by + 4.f, th.gold, 0, 1);
            pillX += 44.f;
        }
        if (gm.launches > 0) {
            std::string pt = formatDuration(gm.totalSecs);
            float pw = g.measure(FontRole::Tiny, pt) + 16.f;
            if (pillX + pw <= ix + iw) {
                g.roundRect({pillX, by, pw, 18.f}, 9.f, th.glassStrong.withAlpha(0.9f));
                g.roundBorder({pillX, by, pw, 18.f}, 9.f, 1.f, th.border.withAlpha(0.85f));
                g.text(FontRole::Tiny, pt, pillX + pw * 0.5f, by + 4.f, th.sub, 0, 1);
            }
        }

        // Smart 2-line title wrap inside right column
        float ty = by + 30.f + (1.f - hf) * 5.f;
        if (g.measure(FontRole::Title, gm.title) <= iw) {
            g.text(FontRole::Title, gm.title, ix, ty, th.text.withAlpha(hf), iw);
        } else {
            size_t cut = gm.title.size();
            while (cut > 4 && g.measure(FontRole::Title, gm.title.substr(0, cut)) > iw) --cut;
            size_t sp = gm.title.rfind(' ', cut);
            if (sp != std::string::npos && sp >= 3) cut = sp;
            std::string l1 = gm.title.substr(0, cut);
            std::string l2 = trimStr(gm.title.substr(cut));
            g.text(FontRole::Title, l1, ix, ty, th.text.withAlpha(hf), iw);
            g.text(FontRole::Title, l2, ix, ty + 20.f, th.text.withAlpha(hf), iw);
        }

        std::string meta = gm.launches > 0
                               ? ("Played " + formatAgo(gm.lastPlayed, time(nullptr)) + " • " + std::to_string(gm.launches) + " runs")
                               : "Ready to play लेकिन new!";
        g.text(FontRole::Small, meta, ix, hero.y + hero.h - 86.f, th.sub.withAlpha(hf), iw);
        g.text(FontRole::Tiny, "[L2/R2] A-Z  •  [Y] Fav  •  [FN] Cursor", ix, hero.y + hero.h - 68.f, th.dim.withAlpha(hf), iw);

        Rect play{ix, hero.y + hero.h - 50.f, std::min(138.f, iw), 34.f};
        Color playL = (g.theme() == Theme::Pokemon) ? Color::hex(0xEF4444) : th.gold;
        Color playR = (g.theme() == Theme::GameBoy) ? Color::hex(0x9BBC0F) :
                      (g.theme() == Theme::Vapor)   ? Color::hex(0xF472B6) :
                      (g.theme() == Theme::Pokemon) ? Color::hex(0xFACC15) :
                                                      Color::hex(0xF97316);
        g.roundGradH(play, 17.f, playL, playR);
        g.roundBorder(play, 17.f, 1.2f, Color::hex(0xFFFFFF, 190));
        if (g.theme() == Theme::Pokemon) {
            g.pokeBall(play.x + 22.f, play.y + play.h * 0.5f, 9.f, 1.f);
            g.text(FontRole::BodyBold, "PLAY", play.x + play.w * 0.5f + 10.f, play.y + 9.f, Color::hex(0x0A141A), 0, 1);
        } else {
            g.text(FontRole::BodyBold, "PLAY", play.x + play.w * 0.5f, play.y + 9.f, Color::hex(0x0A141A), 0, 1);
        }

        // Bottom strip: FULL uncropped cover art inside nearly square 98x100 frame + crisp title bar below!
        g.pushClip({kStageX - 6, kStripY - 8, kStageW + 12, kCardH + 18});
        float sc = stripScroll_.value;
        int first = std::max(0, int(std::floor(sc)) - 1);
        int last = std::min(int(b.games.size()) - 1, int(std::ceil(sc)) + 5);
        for (int i = first; i <= last; ++i) {
            const Game& cg = cat_->games[b.games[i]];
            bool sel = (i == gameIdx_ && focus_ == Focus::Games);
            float pop = sel ? 6.f : 0.f;
            float x = kStageX + (i - sc) * (kCardW + kCardGap);
            Rect cr{x - pop * 0.5f, kStripY - pop * 0.5f, kCardW + pop, kCardH + pop};
            Rect imgBox{cr.x + 4.f, cr.y + 4.f, cr.w - 8.f, cr.h - 28.f};
            g.roundRect(cr, 14.f, th.glassStrong);
            const ArtTex* ca = g.getArt(cg.artPath);
            if (ca && ca->tex) {
                g.imageRounded(ca->tex, cr, 14.f, ca->ready * 0.20f, ca->w, ca->h);
                g.imageContainRounded(ca->tex, imgBox, 9.f, ca->ready, ca->w, ca->h, 1.f, false);
            } else {
                Color cAcc = Color::lerp(Color::hex(cg.accent), th.accentBias, th.accentMix);
                g.roundGradV(cr, 14.f, cAcc.withAlpha(0.75f), th.cardDark);
                g.pixelIcon(consoleIconFile(cg.console), {cr.x + cr.w * 0.5f - 20.f, cr.y + 26.f, 40.f, 40.f});
            }
            g.roundRect({cr.x, cr.y + cr.h - 23.f, cr.w, 23.f}, 14.f, th.scrim.withAlpha(0.92f), false, true);
            g.text(FontRole::Tiny, cg.title, cr.x + cr.w * 0.5f, cr.y + cr.h - 17.f, sel ? th.text : th.sub, cr.w - 12.f, 1);
            g.roundBorder(cr, 14.f, sel ? 2.f : 1.f,
                          sel ? Color::lerp(dAcc, th.text, 0.12f)
                              : Color::lerp(th.border, acc.withAlpha(0.45f), 0.38f));
            if (i + 1 < int(b.games.size())) g.prefetchArt(cat_->games[b.games[i + 1]].artPath);
        }
        g.popClip();
    }

    // Smooth top-rounded glass titlebar hugging hero top curve seamlessly!
    g.roundGradH({hero.x, hero.y, hero.w, kTitleBarH}, 16.f, th.titleL, th.titleR, true, false);
    g.appleDots(hero.x + 13.f, hero.y + kTitleBarH * 0.5f, 1.f);
    g.pixelIcon(consoleIconFile(b.fullName), {hero.x + 56.f, hero.y + 5.f, 16.f, 16.f});
    std::string barTitle = b.fullName + "  •  ry@n का Console";
    g.text(FontRole::SmallBold, barTitle, hero.x + 78.f, hero.y + 6.f, th.text, hero.w - 114.f);
    if (g.theme() == Theme::Pokemon) {
        g.pokeBall(hero.x + hero.w - 18.f, hero.y + kTitleBarH * 0.5f, 8.f, 1.f);
    }
    bool gf = (focus_ == Focus::Games);
    g.roundBorder(hero, 16.f, gf ? 1.8f : 1.1f,
                  gf ? dAcc.withAlpha(0.96f) : Color::lerp(th.border, dAcc.withAlpha(0.65f), 0.6f));
    g.fillRect({hero.x + 18, hero.y + 1, hero.w - 36, 1}, Color::lerp(th.spec, dAcc.withAlpha(0.85f), 0.55f));
}

void ShellUI::drawBottomBar() {
    Gfx& g = *gfx_;
    ThemeChrome th = chromeFor(g.theme());
    float dw = 532.f, dh = 46.f;
    float dx = (float(g.W) - dw) * 0.5f, dy = float(g.H) - dh - 8.f;
    float dg = dockGlow_.value;
    Color acc = dynAccent(th, ambientR_, ambientG_, ambientB_);

    g.roundRect({dx, dy + 4, dw, dh}, 18.f, Color::hex(0x000A10, 95));
    g.roundRect({dx, dy, dw, dh}, 18.f, th.dock.withAlpha(std::min(1.f, 0.85f + 0.14f * dg)));
    g.roundBorder({dx, dy, dw, dh}, 18.f, dg > 0.3f ? 1.8f : 1.1f,
                  Color::lerp(Color::lerp(th.border, acc.withAlpha(0.55f), 0.5f), acc, dg));
    g.fillRect({dx + 20, dy + 1, dw - 40, 1}, Color::lerp(th.spec, acc.withAlpha(0.8f), 0.5f));

    // Interactive slot 0: Rounded Win95 Flag Start pill
    Rect st{dx + 10.f, dy + 8.f, 76.f, 30.f};
    bool sel0 = ((focus_ == Focus::Dock && dockIdx_ == 0) || focus_ == Focus::StartMenu);
    g.roundGradH(st, 11.f, th.pillL, th.titleR);
    g.roundBorder(st, 11.f, sel0 ? 2.f : 1.f, sel0 ? Color::lerp(acc, th.text, 0.25f) : Color::hex(0xFFFFFF, 125));
    if (g.theme() == Theme::Pokemon) g.pokeBall(st.x + 15.f, st.y + 15.f, 7.f, 1.f);
    else g.win95Flag(st.x + 9.f, st.y + 9.f, 12.f);
    g.text(FontRole::SmallBold, "Start", st.x + 26.f, st.y + 9.f, th.text);

    g.fillRect({st.x + st.w + 10.f, dy + 11.f, 1.f, dh - 22.f}, th.border.withAlpha(0.75f));

    const char* docks[5] = {"system.png", "con_search.png", "con_fav.png", "files.png", "settings.png"};
    const char* dockLabels[6] = {"Start Menu", "All Games", "Search", "Favorites", "Auto-Sort", "Settings"};
    float ix0 = st.x + st.w + 22.f;

    if (dg > 0.05f && dockCursorS_.value >= 0.65f) {
        float pillAlpha = dg * std::clamp((dockCursorS_.value - 0.65f) / 0.35f, 0.f, 1.f);
        float gx = std::max(ix0 - 4.f, ix0 + (dockCursorS_.value - 1.f) * 34.f - 4.f);
        g.roundRect({gx, dy + 5.f, 34.f, 34.f}, 10.f, acc.withAlpha(0.24f * pillAlpha));
        g.roundBorder({gx, dy + 5.f, 34.f, 34.f}, 10.f, 1.5f, Color::lerp(acc, th.text, 0.2f).withAlpha(pillAlpha));
    }

    for (int i = 0; i < 5; ++i) {
        float dist = std::fabs((dockCursorS_.value - 1.f) - float(i));
        float mag = dg * std::max(0.f, 1.f - dist) * 6.f;
        float sz = 26.f + mag;
        float ix = ix0 + i * 34.f + (26.f - sz) * 0.5f;
        float iy = dy + 9.f - mag * 0.65f;
        g.pixelIcon(docks[i], {ix, iy, sz, sz});
        bool dot = (i == 0 && railIdx_ == 2) || (i == 2 && railIdx_ == 1);
        if (dot) g.roundRect({ix0 + i * 34.f + 11.f, dy + dh - 6.f, 4.f, 3.f}, 1.5f, th.text);
    }

    float divX = ix0 + 5 * 34.f + 4.f;
    g.fillRect({divX, dy + 11.f, 1.f, dh - 22.f}, th.border.withAlpha(0.75f));

    float hx = divX + 12.f;
    if (focus_ == Focus::Dock) {
        g.roundRect({hx, dy + 13.f, 20.f, 20.f}, 10.f, th.green.withAlpha(0.32f));
        g.roundBorder({hx, dy + 13.f, 20.f, 20.f}, 10.f, 1.f, th.green);
        g.text(FontRole::Tiny, "A", hx + 10.f, dy + 18.f, th.text, 0, 1);
        g.text(FontRole::SmallBold, dockLabels[dockIdx_], hx + 26.f, dy + 17.f, Color::lerp(acc, th.text, 0.3f), 190.f);
    } else {
        auto hint = [&](const char* k, const char* lbl, Color kc) {
            g.roundRect({hx, dy + 13.f, 20.f, 20.f}, 10.f, kc.withAlpha(0.28f));
            g.roundBorder({hx, dy + 13.f, 20.f, 20.f}, 10.f, 1.f, kc.withAlpha(0.9f));
            g.text(FontRole::Tiny, k, hx + 10.f, dy + 18.f, th.text, 0, 1);
            hx += 24.f;
            hx += g.text(FontRole::Small, lbl, hx, dy + 17.f, th.sub) + 12.f;
        };
        hint("A", focus_ == Focus::Games ? "Play" : "Open", th.green);
        hint("X", "Find", Color::hex(0x38BDF8));
        hint("Y", "Fav", th.gold);
    }
}

void ShellUI::drawStartMenu() {
    Gfx& g = *gfx_;
    ThemeChrome th = chromeFor(g.theme());
    Color acc = dynAccent(th, ambientR_, ambientG_, ambientB_);
    float s = startSlide_.value;
    float mw = 252.f, mh = 276.f;
    float mx = 54.f, my = float(g.H) - 62.f - mh + (1.f - s) * 18.f;

    g.roundRect({mx + 2, my + 5, mw, mh}, 14.f, Color::hex(0x00080C, uint8_t(120 * s)));
    g.roundRect({mx, my, mw, mh}, 14.f, th.glassStrong.withAlpha(s));
    g.roundBorder({mx, my, mw, mh}, 14.f, 1.4f, Color::lerp(th.border, acc, 0.65f).withAlpha(s));

    // Iconic Win95 vertical sidebar banner on the left edge!
    g.roundGradV({mx + 4, my + 4, 24.f, mh - 8.f}, 10.f, th.titleL.withAlpha(s), th.titleR.withAlpha(s));
    const char* vLabel = "ry@nOS";
    for (int k = 0; vLabel[k]; ++k) {
        std::string ch(1, vLabel[k]);
        g.text(FontRole::Tiny, ch, mx + 16.f, my + mh - 102.f + k * 14.f, th.text.withAlpha(0.92f * s), 0, 1);
    }

    std::string themeLbl = std::string("Theme: ") + themeName(Theme(cat_->theme));
    const char* items[kStartCount] = {
        "Random Game", "Jump A-Z", "Search Games", themeLbl.c_str(),
        "Control Center", "Extras", "Reboot OS", "Power Off"
    };
    const char* icons[kStartCount] = {
        "con_fav.png", "con_search.png", "con_search.png", "settings.png",
        "system.png", "con_extras.png", "files.png", "system.png"
    };
    float rowH = 31.f;
    float y0 = my + 14.f;
    float hy = y0 + startCursorS_.value * rowH;
    g.roundGradH({mx + 34.f, hy, mw - 42.f, rowH - 3.f}, 8.f, th.pillL.withAlpha(s), acc.withAlpha(0.85f * s));
    g.roundBorder({mx + 34.f, hy, mw - 42.f, rowH - 3.f}, 8.f, 1.f, th.text.withAlpha(0.45f * s));

    for (int i = 0; i < kStartCount; ++i) {
        float ry = y0 + i * rowH;
        bool sel = (i == startCursor_);
        g.pixelIcon(icons[i], {mx + 40.f, ry + 6.f, 16.f, 16.f}, s);
        g.text(sel ? FontRole::SmallBold : FontRole::Small, items[i], mx + 64.f, ry + 8.f,
               (sel ? th.text : th.sub).withAlpha(s), mw - 88.f);
        if (i == 3) {
            g.text(FontRole::Tiny, "< >", mx + mw - 16.f, ry + 10.f, th.gold.withAlpha(s), 0, 2);
        }
    }
}

void ShellUI::drawAzOverlay() {
    Gfx& g = *gfx_;
    ThemeChrome th = chromeFor(g.theme());
    Color acc = dynAccent(th, ambientR_, ambientG_, ambientB_);
    float f = azFade_.value;
    g.fillRect({0, 0, float(g.W), float(g.H)}, th.overlayBg.withAlpha(0.55f * f));

    Rect box{64.f, 156.f + (1.f - f) * 14.f, 512.f, 146.f};
    g.roundRect(box, 16.f, th.glassStrong.withAlpha(f));
    g.roundGradH({box.x, box.y, box.w, 28.f}, 16.f, th.titleL.withAlpha(f), th.titleR.withAlpha(f), true, false);
    g.appleDots(box.x + 14.f, box.y + 14.f, f);
    int hits = countAzMatches(kAzChars[azCursor_]);
    std::string hdr = "Jump A-Z  •  " + std::to_string(hits) + (hits == 1 ? " game" : " games");
    g.text(FontRole::SmallBold, hdr, box.x + 60.f, box.y + 8.f, th.text.withAlpha(f));
    g.roundBorder(box, 16.f, 1.4f, acc.withAlpha(0.88f * f));

    float pw = 31.f, ph = 34.f, pg = 4.f;
    float x0 = box.x + 14.f, y0 = box.y + 42.f;
    for (int i = 0; i < kAzCount; ++i) {
        int r = i / 14;
        int c = i % 14;
        Rect kr{x0 + c * (pw + pg), y0 + r * (ph + 8.f), pw, ph};
        bool sel = (i == azCursor_);
        int cnt = countAzMatches(kAzChars[i]);
        if (sel) {
            g.roundGradH(kr, 9.f, th.pillL.withAlpha(f), acc.withAlpha(f));
            g.roundBorder(kr, 9.f, 1.5f, th.text.withAlpha(0.9f * f));
        } else {
            g.roundRect(kr, 9.f, (cnt > 0 ? th.cardDark : th.glass.withAlpha(0.35f)).withAlpha(f));
            g.roundBorder(kr, 9.f, 1.f, (cnt > 0 ? th.border : th.dim.withAlpha(0.28f)).withAlpha(f));
        }
        std::string ch(1, kAzChars[i]);
        Color tc = sel ? th.text : (cnt > 0 ? th.sub : th.dim.withAlpha(0.45f));
        g.text(FontRole::BodyBold, ch, kr.x + kr.w * 0.5f, kr.y + 10.f, tc.withAlpha(f), 0, 1);
    }
    g.text(FontRole::Tiny, "[A] Jump  •  [B] Back  •  [L2/R2] ±5", box.x + box.w * 0.5f, box.y + box.h - 20.f,
           th.sub.withAlpha(f), 0, 1);
}

void ShellUI::drawCrashBanner() {
    Gfx& g = *gfx_;
    float f = crashBannerFade_.value;
    Rect r{198, 68 - 6.f * (1.f - f), 418, 22};
    g.roundRect(r, 8.f, Color::hex(0x7F1D1D, uint8_t(225 * f)));
    g.roundBorder(r, 8.f, 1.f, Color::hex(0xFCA5A5, uint8_t(190 * f)));
    g.text(FontRole::Tiny, "Last crash: " + crashBannerText_ + "  •  START में details",
           r.x + 10.f, r.y + 6.f, Color::hex(0xFFFFFF, uint8_t(255 * f)), r.w - 20.f);
}

void ShellUI::drawHudPop() {
    Gfx& g = *gfx_;
    ThemeChrome th = chromeFor(g.theme());
    float f = hudPopFade_.value;
    Rect r{(g.W - 216.f) * 0.5f, 34.f - 6.f * (1.f - f), 216.f, 30.f};
    g.roundRect(r, 15.f, th.glassStrong.withAlpha(0.95f * f));
    g.roundBorder(r, 15.f, 1.3f, hudPopCol_.withAlpha(0.85f * f));
    g.text(FontRole::Tiny, hudPopText_, r.x + 14.f, r.y + 10.f, th.text.withAlpha(f));
    Rect bar{r.x + 86.f, r.y + 12.f, 82.f, 6.f};
    g.roundRect(bar, 3.f, Color::hex(0xFFFFFF, uint8_t(60 * f)));
    g.roundRect({bar.x, bar.y, bar.w * float(hudPopVal_) / 100.f, 6.f}, 3.f, hudPopCol_.withAlpha(f));
    g.text(FontRole::Tiny, std::to_string(hudPopVal_) + "%", r.x + r.w - 14.f, r.y + 10.f, th.text.withAlpha(f), 0, 2);
}

void ShellUI::drawAttractOverlay() {
    Gfx& g = *gfx_;
    ThemeChrome th = chromeFor(g.theme());
    Color acc = dynAccent(th, ambientR_, ambientG_, ambientB_);
    float f = attractFade_.value;
    g.fillRect({0, 0, float(g.W), float(g.H)}, Color::hex(0x02060C, uint8_t(216 * f)));
    g.drawParticles(uiTime_ * 1.4f, acc, f);

    if (attractGame_ >= 0 && attractGame_ < int(cat_->games.size())) {
        const Game& gm = cat_->games[attractGame_];
        Color gAcc = Color::lerp(Color::hex(gm.accent), th.accentBias, th.accentMix);
        float cf = attractArtFade_.value;
        g.glow(g.W * 0.5f, 200.f, 220.f, 145.f, gAcc.withAlpha(0.32f * f));
        Rect box{128.f, 70.f, 384.f, 248.f};
        if (cf < 0.99f && prevAttractGame_ >= 0 && prevAttractGame_ < int(cat_->games.size())) {
            const ArtTex* pa = g.getArt(cat_->games[prevAttractGame_].artPath, false);
            if (pa && pa->tex) g.imageContainRounded(pa->tex, box, 18.f, pa->ready * (1.f - cf) * f, pa->w, pa->h, 8.f, true);
        }
        const ArtTex* art = g.getArt(gm.artPath, true);
        if (art && art->tex) {
            g.imageContainRounded(art->tex, box, 18.f, art->ready * cf * f, art->w, art->h, 8.f, true);
        }
        g.roundBorder(box, 18.f, 2.f, gAcc.withAlpha(0.92f * f));
        g.text(FontRole::Hero, gm.title, g.W * 0.5f, 340.f, th.text.withAlpha(f), 560.f, 1);
        g.text(FontRole::SmallBold, gm.tag + "  •  " + gm.console, g.W * 0.5f, 372.f, gAcc.withAlpha(f), 420.f, 1);
    }
    float pulse = 0.6f + 0.4f * std::sin(uiTime_ * 3.0f);
    g.text(FontRole::Small, "Press any button  •  खेलने के लिए", g.W * 0.5f, 418.f, th.sub.withAlpha(f * pulse), 0, 1);
}

void ShellUI::drawSearchOverlay(float) {
    Gfx& g = *gfx_;
    ThemeChrome th = chromeFor(g.theme());
    float f = searchFade_.value;
    g.fillRect({0, 0, float(g.W), float(g.H)}, th.overlayBg.withAlpha(f));
    Rect box{52, 34 + 14.f * (1.f - f), 536, 398};
    g.roundRect(box, 18.f, th.glassStrong.withAlpha(f));
    g.roundGradH({box.x, box.y, box.w, 30.f}, 18.f, th.titleL.withAlpha(f), th.titleR.withAlpha(f), true, false);
    g.appleDots(box.x + 16.f, box.y + 15.f, f);
    g.pixelIcon("con_search.png", {box.x + 60.f, box.y + 6.f, 18.f, 18.f}, f);
    g.text(FontRole::BodyBold, "Find Games और Consoles", box.x + 84.f, box.y + 8.f, th.text.withAlpha(f));
    g.roundBorder(box, 18.f, 1.f, th.border.withAlpha(f));

    Rect field{box.x + 22, box.y + 42, box.w - 44, 36};
    g.roundRect(field, 12.f, Color::hex(0xF8FAFC, uint8_t(242 * f)));
    g.text(FontRole::BodyBold, query_.empty() ? "Type game name या console..." : query_,
           field.x + 16, field.y + 10, (query_.empty() ? Color::hex(0x64748B) : Color::hex(0x0F172A)).withAlpha(f), field.w - 100);
    g.text(FontRole::SmallBold, std::to_string(searchResults_.size()) + " hits",
           field.x + field.w - 16, field.y + 11, th.pillL.withAlpha(f), 0, 2);

    Rect list{box.x + 22, box.y + 88, box.w - 44, 142};
    g.roundRect(list, 12.f, th.cardDark.withAlpha(0.85f * f));
    g.pushClip(list);
    if (searchResults_.empty()) {
        g.text(FontRole::Small, "No matching games — लेकिन try again!", list.x + list.w * 0.5f, list.y + 64, th.sub.withAlpha(f), 0, 1);
    } else {
        float rowH = 35.f;
        float sc = searchScrollS_.value;
        if (searchFocusList_) {
            float hy = list.y + (searchCursorS_.value - sc) * rowH;
            g.roundGradH({list.x + 6, hy + 3, list.w - 12, rowH - 6}, 9.f,
                         th.pillL.withAlpha(f), th.titleR.withAlpha(f));
        }
        int first = std::max(0, int(std::floor(sc)));
        int last = std::min(int(searchResults_.size()) - 1, int(std::ceil(sc)) + 5);
        for (int i = first; i <= last; ++i) {
            const auto& gm = cat_->games[searchResults_[i]];
            float ry = list.y + (i - sc) * rowH;
            g.pixelIcon(consoleIconFile(gm.console), {list.x + 14, ry + 6, 22, 22}, f);
            g.text(FontRole::SmallBold, gm.title, list.x + 44, ry + 10, th.text.withAlpha(f), list.w - 64);
        }
    }
    g.popClip();

    float kx0 = box.x + 22, ky0 = box.y + 242, kw = 45.f, kh = 31.f, kg = 4.5f;
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 10; ++c) {
            char ch = kOskRows[r][c];
            bool sel = (!searchFocusList_ && r == oskRow_ && c == oskCol_);
            Rect kr{kx0 + c * (kw + kg), ky0 + r * (kh + kg), kw, kh};
            if (sel) {
                g.roundGradH(kr, 8.f, th.pillL.withAlpha(f), th.titleR.withAlpha(f));
                g.roundBorder(kr, 8.f, 1.f, th.text.withAlpha(0.75f * f));
            } else {
                g.roundRect({kr.x, kr.y + 2, kr.w, kr.h}, 8.f, Color::hex(0x00080C, uint8_t(120 * f)));
                g.roundRect(kr, 8.f, Color::hex(0xE2ECEE, uint8_t(232 * f)));
            }
            std::string label = ch == '<' ? "DEL" : ch == '_' ? "SPC" : ch == '!' ? "GO" : std::string(1, ch);
            g.text(FontRole::SmallBold, label, kr.x + kr.w * 0.5f, kr.y + 9,
                   (sel ? th.text : Color::hex(0x0F172A)).withAlpha(f), 0, 1);
        }
    }
}

void ShellUI::drawQuickDrawer(float) {
    Gfx& g = *gfx_;
    ThemeChrome th = chromeFor(g.theme());
    Color acc = dynAccent(th, ambientR_, ambientG_, ambientB_);
    float s = quickSlide_.value;
    g.fillRect({0, 0, float(g.W), float(g.H)}, th.overlayBg.withAlpha(0.50f * s));
    float dw = 286.f, dh = 386.f;
    float dx = float(g.W) - (dw + 12.f) * s, dy = 34.f;
    g.roundRect({dx, dy, dw, dh}, 18.f, th.glassStrong);
    g.roundGradH({dx, dy, dw, 28.f}, 18.f, th.titleL, th.titleR, true, false);
    g.appleDots(dx + 14.f, dy + 14.f, 1.f);
    if (g.theme() == Theme::Pokemon) g.pokeBall(dx + dw - 20.f, dy + 14.f, 7.f, 1.f);
    else g.win95Flag(dx + dw - 26.f, dy + 8.f, 12.f);
    g.text(FontRole::SmallBold, "Control Center", dx + 60.f, dy + 8.f, th.text);
    g.roundBorder({dx, dy, dw, dh}, 18.f, 1.2f, Color::lerp(th.border, acc, 0.5f));

    if (sys_->status.hasCrashNotice) {
        g.roundRect({dx + 14, dy + 35, dw - 28, 22}, 8.f, Color::hex(0x7F1D1D, 225));
        g.roundBorder({dx + 14, dy + 35, dw - 28, 22}, 8.f, 1.f, Color::hex(0xFCA5A5, 175));
        g.text(FontRole::Tiny, "Last crash: " + sys_->status.lastCrashSummary, dx + 22, dy + 41, th.text, dw - 44);
    } else {
        g.roundRect({dx + 14, dy + 35, dw - 28, 22}, 8.f, Color::hex(0x064E3B, 185));
        g.roundBorder({dx + 14, dy + 35, dw - 28, 22}, 8.f, 1.f, Color::hex(0x6EE7B7, 130));
        g.text(FontRole::Tiny, "Healthy — सब बढ़िया चल रहा है!", dx + 22, dy + 41, Color::hex(0xD1FAE5), dw - 44);
    }

    const char* items[kQuickCount] = {
        "Volume", "Brightness", "Theme", "UI SFX", "Hide Dupes",
        "Sync और Auto-Sort", "Free RAM और Clean", "Last Crash Log", "Restart OS", "Power Off"
    };
    float rowH = 28.f;
    float y0 = dy + 64.f;
    float hy = y0 + quickCursorS_.value * rowH;
    g.roundGradH({dx + 14, hy, dw - 28, 25}, 8.f, th.pillL, acc.withAlpha(0.88f));
    g.roundBorder({dx + 14, hy, dw - 28, 25}, 8.f, 1.f, th.text.withAlpha(0.48f));

    for (int i = 0; i < kQuickCount; ++i) {
        float y = y0 + i * rowH;
        bool sel = (i == quickCursor_);
        g.text(sel ? FontRole::SmallBold : FontRole::Small, items[i], dx + 24, y + 6, sel ? th.text : th.sub);
        if (i == 0 || i == 1) {
            int val = (i == 0) ? sys_->status.volumePct : sys_->status.brightnessPct;
            Rect bar{dx + 140, y + 10, 86, 6};
            g.roundRect(bar, 3.f, Color::hex(0xFFFFFF, 55));
            g.roundRect({bar.x, bar.y, bar.w * val / 100.f, 6}, 3.f, i == 0 ? Color::hex(0x38BDF8) : th.gold);
            g.text(FontRole::Tiny, std::to_string(val) + "%", dx + dw - 22, y + 7, th.text, 0, 2);
        } else if (i == 2) {
            g.text(FontRole::Tiny, std::string("< ") + themeName(Theme(cat_->theme)) + " >", dx + dw - 22, y + 7, th.gold, 130.f, 2);
        } else if (i == 3) {
            g.text(FontRole::Tiny, cat_->sfxEnabled ? "ON" : "OFF", dx + dw - 22, y + 7,
                   cat_->sfxEnabled ? th.green : th.dim, 0, 2);
        } else if (i == 4) {
            g.text(FontRole::Tiny, cat_->hideDupes ? "ON" : "OFF", dx + dw - 22, y + 7,
                   cat_->hideDupes ? th.gold : th.dim, 0, 2);
        } else if (i == 5) {
            g.text(FontRole::Tiny, sys_->status.usbConnected ? "USB ON" : "READY", dx + dw - 22, y + 7,
                   sel ? th.text : (sys_->status.usbConnected ? Color::hex(0x38BDF8) : th.green), 0, 2);
        } else if (i == 6) {
            g.text(FontRole::Tiny, std::to_string(sys_->status.memAvailMb) + "M", dx + dw - 22, y + 7, th.text, 0, 2);
        } else if (i == 7) {
            g.text(FontRole::Tiny, sys_->status.hasCrashNotice ? "NEW!" : "OK", dx + dw - 22, y + 7,
                   sel ? th.text : (sys_->status.hasCrashNotice ? Color::hex(0xFCA5A5) : th.green), 0, 2);
        }
    }

    Rect hc{dx + 14, dy + dh - 32.f, dw - 28, 24.f};
    g.roundRect(hc, 8.f, th.cardDark);
    g.roundBorder(hc, 8.f, 1.f, th.border.withAlpha(0.42f));
    g.text(FontRole::Tiny, "USB MTP • ZRAM 384M • " + std::string(themeName(g.theme())), hc.x + 12, hc.y + 7, th.green);
}

void ShellUI::drawCrashLogOverlay() {
    Gfx& g = *gfx_;
    ThemeChrome th = chromeFor(g.theme());
    g.fillRect({0, 0, float(g.W), float(g.H)}, th.overlayBg.withAlpha(0.82f));
    Rect r{44, 40, 552, 400};
    g.roundRect(r, 16.f, th.glassStrong);
    g.roundGradH({r.x, r.y, r.w, 30.f}, 16.f, th.titleL, th.titleR, true, false);
    g.appleDots(r.x + 16.f, r.y + 15.f, 1.f);
    g.text(FontRole::BodyBold, "Last Crash Log — Diagnostics", r.x + 60, r.y + 8, th.text);
    g.roundBorder(r, 16.f, 1.f, Color::hex(0xFCA5A5, 160));
    float y = r.y + 44;
    size_t pos = 0;
    int lines = 0;
    const auto& log = sys_->status.lastCrashLog;
    while (pos < log.size() && lines < 18) {
        size_t nl = log.find('\n', pos);
        std::string ln = nl == std::string::npos ? log.substr(pos) : log.substr(pos, nl - pos);
        g.text(FontRole::Tiny, ln, r.x + 20, y, lines < 4 ? th.gold : th.sub, r.w - 40);
        y += 16.f;
        ++lines;
        if (nl == std::string::npos) break;
        pos = nl + 1;
    }
    g.text(FontRole::Small, "[B] Back", r.x + r.w - 22, r.y + r.h - 28, th.sub, 0, 2);
}

void ShellUI::drawLaunchSplash() {
    Gfx& g = *gfx_;
    ThemeChrome th = chromeFor(g.theme());
    Color acc = dynAccent(th, ambientR_, ambientG_, ambientB_);
    float f = launchFade_.value;
    g.drawWallpaper(acc, f);
    if (launchDisplayIdx_ >= 0 && launchDisplayIdx_ < int(cat_->games.size())) {
        const Game& gm = cat_->games[launchDisplayIdx_];
        g.pixelIcon(consoleIconFile(gm.console), {float(g.W) * 0.5f - 24.f, 152.f, 48.f, 48.f}, f);
        g.text(FontRole::Hero, gm.title, g.W * 0.5f, 210.f, th.text.withAlpha(f), 540.f, 1);
    }
    Rect pb{float(g.W) * 0.5f - 122.f, 250.f, 244.f, 18.f};
    g.roundRect(pb, 9.f, th.cardDark.withAlpha(0.92f * f));
    g.roundBorder(pb, 9.f, 1.f, th.border.withAlpha(f));
    float prog = std::clamp(launchTimer_ / 0.42f, 0.1f, 1.f);
    int blocks = std::max(1, int((pb.w - 6) * prog / 14.f));
    for (int i = 0; i < blocks; ++i) {
        Color bc = Color::lerp(acc, th.gold, float(i) / 16.f);
        g.roundRect({pb.x + 3.f + i * 14.f, pb.y + 3.f, 11.f, 12.f}, 3.f, bc.withAlpha(f));
    }
    g.text(FontRole::Small, "Launching... बस एक पल", g.W * 0.5f, 280.f, th.sub.withAlpha(f), 0, 1);
}

}  // namespace ryan
