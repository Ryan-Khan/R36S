#include "gfx.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

namespace ryan {

namespace {

struct FontCfg {
    const char* file;
    float size;
    bool bold;
};

const FontCfg kFonts[(int)FontRole::Count] = {
    {"Monocraft.otf", 10.f, false},
    {"Monocraft.otf", 11.f, false},
    {"Monocraft-Bold.otf", 11.f, true},
    {"Monocraft.otf", 12.f, false},
    {"Monocraft-Bold.otf", 12.f, true},
    {"Monocraft-Bold.otf", 16.f, true},
    {"Monocraft-Bold.otf", 20.f, true},
};

}  // namespace

void Gfx::setTheme(Theme t) {
    if (t == Theme::Count) t = Theme::Teal;
    if (t == theme_ && wallTex_) return;
    theme_ = t;
    if (renderer) bakeWallpaper();
}

void Gfx::bakeWallpaper() {
    if (wallTex_) { SDL_DestroyTexture(wallTex_); wallTex_ = nullptr; }
    // Pre-bake active theme wallpaper into ONE 640x480 texture (1x overdraw on Mali-400 MP2!)
    std::vector<uint8_t> px(size_t(W) * H * 4);
    auto addOrb = [&](float x, float y, float cx, float cy, float rad, float rr, float gg, float bb, float amt,
                      float& r, float& g, float& b) {
        float dx = (x - cx) / rad;
        float dy = (y - cy) / rad;
        float d2 = dx * dx + dy * dy;
        if (d2 >= 1.f) return;
        float w = (1.f - d2);
        w = w * w * amt;
        r += (rr - r) * w;
        g += (gg - g) * w;
        b += (bb - b) * w;
    };
    auto hash2 = [](int x, int y) -> uint32_t {
        uint32_t h = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u;
        h = (h ^ (h >> 13)) * 1274126177u;
        return h ^ (h >> 16);
    };

    if (theme_ == Theme::Tigger) {
        std::string wp = assetsDir_ + "/wallpapers/tigger.png";
        int iw = 0, ih = 0, ch = 0;
        unsigned char* data = stbi_load(wp.c_str(), &iw, &ih, &ch, 4);
        if (data && iw > 0 && ih > 0) {
            float ta = float(iw) / float(ih), da = float(W) / float(H);
            float sx0 = 0.f, sy0 = 0.f, sw = float(iw), sh = float(ih);
            if (ta > da) { sw = float(ih) * da; sx0 = (float(iw) - sw) * 0.5f; }
            else { sh = float(iw) / da; sy0 = (float(ih) - sh) * 0.5f; }
            for (int y = 0; y < H; ++y) {
                float gy = sy0 + (float(y) + 0.5f) * sh / float(H) - 0.5f;
                int y0 = std::clamp(int(gy), 0, ih - 1), y1 = std::min(ih - 1, y0 + 1);
                float fy = std::clamp(gy - y0, 0.f, 1.f);
                float ty = float(y) / float(std::max(1, H - 1));
                // Subtle teal-dark tint so frosted Win95/Aqua glass pops crisply over the photo
                float shade = 0.78f - 0.16f * ty;
                for (int x = 0; x < W; ++x) {
                    float gx = sx0 + (float(x) + 0.5f) * sw / float(W) - 0.5f;
                    int x0 = std::clamp(int(gx), 0, iw - 1), x1 = std::min(iw - 1, x0 + 1);
                    float fx = std::clamp(gx - x0, 0.f, 1.f);
                    const uint8_t* p00 = &data[(y0 * iw + x0) * 4];
                    const uint8_t* p10 = &data[(y0 * iw + x1) * 4];
                    const uint8_t* p01 = &data[(y1 * iw + x0) * 4];
                    const uint8_t* p11 = &data[(y1 * iw + x1) * 4];
                    float cr[3];
                    for (int c = 0; c < 3; ++c) {
                        float top = p00[c] + (p10[c] - p00[c]) * fx;
                        float bot = p01[c] + (p11[c] - p01[c]) * fx;
                        cr[c] = (top + (bot - top) * fy) * shade;
                    }
                    // Gentle vignette toward edges
                    float vx = (float(x) - W * 0.5f) / (W * 0.5f);
                    float vy = (float(y) - H * 0.5f) / (H * 0.5f);
                    float vig = std::max(0.f, (vx * vx + vy * vy) * 0.22f);
                    cr[0] += (4.f - cr[0]) * vig;
                    cr[1] += (24.f - cr[1]) * vig;
                    cr[2] += (32.f - cr[2]) * vig;
                    size_t o = (size_t(y) * W + x) * 4;
                    px[o + 0] = uint8_t(std::clamp(cr[0], 0.f, 255.f));
                    px[o + 1] = uint8_t(std::clamp(cr[1], 0.f, 255.f));
                    px[o + 2] = uint8_t(std::clamp(cr[2], 0.f, 255.f));
                    px[o + 3] = 255;
                }
            }
            stbi_image_free(data);
        } else {
            if (data) stbi_image_free(data);
            theme_ = Theme::Teal;
            bakeWallpaper();
            return;
        }
    } else if (theme_ == Theme::Midnight) {
        for (int y = 0; y < H; ++y) {
            float ty = float(y) / float(std::max(1, H - 1));
            for (int x = 0; x < W; ++x) {
                float r = 7.f + (18.f - 7.f) * ty;
                float g = 11.f + (26.f - 11.f) * ty;
                float b = 22.f + (56.f - 22.f) * ty;
                addOrb(float(x), float(y), 115.f, 95.f, 250.f, 56.f, 189.f, 248.f, 0.26f, r, g, b);
                addOrb(float(x), float(y), 485.f, 120.f, 260.f, 129.f, 140.f, 248.f, 0.28f, r, g, b);
                addOrb(float(x), float(y), 320.f, 440.f, 280.f, 45.f, 212.f, 191.f, 0.16f, r, g, b);
                if ((hash2(x / 2, y / 2) & 0x3FFu) == 7u && (x % 2 == 0) && (y % 2 == 0)) {
                    r += 75.f; g += 85.f; b += 110.f;
                } else if ((y % 4 == 0) && (x % 4 == 0)) {
                    r += 2.f; g += 3.f; b += 5.f;
                }
                size_t o = (size_t(y) * W + x) * 4;
                px[o + 0] = uint8_t(std::clamp(r, 0.f, 255.f));
                px[o + 1] = uint8_t(std::clamp(g, 0.f, 255.f));
                px[o + 2] = uint8_t(std::clamp(b, 0.f, 255.f));
                px[o + 3] = 255;
            }
        }
    } else if (theme_ == Theme::Vapor) {
        const float horizY = 308.f;
        const float sunX = 468.f, sunY = 208.f, sunR = 102.f;
        for (int y = 0; y < H; ++y) {
            for (int x = 0; x < W; ++x) {
                float r = 0.f, g = 0.f, b = 0.f;
                if (float(y) <= horizY) {
                    float sy = float(y) / horizY;
                    if (sy < 0.55f) {
                        float t = sy / 0.55f;
                        r = 22.f + (76.f - 22.f) * t;
                        g = 10.f + (24.f - 10.f) * t;
                        b = 52.f + (98.f - 52.f) * t;
                    } else {
                        float t = (sy - 0.55f) / 0.45f;
                        r = 76.f + (214.f - 76.f) * t;
                        g = 24.f + (68.f - 24.f) * t;
                        b = 98.f + (108.f - 98.f) * t;
                    }
                    addOrb(float(x), float(y), sunX, sunY, 220.f, 255.f, 128.f, 148.f, 0.34f, r, g, b);
                    addOrb(float(x), float(y), 110.f, 110.f, 210.f, 56.f, 189.f, 248.f, 0.18f, r, g, b);
                    // Crisp dusk stars in upper sky
                    if (sy < 0.58f && (hash2(x / 2, y / 2) & 0x1FFu) == 13u && (x % 2 == 0) && (y % 2 == 0)) {
                        r += 110.f; g += 95.f; b += 130.f;
                    }
                    // Outrun striped retro sun disc
                    float dx = float(x) - sunX, dy = float(y) - sunY;
                    float dist = std::sqrt(dx * dx + dy * dy);
                    if (dist <= sunR) {
                        float st = std::clamp((float(y) - (sunY - sunR)) / (sunR * 2.f), 0.f, 1.f);
                        bool bandCut = false;
                        if (st > 0.46f) {
                            int band = int((st - 0.46f) * 14.f);
                            float local = (st - 0.46f) * 14.f - float(band);
                            float cutW = 0.10f + 0.38f * ((st - 0.46f) / 0.54f);
                            if (local < cutW) bandCut = true;
                        }
                        if (!bandCut) {
                            float sr = 254.f, sg = 228.f - 156.f * st, sb = 96.f + 56.f * st;
                            float edge = std::clamp((sunR - dist) * 0.6f, 0.f, 1.f);
                            r += (sr - r) * edge;
                            g += (sg - g) * edge;
                            b += (sb - b) * edge;
                        }
                    }
                } else {
                    float fy = (float(y) - horizY) / std::max(1.f, float(H) - horizY);
                    r = 42.f - 24.f * fy;
                    g = 12.f - 5.f * fy;
                    b = 64.f - 22.f * fy;
                    // Perspective synthwave grid
                    float z = 1.f / (0.08f + fy * 0.92f);
                    float u = (float(x) - float(W) * 0.5f) * z * 0.012f;
                    float v = z * 0.45f;
                    float du = std::fabs(u - std::round(u));
                    float dv = std::fabs(v - std::round(v));
                    bool line = (du < 0.025f * std::min(2.5f, z * 0.25f)) || (dv < 0.045f);
                    if (line) {
                        float glowAmt = 0.45f + 0.35f * (1.f - fy);
                        r += (244.f - r) * glowAmt * 0.65f;
                        g += (114.f - g) * glowAmt * 0.45f;
                        b += (210.f - b) * glowAmt * 0.75f;
                    }
                    // Horizon glow
                    if (fy < 0.14f) {
                        float hg = 1.f - fy / 0.14f;
                        r += (255.f - r) * hg * 0.45f;
                        g += (118.f - g) * hg * 0.32f;
                        b += (196.f - b) * hg * 0.42f;
                    }
                }
                size_t o = (size_t(y) * W + x) * 4;
                px[o + 0] = uint8_t(std::clamp(r, 0.f, 255.f));
                px[o + 1] = uint8_t(std::clamp(g, 0.f, 255.f));
                px[o + 2] = uint8_t(std::clamp(b, 0.f, 255.f));
                px[o + 3] = 255;
            }
        }
    } else if (theme_ == Theme::GameBoy) {
        // Authentic DMG-01 dot-matrix LCD with gentle olive vignette
        for (int y = 0; y < H; ++y) {
            float ty = float(y) / float(std::max(1, H - 1));
            for (int x = 0; x < W; ++x) {
                float r = 139.f + (155.f - 139.f) * (1.f - ty * 0.5f);
                float g = 172.f + (188.f - 172.f) * (1.f - ty * 0.5f);
                float b = 15.f + (26.f - 15.f) * (1.f - ty * 0.5f);
                float vx = (float(x) - W * 0.5f) / (W * 0.5f);
                float vy = (float(y) - H * 0.5f) / (H * 0.5f);
                float vig = std::min(0.45f, (vx * vx + vy * vy) * 0.28f);
                r += (88.f - r) * vig;
                g += (114.f - g) * vig;
                b += (12.f - b) * vig;
                // Authentic 2px LCD dot matrix grid
                if ((x % 3 == 0) || (y % 3 == 0)) { r -= 9.f; g -= 11.f; b -= 3.f; }
                size_t o = (size_t(y) * W + x) * 4;
                px[o + 0] = uint8_t(std::clamp(r, 0.f, 255.f));
                px[o + 1] = uint8_t(std::clamp(g, 0.f, 255.f));
                px[o + 2] = uint8_t(std::clamp(b, 0.f, 255.f));
                px[o + 3] = 255;
            }
        }
    } else if (theme_ == Theme::Pokemon) {
        // Iconic Poke Ball split-screen backdrop (Crimson top / Obsidian belt / Pearl white bottom)
        // + giant Poke Ball center ring + subtle repeating Poke Ball watermark + glowing cyan Pokedex lens!
        const float beltY = 236.f;
        const float btnX = 408.f, btnY = beltY;
        const float lx = 90.f, ly = 96.f;
        for (int y = 0; y < H; ++y) {
            for (int x = 0; x < W; ++x) {
                float r, g, b;
                float dyBelt = float(y) - beltY;
                float dBtn = std::sqrt((float(x) - btnX) * (float(x) - btnX) + (float(y) - btnY) * (float(y) - btnY));
                if (dBtn < 64.f) {
                    if (dBtn > 44.f) { r = 15.f; g = 23.f; b = 42.f; }
                    else if (dBtn > 28.f) { r = 241.f; g = 245.f; b = 249.f; }
                    else if (dBtn > 21.f) { r = 203.f; g = 213.f; b = 225.f; }
                    else { r = 255.f; g = 255.f; b = 255.f; }
                } else if (std::fabs(dyBelt) < 11.f) {
                    r = 15.f; g = 23.f; b = 42.f;
                } else if (dyBelt < 0.f) {
                    float sy = float(y) / beltY;
                    r = 228.f - 44.f * sy;
                    g = 34.f - 10.f * sy;
                    b = 46.f - 10.f * sy;
                    int tx = (x + (y / 72) * 36) % 72 - 36;
                    int py = y % 72 - 36;
                    float pd = std::sqrt(float(tx * tx + py * py));
                    if ((pd > 13.f && pd < 17.f) || (std::abs(py) < 2 && pd < 17.f) || (pd > 4.f && pd < 7.f)) {
                        r += 18.f; g += 10.f; b += 12.f;
                    }
                    float dl = std::sqrt((float(x) - lx) * (float(x) - lx) + (float(y) - ly) * (float(y) - ly));
                    if (dl < 34.f && dl > 27.f) { r = 226.f; g = 232.f; b = 240.f; }
                    else if (dl <= 27.f) {
                        float sh = std::clamp(1.f - dl / 27.f, 0.f, 1.f);
                        r = 14.f + 110.f * sh; g = 165.f + 70.f * sh; b = 233.f + 22.f * sh;
                    }
                    if (y % 4 == 0) { r -= 3.f; g -= 2.f; b -= 2.f; }
                } else {
                    float fy = (float(y) - beltY) / std::max(1.f, float(H) - beltY);
                    r = 232.f - 42.f * fy;
                    g = 238.f - 38.f * fy;
                    b = 246.f - 30.f * fy;
                    if ((y % 4 == 0) && ((x + (y / 4)) % 4 == 0)) { r -= 6.f; g -= 6.f; b -= 5.f; }
                    addOrb(float(x), float(y), 520.f, 410.f, 240.f, 250.f, 204.f, 21.f, 0.14f, r, g, b);
                    addOrb(float(x), float(y), 120.f, 400.f, 220.f, 56.f, 189.f, 248.f, 0.12f, r, g, b);
                }
                size_t o = (size_t(y) * W + x) * 4;
                px[o + 0] = uint8_t(std::clamp(r, 0.f, 255.f));
                px[o + 1] = uint8_t(std::clamp(g, 0.f, 255.f));
                px[o + 2] = uint8_t(std::clamp(b, 0.f, 255.f));
                px[o + 3] = 255;
            }
        }
    } else {
        // Win95 Teal (#008080) + Aqua orbs + micro-dot checker
        for (int y = 0; y < H; ++y) {
            float ty = float(y) / float(std::max(1, H - 1));
            for (int x = 0; x < W; ++x) {
                float r = 0.f;
                float g = 89.f + (128.f - 89.f) * ty;
                float b = 96.f + (128.f - 96.f) * ty;
                addOrb(float(x), float(y), 140.f, 110.f, 230.f, 22.f, 184.f, 184.f, 0.36f, r, g, b);
                addOrb(float(x), float(y), 410.f, 410.f, 260.f, 29.f, 78.f, 216.f, 0.28f, r, g, b);
                addOrb(float(x), float(y), 90.f, 420.f, 180.f, 14.f, 165.f, 164.f, 0.26f, r, g, b);
                if ((y % 2 == 0) && ((x + ((y / 2) & 1)) % 2 == 0)) {
                    r += 3.f; g += 4.f; b += 4.f;
                }
                size_t o = (size_t(y) * W + x) * 4;
                px[o + 0] = uint8_t(std::clamp(r, 0.f, 255.f));
                px[o + 1] = uint8_t(std::clamp(g, 0.f, 255.f));
                px[o + 2] = uint8_t(std::clamp(b, 0.f, 255.f));
                px[o + 3] = 255;
            }
        }
    }
    wallTex_ = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, W, H);
    if (wallTex_) {
        SDL_UpdateTexture(wallTex_, nullptr, px.data(), W * 4);
        // Keep permanently BLEND so Lima Mali-400 never hits blend-state glitches on fade transitions!
        SDL_SetTextureBlendMode(wallTex_, SDL_BLENDMODE_BLEND);
    }
}

