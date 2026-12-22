#pragma once

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "geom.h"
#include "types.h"

namespace ryan {

enum class FontRole { Tiny = 0, Small, SmallBold, Body, BodyBold, Title, Hero, Count };

struct ArtTex {
    SDL_Texture* tex = nullptr;
    int w = 0, h = 0;
    float ready = 0.f;
    uint64_t used = 0;
    bool failed = false;
};

class Gfx {
public:
    bool init(const std::string& assetsDir, int w = 640, int h = 480);
    void shutdown();

    void beginFrame(float dt = 1.f / 60.f);
    void endFrame();

    void setTheme(Theme t);
    Theme theme() const { return theme_; }
    void drawWallpaper(Color accentOrb, float alpha = 1.f);
    void drawParticles(float timeSec, Color accent, float alpha = 1.f);
    void fillRect(Rect r, Color c);
    void vGradient(Rect r, Color top, Color bot);
    void hGradient(Rect r, Color left, Color right);

    // Anti-aliased GPU rounded primitives (smooth feathered edge, zero 9-slice distortion!)
    void roundRect(Rect r, float radius, Color c, bool roundTop = true, bool roundBot = true);
    void roundGradH(Rect r, float radius, Color left, Color right, bool roundTop = true, bool roundBot = true);
    void roundGradV(Rect r, float radius, Color top, Color bot, bool roundTop = true, bool roundBot = true);
    void roundBorder(Rect r, float radius, float thickness, Color c, bool roundTop = true, bool roundBot = true);

    void win95Flag(float x, float y, float size);
    void pixelBanana(float x, float y, float size);
    void pixelCursor(float x, float y, Color accent, bool hovered);
    void pokeBall(float cx, float cy, float r, float alpha = 1.f);
    void pokedexLeds(float x, float cy, float alpha = 1.f);
    void appleDots(float x, float cy, float alpha = 1.f);
    void pixelIcon(const std::string& file, Rect dst, float alpha = 1.f);
    void glow(float cx, float cy, float rx, float ry, Color c);
    void image(SDL_Texture* tex, Rect dst, float alpha = 1.f, bool cover = true, int texW = 0, int texH = 0);
    void imageRounded(SDL_Texture* tex, Rect dst, float radius, float alpha = 1.f, int texW = 0, int texH = 0);
    void imageContainRounded(SDL_Texture* tex, Rect frame, float radius, float alpha,
                             int texW = 0, int texH = 0, float pad = 4.f, bool ambientBg = true);
    void pushClip(Rect r);
    void popClip();

    float text(FontRole role, const std::string& s, float x, float y, Color c, float maxW = 0, int align = 0);
    float measure(FontRole role, const std::string& s);
    float lineH(FontRole role);

    const ArtTex* getArt(const std::string& path, bool highPriority = false);
    void prefetchArt(const std::string& path, bool highPriority = false);

    int W = 640, H = 480;
    uint64_t frame = 0;
    SDL_Renderer* renderer = nullptr;
    SDL_Window* window = nullptr;

private:
    struct CachedText {
        SDL_Texture* tex = nullptr;
        int w = 0, h = 0;
        uint64_t used = 0;
    };
    struct ArtJob {
        std::string path;
    };
    struct ArtDecoded {
        std::string path;
        std::vector<uint8_t> px;
        int w = 0, h = 0;
        bool ok = false;
    };

    void bakeWallpaper();
    Theme theme_ = Theme::Teal;
    std::string assetsDir_;
    void renderRoundedFan(SDL_Texture* tex, Rect r, float radius, bool roundTop, bool roundBot,
                          Color cL, Color cR, bool vertical, float u0, float v0, float u1, float v1, bool aaSkirt);
    CachedText& cacheText(FontRole role, const std::string& s);
    std::string ellipsize(FontRole role, const std::string& s, float maxW);
    void artWorker();
    void pumpArt(float dt);

    TTF_Font* fonts_[(int)FontRole::Count] = {};
    std::vector<TTF_Font*> fallbacks_;
    std::unordered_map<std::string, CachedText> texts_;
    std::string iconsDir_;
    std::unordered_map<std::string, SDL_Texture*> icons_;
    SDL_Texture* wallTex_ = nullptr;
    SDL_Texture* glowTex_ = nullptr;
    SDL_Texture* bananaTex_ = nullptr;
    SDL_Texture* cursorTex_ = nullptr;
    std::vector<SDL_Rect> clips_;
    std::vector<RoundVert> tmpPerim_;
    std::vector<RoundVert> tmpNormals_;

    // Background image decode queue
    std::unordered_map<std::string, ArtTex> arts_;
    std::thread worker_;
    std::mutex mtx_;
    std::condition_variable cv_;
    std::deque<ArtJob> jobs_;
    std::unordered_set<std::string> inflight_;
    std::vector<ArtDecoded> decoded_;
    bool quitWorker_ = false;
};

}  // namespace ryan
