#pragma once

#include <string>
#include <vector>

#include "catalog.h"
#include "gfx.h"
#include "sfx.h"
#include "sys.h"
#include "types.h"

namespace ryan {

enum class Focus { Rail, Games, Dock, StartMenu, AzJump, Search, Quick, CrashLog, Attract, Launching };

class ShellUI {
public:
    void init(Catalog* cat, System* sys, Gfx* gfx);
    void shutdown();
    void handleAction(Action act, bool repeat);
    void setCursorAxes(float lx, float ly, float rx, float ry);
    bool cursorMode() const { return cursorMode_; }
    void update(float dt);
    void draw(float dt);

    bool quitRequested = false;

private:
    void drawTopBar();
    void drawRail(float dt);
    void drawHeroAndStrip(float dt);
    void drawBottomBar();
    void drawStartMenu();
    void drawAzOverlay();
    void drawSearchOverlay(float dt);
    void drawQuickDrawer(float dt);
    void drawCrashLogOverlay();
    void drawAttractOverlay();
    void drawHudPop();
    void drawCursor();
    void toggleCursorMode();
    void clickAt(float x, float y);
    bool isHoverInteractive(float x, float y) const;
    void drawLaunchSplash();
    void drawCrashBanner();
    void syncTargets();
    void trackHeroArt();
    void startLaunch(int gameIdx);
    void cycleTheme(int dir);
    void openStartMenu();
    void openAzJump();
    void jumpToExtras();
    void launchRandomGame();
    void enterAttract();
    void wakeAttract();
    void showHudPop(const std::string& label, int val, Color col);
    int nextRand(int maxExclusive);
    int countAzMatches(char ch) const;
    int findFirstAzMatch(char ch) const;
    void refreshSearch();
    void toggleKeyboardKey(Action act);

    Catalog* cat_ = nullptr;
    System* sys_ = nullptr;
    Gfx* gfx_ = nullptr;
    Sfx sfx_;

    Focus focus_ = Focus::Rail;
    Focus preAttractFocus_ = Focus::Rail;
    int railIdx_ = 0;
    int gameIdx_ = 0;
    float uiTime_ = 0.f;
    float idleTimer_ = 0.f;

    // Smooth animation tracks
    Smooth railScroll_;
    Smooth railPill_;
    Smooth stripScroll_;
    Smooth heroFade_;
    Smooth artCrossfade_;
    std::string curArtPath_;
    std::string prevArtPath_;
    Smooth searchFade_;
    Smooth quickSlide_;
    Smooth startSlide_;
    Smooth startCursorS_;
    Smooth azFade_;
    Smooth attractFade_;
    Smooth attractArtFade_;
    Smooth hudPopFade_;
    Smooth launchFade_;
    Smooth toastFade_;
    uint32_t ambientColor_ = 0x38BDF8;
    float ambientR_ = 56, ambientG_ = 189, ambientB_ = 248;

    // Start Menu & A-Z Jump state
    int startCursor_ = 0;
    int azCursor_ = 1;  // 0='#', 1='A'..26='Z'

    // Idle Arcade Attract Mode
    int attractGame_ = -1;
    int prevAttractGame_ = -1;
    float attractTimer_ = 0.f;
    uint32_t rngState_ = 0x517CC1B7u;

    // Search state
    std::string query_;
    std::vector<int> searchResults_;
    int searchCursor_ = 0;
    int searchScroll_ = 0;
    Smooth searchCursorS_;
    Smooth searchScrollS_;
    bool searchFocusList_ = false;
    int oskRow_ = 0, oskCol_ = 0;

    // Dock state (accessed via SELECT or Right Joystick!)
    int dockIdx_ = 0;
    Smooth dockGlow_;
    Smooth dockCursorS_;

    // Quick menu state
    int quickCursor_ = 0;
    Smooth quickCursorS_;
    bool usbWas_ = false;

    // Toast, HUD pop-up pill & auto-dismissing crash banner
    std::string toastMsg_;
    std::string hudPopText_;
    int hudPopVal_ = 0;
    Color hudPopCol_ = Color::hex(0x38BDF8);
    float hudPopTimer_ = 0.f;
    std::string crashBannerText_;
    float toastTimer_ = 0.f;
    float crashBannerTimer_ = 0.f;
    Smooth crashBannerFade_;

    // Launch state
    bool launching_ = false;
    int launchGame_ = -1;
    int launchDisplayIdx_ = -1;
    float launchTimer_ = 0.f;

    // FN-toggled Joycon Cursor state
    bool cursorMode_ = false;
    float cursorX_ = 320.f;
    float cursorY_ = 240.f;
    float cursorLx_ = 0.f, cursorLy_ = 0.f, cursorRx_ = 0.f, cursorRy_ = 0.f;
    bool cursorHover_ = false;
    float clickRippleX_ = 0.f, clickRippleY_ = 0.f, clickRippleT_ = 0.f;
};

}  // namespace ryan