void Gfx::drawWallpaper(Color accentOrb, float alpha) {
    uint8_t a8 = uint8_t(std::clamp(alpha, 0.f, 1.f) * 255.f);
    if (a8 == 0) return;
    if (wallTex_) {
        SDL_SetTextureAlphaMod(wallTex_, a8);
        SDL_FRect dst{0, 0, float(W), float(H)};
        SDL_RenderTexture(renderer, wallTex_, nullptr, &dst);
    } else {
        vGradient({0, 0, float(W), float(H)}, Color::hex(0x005960, a8), Color::hex(0x008080, a8));
    }
    float glowAmt = (theme_ == Theme::GameBoy) ? 0.14f : (theme_ == Theme::Tigger ? 0.22f : 0.30f);
    glow(520.f, 148.f, 210.f, 175.f, accentOrb.withAlpha(glowAmt * alpha));
}

void Gfx::drawParticles(float timeSec, Color accent, float alpha) {
    if (alpha <= 0.01f) return;
    Color base = (theme_ == Theme::GameBoy) ? Color::hex(0x306230) :
                 (theme_ == Theme::Vapor)   ? Color::lerp(Color::hex(0xFDE047), accent, 0.55f) :
                 (theme_ == Theme::Pokemon) ? Color::lerp(Color::hex(0xFACC15), Color::hex(0x38BDF8), float((uint32_t(timeSec) & 1)) * 0.1f) :
                                              Color::lerp(Color::hex(0xFFFFFF), accent, 0.60f);
    for (int i = 0; i < 24; ++i) {
        float seed = float(i) * 1.6180339f;
        float speed = 9.f + float(i % 5) * 4.5f;
        float sz = (i % 3 == 0) ? 3.f : 2.f;
        float y = float(H) - std::fmod(timeSec * speed + seed * 197.f, float(H + 16)) + 8.f;
        float xBase = std::fmod(seed * 313.f + float(i * 29), float(W - 8)) + 4.f;
        float x = xBase + std::sin(timeSec * (0.45f + float(i % 4) * 0.15f) + seed * 6.f) * 10.f;
        float edge = std::clamp(std::min(y, float(H) - y) / 48.f, 0.f, 1.f);
        float a = (0.14f + 0.18f * float((i * 7) % 5) / 4.f) * edge * alpha;
        fillRect({std::round(x), std::round(y), sz, sz}, base.withAlpha(a));
    }
}

bool Gfx::init(const std::string& assetsDir, int w, int h) {
    W = w;
    H = h;
    assetsDir_ = assetsDir;
    std::string fontsDir = assetsDir + "/fonts";
    iconsDir_ = assetsDir + "/win95";
    SDL_SetHint(SDL_HINT_VIDEO_DOUBLE_BUFFER, "1");
    SDL_SetHint(SDL_HINT_RENDER_VSYNC, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI, "0");

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS)) {
        fprintf(stderr, "ryanos: SDL_Init failed: %s\n", SDL_GetError());
        return false;
    }
    fprintf(stderr, "ryanos: video driver=%s\n", SDL_GetCurrentVideoDriver() ? SDL_GetCurrentVideoDriver() : "null");
    window = SDL_CreateWindow("ry@nOS", W, H, SDL_WINDOW_FULLSCREEN);
    if (!window) {
        fprintf(stderr, "ryanos: SDL_CreateWindow fullscreen failed: %s (retrying windowed)\n", SDL_GetError());
        window = SDL_CreateWindow("ry@nOS", W, H, 0);
        if (!window) {
            fprintf(stderr, "ryanos: SDL_CreateWindow failed: %s\n", SDL_GetError());
            return false;
        }
    }
    renderer = SDL_CreateRenderer(window, nullptr);
    if (!renderer) {
        fprintf(stderr, "ryanos: SDL_CreateRenderer failed: %s\n", SDL_GetError());
        return false;
    }
    fprintf(stderr, "ryanos: renderer=%s\n", SDL_GetRendererName(renderer) ? SDL_GetRendererName(renderer) : "null");

    SDL_SetRenderVSync(renderer, 1);
    SDL_SetRenderLogicalPresentation(renderer, W, H, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_HideCursor();

    if (!TTF_Init()) {
        fprintf(stderr, "ryanos: TTF_Init failed: %s\n", SDL_GetError());
        return false;
    }
    for (int i = 0; i < (int)FontRole::Count; ++i) {
        std::string p = fontsDir + "/" + kFonts[i].file;
        fonts_[i] = TTF_OpenFont(p.c_str(), kFonts[i].size);
        if (!fonts_[i]) {
            fprintf(stderr, "ryanos: TTF_OpenFont(%s) failed: %s\n", p.c_str(), SDL_GetError());
            return false;
        }
        TTF_SetFontHinting(fonts_[i], TTF_HINTING_NONE);
        std::string hi = fontsDir + (kFonts[i].bold ? "/NotoSansDevanagari-Bold.ttf" : "/NotoSansDevanagari-Regular.ttf");
        if (TTF_Font* fb = TTF_OpenFont(hi.c_str(), kFonts[i].size + 1.f)) {
            TTF_SetFontHinting(fb, TTF_HINTING_LIGHT);
            TTF_AddFallbackFont(fonts_[i], fb);
            fallbacks_.push_back(fb);
        } else {
            fprintf(stderr, "ryanos: Hindi fallback %s skipped: %s\n", hi.c_str(), SDL_GetError());
        }
    }

    // Smooth radial glow sprite (128x128)
    const int gs = 128;
    std::vector<uint8_t> gpx(gs * gs * 4, 255);
    for (int y = 0; y < gs; ++y) {
        for (int x = 0; x < gs; ++x) {
            float dx = (x + 0.5f - gs * 0.5f) / (gs * 0.5f);
            float dy = (y + 0.5f - gs * 0.5f) / (gs * 0.5f);
            float d = std::min(1.f, std::sqrt(dx * dx + dy * dy));
            float a = std::pow(1.f - d, 2.2f);
            gpx[(y * gs + x) * 4 + 3] = uint8_t(a * 255.f);
        }
    }
    glowTex_ = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, gs, gs);
    if (glowTex_) {
        SDL_UpdateTexture(glowTex_, nullptr, gpx.data(), gs * 4);
        SDL_SetTextureBlendMode(glowTex_, SDL_BLENDMODE_BLEND);
    }

    bakeWallpaper();

    // Pre-bake 16x16 nearest-neighbor pixel-art banana icon for top bar (1 draw call!)
    static const char* const kBanana[16] = {
        "...........OO...",
        "..........OSSO..",
        "..........OSSO..",
        ".........OYYO...",
        ".........OYLO...",
        "........OYYLO...",
        "........OYYYO...",
        ".......OYYLYO...",
        "......OYYLYO....",
        ".....OYYLYDO....",
        "....OYYYDDO.....",
        "..OOYYYDDO......",
        ".OSYYYDDO.......",
        ".OOYDDOO........",
        "..OOOO..........",
        "................",
    };
    {
        uint8_t spx[16 * 16 * 4] = {};
        for (int y = 0; y < 16; ++y) {
            for (int x = 0; x < 16; ++x) {
                Color c{0, 0, 0, 0};
                switch (kBanana[y][x]) {
                    case 'O': c = Color::hex(0x3D2508, 255); break;
                    case 'S': c = Color::hex(0x6E4218, 255); break;
                    case 'Y': c = Color::hex(0xFFD93B, 255); break;
                    case 'L': c = Color::hex(0xFFF39C, 255); break;
                    case 'D': c = Color::hex(0xE0A81E, 255); break;
                    default: break;
                }
                size_t o = size_t(y * 16 + x) * 4;
                spx[o + 0] = c.r; spx[o + 1] = c.g; spx[o + 2] = c.b; spx[o + 3] = c.a;
            }
        }
        bananaTex_ = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, 16, 16);
        if (bananaTex_) {
            SDL_UpdateTexture(bananaTex_, nullptr, spx, 16 * 4);
            SDL_SetTextureBlendMode(bananaTex_, SDL_BLENDMODE_BLEND);
            SDL_SetTextureScaleMode(bananaTex_, SDL_SCALEMODE_NEAREST);
        }
    }

    // Pre-bake 12x18 crisp retro pixel-art arrow cursor (toggled by FN button!)
    static const char* const kCursor[18] = {
        "O...........",
        "OO..........",
        "OWO.........",
        "OWWO........",
        "OWWWO.......",
        "OWWWWO......",
        "OWWWWWO.....",
        "OWWWWWWO....",
        "OWWWWWWWO...",
        "OWWWWWWWWO..",
        "OWWWWOOOOO..",
        "OWWWO.......",
        "OW.OWO......",
        "O..OWO......",
        "....OWO.....",
        "....OWO.....",
        ".....OO.....",
        "............",
    };
    {
        uint8_t cpx[12 * 18 * 4] = {};
        for (int y = 0; y < 18; ++y) {
            for (int x = 0; x < 12; ++x) {
                Color c{0, 0, 0, 0};
                if (kCursor[y][x] == 'O') c = Color::hex(0x0B1018, 255);
                else if (kCursor[y][x] == 'W') c = Color::hex(0xFFFFFF, 255);
                size_t o = size_t(y * 12 + x) * 4;
                cpx[o + 0] = c.r; cpx[o + 1] = c.g; cpx[o + 2] = c.b; cpx[o + 3] = c.a;
            }
        }
        cursorTex_ = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, 12, 18);
        if (cursorTex_) {
            SDL_UpdateTexture(cursorTex_, nullptr, cpx, 12 * 4);
            SDL_SetTextureBlendMode(cursorTex_, SDL_BLENDMODE_BLEND);
            SDL_SetTextureScaleMode(cursorTex_, SDL_SCALEMODE_NEAREST);
        }
    }

    quitWorker_ = false;
    worker_ = std::thread(&Gfx::artWorker, this);
    return true;
}

void Gfx::shutdown() {
    {
        std::lock_guard<std::mutex> lk(mtx_);
        quitWorker_ = true;
        jobs_.clear();
    }
    cv_.notify_all();
    if (worker_.joinable()) worker_.join();

    for (auto& [k, a] : arts_)
        if (a.tex) SDL_DestroyTexture(a.tex);
    arts_.clear();
    for (auto& [k, t] : texts_)
        if (t.tex) SDL_DestroyTexture(t.tex);
    texts_.clear();
    for (auto& [k, ic] : icons_)
        if (ic) SDL_DestroyTexture(ic);
    icons_.clear();
    if (wallTex_) SDL_DestroyTexture(wallTex_), wallTex_ = nullptr;
    if (glowTex_) SDL_DestroyTexture(glowTex_), glowTex_ = nullptr;
    if (bananaTex_) SDL_DestroyTexture(bananaTex_), bananaTex_ = nullptr;
    if (cursorTex_) SDL_DestroyTexture(cursorTex_), cursorTex_ = nullptr;
    for (auto& f : fonts_)
        if (f) TTF_CloseFont(f), f = nullptr;
    for (auto& f : fallbacks_)
        if (f) TTF_CloseFont(f);
    fallbacks_.clear();

    if (renderer) SDL_DestroyRenderer(renderer), renderer = nullptr;
    if (window) SDL_DestroyWindow(window), window = nullptr;
    TTF_Quit();
    SDL_Quit();
}

void Gfx::beginFrame(float dt) {
    ++frame;
    pumpArt(dt);
    // Reset stale clip rect and blend mode every frame (prevents Lima Mali-400 teal glitch after failed game launch!)
    clips_.clear();
    SDL_SetRenderClipRect(renderer, nullptr);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    Color bg = (theme_ == Theme::GameBoy)  ? Color::hex(0x7D9B14) :
               (theme_ == Theme::Vapor)    ? Color::hex(0x1A0A35) :
               (theme_ == Theme::Midnight) ? Color::hex(0x070B16) :
               (theme_ == Theme::Pokemon)  ? Color::hex(0x8E1420) :
                                             Color::hex(0x005960);
    SDL_SetRenderDrawColor(renderer, bg.r, bg.g, bg.b, 255);
    SDL_RenderClear(renderer);
}

void Gfx::endFrame() {
    SDL_RenderPresent(renderer);
    if (texts_.size() > 600) {
        for (auto it = texts_.begin(); it != texts_.end();) {
            if (frame - it->second.used > 180) {
                if (it->second.tex) SDL_DestroyTexture(it->second.tex);
                it = texts_.erase(it);
            } else ++it;
        }
    }
}

void Gfx::fillRect(Rect r, Color c) {
    if (c.a == 0 || r.w <= 0 || r.h <= 0) return;
    SDL_FRect fr{r.x, r.y, r.w, r.h};
    SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
    SDL_RenderFillRect(renderer, &fr);
}

void Gfx::vGradient(Rect r, Color top, Color bot) {
    roundGradV(r, 0.f, top, bot, false, false);
}

void Gfx::hGradient(Rect r, Color left, Color right) {
    roundGradH(r, 0.f, left, right, false, false);
}

void Gfx::renderRoundedFan(SDL_Texture* tex, Rect r, float radius, bool roundTop, bool roundBot,
                           Color cL, Color cR, bool vertical, float u0, float v0, float u1, float v1, bool aaSkirt) {
    if (r.w <= 0.f || r.h <= 0.f) return;
    int segs = radius >= 12.f ? 10 : radius >= 6.f ? 7 : 5;
    buildRoundedPerimeter(r, radius, roundTop, roundBot, segs, tmpPerim_);
    int n = int(tmpPerim_.size());
    if (n < 3) return;

    auto colorAt = [&](float u, float v) -> SDL_FColor {
        float t = vertical ? v : u;
        Color c = Color::lerp(cL, cR, t);
        return {c.r / 255.f, c.g / 255.f, c.b / 255.f, c.a / 255.f};
    };

    float cx = r.x + r.w * 0.5f;
    float cy = r.y + r.h * 0.5f;
    std::vector<SDL_Vertex> verts;
    std::vector<int> indices;
    verts.reserve(size_t(n) * (aaSkirt ? 2 : 1) + 1);
    indices.reserve(size_t(n) * (aaSkirt ? 9 : 3));

    // Center vertex (index 0)
    verts.push_back({{cx, cy}, colorAt(0.5f, 0.5f), {(u0 + u1) * 0.5f, (v0 + v1) * 0.5f}});
    for (int i = 0; i < n; ++i) {
        const auto& p = tmpPerim_[i];
        verts.push_back({{p.x, p.y}, colorAt(p.u, p.v), {u0 + (u1 - u0) * p.u, v0 + (v1 - v0) * p.v}});
    }
    for (int i = 0; i < n; ++i) {
        int a = 1 + i;
        int b = 1 + ((i + 1) % n);
        indices.push_back(0);
        indices.push_back(a);
        indices.push_back(b);
    }

    // 1.0px true-normal feathered AA skirt (crisp even on wide pills, zero seam bleed on flat edges!)
    if (aaSkirt && radius > 0.5f) {
        computeOutwardNormals(tmpPerim_, tmpNormals_);
        int base = 1 + n;
        for (int i = 0; i < n; ++i) {
            const auto& p = tmpPerim_[i];
            const auto& nm = tmpNormals_[i];
            bool flatTopSeam = !roundTop && (p.y <= r.y + 0.5f);
            bool flatBotSeam = !roundBot && (p.y >= r.y + r.h - 0.5f);
            float ext = (flatTopSeam || flatBotSeam) ? 0.f : 1.0f;
            float ox = p.x + nm.x * ext;
            float oy = p.y + nm.y * ext;
            SDL_FColor col = colorAt(p.u, p.v);
            col.a = ext > 0.f ? 0.f : col.a;
            verts.push_back({{ox, oy}, col, {u0 + (u1 - u0) * p.u, v0 + (v1 - v0) * p.v}});
        }
        for (int i = 0; i < n; ++i) {
            int i0 = 1 + i, i1 = 1 + ((i + 1) % n);
            int o0 = base + i, o1 = base + ((i + 1) % n);
            indices.push_back(i0); indices.push_back(o0); indices.push_back(i1);
            indices.push_back(i1); indices.push_back(o0); indices.push_back(o1);
        }
    }

    SDL_RenderGeometry(renderer, tex, verts.data(), int(verts.size()), indices.data(), int(indices.size()));
}

void Gfx::roundRect(Rect r, float radius, Color c, bool roundTop, bool roundBot) {
    if (c.a == 0 || r.w <= 0.f || r.h <= 0.f) return;
    renderRoundedFan(nullptr, r, radius, roundTop, roundBot, c, c, false, 0.f, 0.f, 1.f, 1.f, true);
}

void Gfx::roundGradH(Rect r, float radius, Color left, Color right, bool roundTop, bool roundBot) {
    if ((left.a == 0 && right.a == 0) || r.w <= 0.f || r.h <= 0.f) return;
    renderRoundedFan(nullptr, r, radius, roundTop, roundBot, left, right, false, 0.f, 0.f, 1.f, 1.f, true);
}

void Gfx::roundGradV(Rect r, float radius, Color top, Color bot, bool roundTop, bool roundBot) {
    if ((top.a == 0 && bot.a == 0) || r.w <= 0.f || r.h <= 0.f) return;
    renderRoundedFan(nullptr, r, radius, roundTop, roundBot, top, bot, true, 0.f, 0.f, 1.f, 1.f, true);
}

void Gfx::roundBorder(Rect r, float radius, float thickness, Color c, bool roundTop, bool roundBot) {
    if (c.a == 0 || r.w <= 2.f || r.h <= 2.f || thickness <= 0.f) return;
    int segs = radius >= 12.f ? 10 : radius >= 6.f ? 7 : 5;
    std::vector<RoundVert> outer, inner;
    buildRoundedPerimeter(r, radius, roundTop, roundBot, segs, outer);
    Rect ri{r.x + thickness, r.y + thickness, r.w - thickness * 2.f, r.h - thickness * 2.f};
    float ir = std::max(0.f, radius - thickness);
    buildRoundedPerimeter(ri, ir, roundTop, roundBot, segs, inner);
    int n = int(std::min(outer.size(), inner.size()));
    if (n < 3) return;

    SDL_FColor fc{c.r / 255.f, c.g / 255.f, c.b / 255.f, c.a / 255.f};
    SDL_FColor fc0{fc.r, fc.g, fc.b, 0.f};
    computeOutwardNormals(outer, tmpNormals_);
    // 3 rings (inner-aa, solid ring, outer-aa) along exact outward normals for crisp borders!
    std::vector<SDL_Vertex> verts;
    std::vector<int> idx;
    verts.reserve(size_t(n) * 4);
    idx.reserve(size_t(n) * 18);
    for (int i = 0; i < n; ++i) {
        const auto& po = outer[i];
        const auto& pi = inner[i];
        const auto& nm = tmpNormals_[i];
        float nx = nm.x * 0.7f;
        float ny = nm.y * 0.7f;
        verts.push_back({{pi.x - nx, pi.y - ny}, fc0, {0, 0}});
        verts.push_back({{pi.x, pi.y}, fc, {0, 0}});
        verts.push_back({{po.x, po.y}, fc, {0, 0}});
        verts.push_back({{po.x + nx, po.y + ny}, fc0, {0, 0}});
    }
    for (int i = 0; i < n; ++i) {
        int a = i * 4, b = ((i + 1) % n) * 4;
        for (int k = 0; k < 3; ++k) {
            idx.push_back(a + k); idx.push_back(b + k); idx.push_back(a + k + 1);
            idx.push_back(a + k + 1); idx.push_back(b + k); idx.push_back(b + k + 1);
        }
    }
    SDL_RenderGeometry(renderer, nullptr, verts.data(), int(verts.size()), idx.data(), int(idx.size()));
}

void Gfx::win95Flag(float x, float y, float size) {
    float half = std::floor(size * 0.44f);
    float gap = std::max(1.f, std::floor(size * 0.12f));
    fillRect({x, y, half, half}, Color::hex(0xF25022));
    fillRect({x + half + gap, y, half, half}, Color::hex(0x7FBA00));
    fillRect({x, y + half + gap, half, half}, Color::hex(0x00A4EF));
    fillRect({x + half + gap, y + half + gap, half, half}, Color::hex(0xFFB900));
}

void Gfx::pixelBanana(float x, float y, float size) {
    if (!bananaTex_) return;
    SDL_FRect dst{std::round(x), std::round(y), std::round(size), std::round(size)};
    SDL_RenderTexture(renderer, bananaTex_, nullptr, &dst);
}

void Gfx::pixelCursor(float x, float y, Color accent, bool hovered) {
    if (hovered) glow(x + 2.f, y + 2.f, 16.f, 16.f, accent.withAlpha(0.55f));
    if (!cursorTex_) return;
    // Drop shadow
    SDL_SetTextureColorMod(cursorTex_, 0, 0, 0);
    SDL_SetTextureAlphaMod(cursorTex_, 120);
    SDL_FRect sh{std::round(x + 2.f), std::round(y + 2.f), 18.f, 27.f};
    SDL_RenderTexture(renderer, cursorTex_, nullptr, &sh);
    // Crisp arrow body (subtle golden/accent tint when hovering interactive controls!)
    Color tint = hovered ? Color::lerp(Color::hex(0xFFFFFF), accent, 0.25f) : Color::hex(0xFFFFFF);
    SDL_SetTextureColorMod(cursorTex_, tint.r, tint.g, tint.b);
    SDL_SetTextureAlphaMod(cursorTex_, 255);
    SDL_FRect dst{std::round(x), std::round(y), 18.f, 27.f};
    SDL_RenderTexture(renderer, cursorTex_, nullptr, &dst);
    // Mini Poke Ball dot charm on the Pokemon theme!
    if (theme_ == Theme::Pokemon) {
        roundRect({std::round(x + 12.f), std::round(y + 18.f), 8.f, 8.f}, 4.f, Color::hex(0x0B1018));
        fillRect({std::round(x + 13.f), std::round(y + 19.f), 6.f, 3.f}, Color::hex(0xEF4444));
        fillRect({std::round(x + 13.f), std::round(y + 22.f), 6.f, 3.f}, Color::hex(0xFFFFFF));
        fillRect({std::round(x + 15.f), std::round(y + 21.f), 2.f, 2.f}, Color::hex(0x0B1018));
    }
}

void Gfx::pokeBall(float cx, float cy, float r, float alpha) {
    uint8_t a = uint8_t(std::clamp(alpha, 0.f, 1.f) * 255.f);
    if (a == 0 || r < 2.f) return;
    roundRect({cx - r, cy - r, r * 2.f, r * 2.f}, r, Color::hex(0x0F172A, a));
    float ir = std::max(1.f, r - 1.3f);
    roundRect({cx - ir, cy - ir, ir * 2.f, ir}, ir, Color::hex(0xEF4444, a), true, false);
    roundRect({cx - ir, cy, ir * 2.f, ir}, ir, Color::hex(0xF8FAFC, a), false, true);
    float band = std::max(1.5f, r * 0.24f);
    fillRect({cx - r + 0.6f, cy - band * 0.5f, (r - 0.6f) * 2.f, band}, Color::hex(0x0F172A, a));
    float br = std::max(2.f, r * 0.36f);
    roundRect({cx - br, cy - br, br * 2.f, br * 2.f}, br, Color::hex(0x0F172A, a));
    float wi = std::max(1.f, br * 0.56f);
    roundRect({cx - wi, cy - wi, wi * 2.f, wi * 2.f}, wi, Color::hex(0xFFFFFF, a));
}

void Gfx::pokedexLeds(float x, float cy, float alpha) {
    uint8_t a = uint8_t(std::clamp(alpha, 0.f, 1.f) * 255.f);
    roundRect({x, cy - 7.f, 14.f, 14.f}, 7.f, Color::hex(0xF8FAFC, a));
    roundRect({x + 1.5f, cy - 5.5f, 11.f, 11.f}, 5.5f, Color::hex(0x0EA5E9, a));
    roundRect({x + 3.f, cy - 4.f, 4.f, 4.f}, 2.f, Color::hex(0xBAE6FD, a));
    roundRect({x + 18.f, cy - 3.2f, 6.4f, 6.4f}, 3.2f, Color::hex(0xFB7185, a));
    roundRect({x + 26.5f, cy - 3.2f, 6.4f, 6.4f}, 3.2f, Color::hex(0xFACC15, a));
    roundRect({x + 35.f, cy - 3.2f, 6.4f, 6.4f}, 3.2f, Color::hex(0x4ADE80, a));
}

void Gfx::appleDots(float x, float cy, float alpha) {
    if (theme_ == Theme::Pokemon) { pokedexLeds(x - 2.f, cy, alpha); return; }
    float r = 4.2f;
    roundRect({x, cy - r, r * 2, r * 2}, r, Color::hex(0xFF5F57, uint8_t(255 * alpha)));
    roundRect({x + 13.f, cy - r, r * 2, r * 2}, r, Color::hex(0xFEBC2E, uint8_t(255 * alpha)));
    roundRect({x + 26.f, cy - r, r * 2, r * 2}, r, Color::hex(0x28C840, uint8_t(255 * alpha)));
}

void Gfx::pixelIcon(const std::string& file, Rect dst, float alpha) {
    if (file.empty() || alpha <= 0.01f) return;
    auto it = icons_.find(file);
    if (it == icons_.end()) {
        SDL_Texture* t = nullptr;
        std::string full = iconsDir_ + "/" + file;
        int iw = 0, ih = 0, ch = 0;
        unsigned char* px = stbi_load(full.c_str(), &iw, &ih, &ch, 4);
        if (px && iw > 0 && ih > 0) {
            t = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, iw, ih);
            if (t) {
                SDL_UpdateTexture(t, nullptr, px, iw * 4);
                SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
                SDL_SetTextureScaleMode(t, SDL_SCALEMODE_NEAREST);
            }
        }
        if (px) stbi_image_free(px);
        it = icons_.emplace(file, t).first;
    }
    if (!it->second) return;
    SDL_SetTextureAlphaMod(it->second, uint8_t(std::clamp(alpha, 0.f, 1.f) * 255.f));
    SDL_FRect fr{std::round(dst.x), std::round(dst.y), std::round(dst.w), std::round(dst.h)};
    SDL_RenderTexture(renderer, it->second, nullptr, &fr);
}

void Gfx::glow(float cx, float cy, float rx, float ry, Color c) {
    if (!glowTex_ || c.a == 0) return;
    SDL_SetTextureColorMod(glowTex_, c.r, c.g, c.b);
    SDL_SetTextureAlphaMod(glowTex_, c.a);
    SDL_FRect dst{cx - rx, cy - ry, rx * 2.f, ry * 2.f};
    SDL_RenderTexture(renderer, glowTex_, nullptr, &dst);
}

void Gfx::image(SDL_Texture* tex, Rect dst, float alpha, bool cover, int texW, int texH) {
    if (!tex || alpha <= 0.01f) return;
    if (texW <= 0 || texH <= 0) {
        float fw = 0, fh = 0;
        SDL_GetTextureSize(tex, &fw, &fh);
        texW = int(fw); texH = int(fh);
    }
    if (texW <= 0 || texH <= 0) return;
    SDL_FRect src{0, 0, float(texW), float(texH)};
    SDL_FRect fr{dst.x, dst.y, dst.w, dst.h};
    if (cover) {
        float ta = float(texW) / float(texH), da = dst.w / dst.h;
        if (ta > da) { float nw = texH * da; src.x = (texW - nw) * 0.5f; src.w = nw; }
        else { float nh = texW / da; src.y = (texH - nh) * 0.5f; src.h = nh; }
    }
    SDL_SetTextureAlphaMod(tex, uint8_t(std::clamp(alpha, 0.f, 1.f) * 255.f));
    SDL_RenderTexture(renderer, tex, &src, &fr);
}

void Gfx::imageRounded(SDL_Texture* tex, Rect dst, float radius, float alpha, int texW, int texH) {
    if (!tex || alpha <= 0.01f || dst.w <= 0.f || dst.h <= 0.f) return;
    if (texW <= 0 || texH <= 0) {
        float fw = 0, fh = 0;
        SDL_GetTextureSize(tex, &fw, &fh);
        texW = int(fw); texH = int(fh);
    }
    if (texW <= 0 || texH <= 0) return;
    float u0 = 0.f, v0 = 0.f, u1 = 1.f, v1 = 1.f;
    float ta = float(texW) / float(texH), da = dst.w / dst.h;
    if (ta > da) {
        float nw = (texH * da) / float(texW);
        u0 = (1.f - nw) * 0.5f; u1 = 1.f - u0;
    } else {
        float nh = (texW / da) / float(texH);
        v0 = (1.f - nh) * 0.5f; v1 = 1.f - v0;
    }
    // True anti-aliased UV-mapped rounded corners — ZERO square bleed!
    SDL_SetTextureColorMod(tex, 255, 255, 255);
    SDL_SetTextureAlphaMod(tex, 255);
    Color c{255, 255, 255, uint8_t(std::clamp(alpha, 0.f, 1.f) * 255.f)};
    renderRoundedFan(tex, dst, radius, true, true, c, c, false, u0, v0, u1, v1, true);
}

void Gfx::imageContainRounded(SDL_Texture* tex, Rect frame, float radius, float alpha,
                              int texW, int texH, float pad, bool ambientBg) {
    if (!tex || alpha <= 0.01f || frame.w <= 0.f || frame.h <= 0.f) return;
    if (texW <= 0 || texH <= 0) {
        float fw = 0, fh = 0;
        SDL_GetTextureSize(tex, &fw, &fh);
        texW = int(fw); texH = int(fh);
    }
    if (texW <= 0 || texH <= 0) return;
    if (ambientBg) {
        imageRounded(tex, frame, radius, alpha * 0.24f, texW, texH);
    }
    float aw = std::max(1.f, frame.w - pad * 2.f);
    float ah = std::max(1.f, frame.h - pad * 2.f);
    float ta = float(texW) / float(texH);
    float da = aw / ah;
    float fw = aw, fh = ah;
    if (ta > da) fh = aw / ta;
    else fw = ah * ta;
    Rect fit{frame.x + (frame.w - fw) * 0.5f, frame.y + (frame.h - fh) * 0.5f, fw, fh};
    SDL_SetTextureColorMod(tex, 255, 255, 255);
    SDL_SetTextureAlphaMod(tex, 255);
    Color c{255, 255, 255, uint8_t(std::clamp(alpha, 0.f, 1.f) * 255.f)};
    renderRoundedFan(tex, fit, std::min(radius, 8.f), true, true, c, c, false, 0.f, 0.f, 1.f, 1.f, true);
}

void Gfx::pushClip(Rect r) {
    SDL_Rect nr{int(std::floor(r.x)), int(std::floor(r.y)), int(std::ceil(r.w)), int(std::ceil(r.h))};
    if (!clips_.empty()) {
        SDL_Rect inter{};
        SDL_GetRectIntersection(&clips_.back(), &nr, &inter);
        nr = inter;
    }
    clips_.push_back(nr);
    SDL_SetRenderClipRect(renderer, &nr);
}

void Gfx::popClip() {
    if (!clips_.empty()) clips_.pop_back();
    if (clips_.empty()) SDL_SetRenderClipRect(renderer, nullptr);
    else SDL_SetRenderClipRect(renderer, &clips_.back());
}

float Gfx::lineH(FontRole role) {
    TTF_Font* f = fonts_[(int)role];
    return f ? float(TTF_GetFontHeight(f)) : 12.f;
}

float Gfx::measure(FontRole role, const std::string& s) {
    if (s.empty()) return 0.f;
    TTF_Font* f = fonts_[(int)role];
    int w = 0, h = 0;
    if (!f || !TTF_GetStringSize(f, s.c_str(), s.size(), &w, &h)) return 0.f;
    return float(w);
}

std::string Gfx::ellipsize(FontRole role, const std::string& s, float maxW) {
    if (maxW <= 0 || measure(role, s) <= maxW) return s;
    std::string cur = s;
    while (!cur.empty() && measure(role, cur + "..") > maxW) {
        // Pop one complete UTF-8 codepoint (never leave stray multi-byte lead byte!)
        uint8_t b = 0;
        do {
            b = uint8_t(cur.back());
            cur.pop_back();
        } while (!cur.empty() && (b & 0xC0) == 0x80);
    }
    return cur.empty() ? "" : cur + "..";
}

Gfx::CachedText& Gfx::cacheText(FontRole role, const std::string& s) {
    std::string key;
    key.reserve(s.size() + 2);
    key.push_back(char('0' + int(role)));
    key.push_back(':');
    key += s;
    auto it = texts_.find(key);
    if (it != texts_.end()) {
        it->second.used = frame;
        return it->second;
    }
    CachedText ct;
    ct.used = frame;
    if (!s.empty() && fonts_[(int)role]) {
        SDL_Surface* surf = TTF_RenderText_Blended(fonts_[(int)role], s.c_str(), s.size(), {255, 255, 255, 255});
        if (surf) {
            ct.w = surf->w; ct.h = surf->h;
            ct.tex = SDL_CreateTextureFromSurface(renderer, surf);
            if (ct.tex) SDL_SetTextureBlendMode(ct.tex, SDL_BLENDMODE_BLEND);
            SDL_DestroySurface(surf);
        }
    }
    return texts_.emplace(std::move(key), ct).first->second;
}

float Gfx::text(FontRole role, const std::string& s, float x, float y, Color c, float maxW, int align) {
    if (s.empty() || c.a == 0) return 0.f;
    std::string fit = maxW > 0 ? ellipsize(role, s, maxW) : s;
    if (fit.empty()) return 0.f;
    CachedText& ct = cacheText(role, fit);
    if (!ct.tex) return 0.f;
    float dx = x;
    if (align == 1) dx = std::round(x - ct.w * 0.5f);
    else if (align == 2) dx = std::round(x - ct.w);
    SDL_SetTextureColorMod(ct.tex, c.r, c.g, c.b);
    SDL_SetTextureAlphaMod(ct.tex, c.a);
    SDL_FRect dst{dx, std::round(y), float(ct.w), float(ct.h)};
    SDL_RenderTexture(renderer, ct.tex, nullptr, &dst);
    return float(ct.w);
}

void Gfx::artWorker() {
    while (true) {
        ArtJob job;
        {
            std::unique_lock<std::mutex> lk(mtx_);
            cv_.wait(lk, [&] { return quitWorker_ || !jobs_.empty(); });
            if (quitWorker_) return;
            job = std::move(jobs_.front());
            jobs_.pop_front();
        }
        ArtDecoded out;
        out.path = job.path;
        int w = 0, h = 0, ch = 0;
        unsigned char* data = stbi_load(job.path.c_str(), &w, &h, &ch, 4);
        if (data && w > 0 && h > 0) {
            const int maxSide = 448;
            if (w > maxSide || h > maxSide) {
                float s = float(maxSide) / float(std::max(w, h));
                int nw = std::max(1, int(w * s)), nh = std::max(1, int(h * s));
                out.px.resize(size_t(nw) * nh * 4);
                // Crisp bilinear 2x2 downscale instead of chunky nearest-neighbor!
                for (int y = 0; y < nh; ++y) {
                    float gy = (float(y) + 0.5f) * float(h) / float(nh) - 0.5f;
                    int y0 = std::clamp(int(gy), 0, h - 1), y1 = std::min(h - 1, y0 + 1);
                    float fy = std::clamp(gy - y0, 0.f, 1.f);
                    for (int x = 0; x < nw; ++x) {
                        float gx = (float(x) + 0.5f) * float(w) / float(nw) - 0.5f;
                        int x0 = std::clamp(int(gx), 0, w - 1), x1 = std::min(w - 1, x0 + 1);
                        float fx = std::clamp(gx - x0, 0.f, 1.f);
                        const uint8_t* p00 = &data[(y0 * w + x0) * 4];
                        const uint8_t* p10 = &data[(y0 * w + x1) * 4];
                        const uint8_t* p01 = &data[(y1 * w + x0) * 4];
                        const uint8_t* p11 = &data[(y1 * w + x1) * 4];
                        for (int c = 0; c < 4; ++c) {
                            float top = p00[c] + (p10[c] - p00[c]) * fx;
                            float bot = p01[c] + (p11[c] - p01[c]) * fx;
                            out.px[(size_t(y) * nw + x) * 4 + c] = uint8_t(top + (bot - top) * fy);
                        }
                    }
                }
                out.w = nw; out.h = nh;
            } else {
                out.px.assign(data, data + size_t(w) * h * 4);
                out.w = w; out.h = h;
            }
            out.ok = true;
        }
        if (data) stbi_image_free(data);
        {
            std::lock_guard<std::mutex> lk(mtx_);
            // Keep job.path in inflight_ until pumpArt() actually consumes decoded_!
            // Prevents duplicate decode jobs and VRAM texture leaks during fast scrolling.
            decoded_.push_back(std::move(out));
        }
    }
}

void Gfx::pumpArt(float dt) {
    ArtDecoded d;
    bool have = false;
    {
        std::lock_guard<std::mutex> lk(mtx_);
        if (!decoded_.empty()) {
            d = std::move(decoded_.front());
            decoded_.erase(decoded_.begin());
            inflight_.erase(d.path);
            have = true;
        }
    }
    // Upload at most 1 decoded cover per frame so scrolling never hitches on Cortex-A7!
    if (have) {
        ArtTex& a = arts_[d.path];
        if (a.tex) { SDL_DestroyTexture(a.tex); a.tex = nullptr; }
        a.used = frame;
        a.failed = false;
        if (d.ok && !d.px.empty()) {
            a.tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, d.w, d.h);
            if (a.tex) {
                SDL_UpdateTexture(a.tex, nullptr, d.px.data(), d.w * 4);
                SDL_SetTextureBlendMode(a.tex, SDL_BLENDMODE_BLEND);
                SDL_SetTextureScaleMode(a.tex, SDL_SCALEMODE_LINEAR);
                a.w = d.w; a.h = d.h; a.ready = 0.05f;
            } else a.failed = true;
        } else a.failed = true;
    }
    for (auto& [k, a] : arts_) {
        if (a.tex && a.ready < 1.f) a.ready = std::min(1.f, a.ready + dt * 5.5f);
    }
    if (arts_.size() > 48) {
        std::string oldest;
        uint64_t best = UINT64_MAX;
        for (auto& [k, a] : arts_) {
            if (a.used < best) { best = a.used; oldest = k; }
        }
        if (!oldest.empty()) {
            if (arts_[oldest].tex) SDL_DestroyTexture(arts_[oldest].tex);
            arts_.erase(oldest);
        }
    }
}

void Gfx::prefetchArt(const std::string& path, bool highPriority) {
    if (path.empty()) return;
    auto it = arts_.find(path);
    if (it != arts_.end()) { it->second.used = frame; return; }
    std::lock_guard<std::mutex> lk(mtx_);
    if (inflight_.count(path)) return;
    if (!highPriority && jobs_.size() >= 16) return;
    if (highPriority && jobs_.size() >= 16) {
        inflight_.erase(jobs_.back().path);
        jobs_.pop_back();
    }
    inflight_.insert(path);
    if (highPriority) jobs_.push_front({path});
    else jobs_.push_back({path});
    cv_.notify_one();
}

const ArtTex* Gfx::getArt(const std::string& path, bool highPriority) {
    if (path.empty()) return nullptr;
    auto it = arts_.find(path);
    if (it == arts_.end()) {
        prefetchArt(path, highPriority);
        return nullptr;
    }
    it->second.used = frame;
    if (it->second.failed || !it->second.tex) return nullptr;
    return &it->second;
}

}  // namespace ryan
