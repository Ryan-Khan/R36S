#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace ryan {

struct Color {
    uint8_t r = 255, g = 255, b = 255, a = 255;
    static constexpr Color hex(uint32_t rgb, uint8_t alpha = 255) {
        return {uint8_t((rgb >> 16) & 0xff), uint8_t((rgb >> 8) & 0xff), uint8_t(rgb & 0xff), alpha};
    }
    Color withAlpha(float f) const {
        return {r, g, b, uint8_t(std::clamp(f, 0.f, 1.f) * a)};
    }
    static Color lerp(Color x, Color y, float t) {
        t = std::clamp(t, 0.f, 1.f);
        return {
            uint8_t(x.r + (y.r - x.r) * t),
            uint8_t(x.g + (y.g - x.g) * t),
            uint8_t(x.b + (y.b - x.b) * t),
            uint8_t(x.a + (y.a - x.a) * t),
        };
    }
};

struct Rect {
    float x = 0, y = 0, w = 0, h = 0;
};

// Smooth frame-rate-independent damped spring (no jitter, no overshoot)
struct Smooth {
    float value = 0.f;
    float target = 0.f;
    float vel = 0.f;
    float speed = 13.f;
    void set(float v) { value = target = v; vel = 0.f; }
    void go(float t, float spd = 13.f) {
        target = t;
        speed = spd;
    }
    bool step(float dt) {
        dt = std::clamp(dt, 0.f, 0.033f);
        float diff = target - value;
        if (std::fabs(diff) < 0.001f && std::fabs(vel) < 0.01f) {
            value = target;
            vel = 0.f;
            return false;
        }
        // Critically damped spring: omega = speed, exact smooth settle with zero overshoot
        float w = speed;
        float x = value - target;
        float expTerm = std::exp(-w * dt);
        float temp = (vel + w * x) * dt;
        vel = (vel - w * temp) * expTerm;
        value = target + (x + temp) * expTerm;
        if (std::fabs(target - value) < 0.001f && std::fabs(vel) < 0.01f) {
            value = target;
            vel = 0.f;
        }
        return true;
    }
    bool moving() const { return std::fabs(target - value) >= 0.001f || std::fabs(vel) >= 0.01f; }
};

struct Game {
    std::string id;
    std::string title;
    std::string console;     // Canonical display name
    std::string tag;         // Short pill label: PS1, DC, NDS, GBA, DOS...
    std::string romPath;
    std::string artPath;
    std::string desc;
    std::string cmd;         // Ready-to-run shell command
    uint32_t accent = 0x38BDF8;
    bool favorite = false;
    bool terminal = false;
    int launches = 0;
    int64_t lastPlayed = 0;
    int totalSecs = 0;
};

struct ConsoleBucket {
    std::string key;
    std::string name;        // Short rail name
    std::string fullName;    // Hero pill label
    std::string tag;         // 2-4 char badge
    std::string dirHint;     // e.g. HOME/roms/gba
    uint32_t accent = 0x38BDF8;
    bool isVirtual = false;  // Continue / Favorites / All Games
    std::vector<int> games;  // indices into Catalog::games
    int cursor = 0;
};

enum class Action {
    None, Up, Down, Left, Right, Confirm, Back, X, Y, L1, R1, L2, R2, Start, Select, Fn,
    DockLeft, DockRight, DockUp, DockDown
};

enum class Theme { Teal = 0, Tigger, Midnight, Vapor, GameBoy, Pokemon, Count };

inline const char* themeName(Theme t) {
    switch (t) {
        case Theme::Teal:     return "Win95 Teal";
        case Theme::Tigger:   return "Tigger LiMac";
        case Theme::Midnight: return "Midnight Glass";
        case Theme::Vapor:    return "Vapor Sunset";
        case Theme::GameBoy:  return "Game Boy";
        case Theme::Pokemon:  return "Pokemon Dex";
        default:              return "Win95 Teal";
    }
}

inline std::string lowerStr(std::string s) {
    for (char& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

inline std::string trimStr(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace((unsigned char)s[a])) ++a;
    while (b > a && std::isspace((unsigned char)s[b - 1])) --b;
    return s.substr(a, b - a);
}

inline uint32_t consoleAccent(const std::string& name) {
    std::string l = lowerStr(name);
    if (l.find("continue") != std::string::npos) return 0x38BDF8;
    if (l.find("favorite") != std::string::npos) return 0xFBBF24;
    if (l.find("all games") != std::string::npos) return 0x22D3EE;
    if (l.find("playstation") != std::string::npos || l.find("ps1") != std::string::npos) return 0x3B82F6;
    if (l.find("psp") != std::string::npos) return 0x818CF8;
    if (l.find("dreamcast") != std::string::npos) return 0xFF6B35;
    if (l.find("nintendo ds") != std::string::npos || l == "nds") return 0x22D3EE;
    if (l.find("nintendo 64") != std::string::npos || l == "n64") return 0x34D399;
    if (l.find("advance") != std::string::npos || l == "gba") return 0xA78BFA;
    if (l.find("color") != std::string::npos || l == "gbc") return 0x4ADE80;
    if (l.find("game boy") != std::string::npos || l == "gb") return 0xA3E635;
    if (l.find("super nintendo") != std::string::npos || l.find("super famicom") != std::string::npos || l == "snes") return 0xC084FC;
    if (l.find("famicom") != std::string::npos || l.find("nintendo entertainment") != std::string::npos || l == "nes") return 0xF87171;
    if (l.find("genesis") != std::string::npos || l.find("mega") != std::string::npos) return 0x60A5FA;
    if (l.find("game gear") != std::string::npos || l.find("master") != std::string::npos) return 0x2DD4BF;
    if (l.find("neo geo") != std::string::npos) return 0xFBBF24;
    if (l.find("cps") != std::string::npos || l.find("mame") != std::string::npos || l.find("arcade") != std::string::npos || l.find("fbneo") != std::string::npos) return 0xF472B6;
    if (l.find("pc engine") != std::string::npos) return 0x06B6D4;
    if (l.find("dos") != std::string::npos) return 0x10B981;
    if (l.find("ecwolf") != std::string::npos || l.find("wolf") != std::string::npos) return 0xEF4444;
    if (l.find("atari 2600") != std::string::npos) return 0xF97316;
    if (l.find("atari 5200") != std::string::npos) return 0xFB923C;
    if (l.find("atari 7800") != std::string::npos || l.find("7800") != std::string::npos) return 0xEA580C;
    if (l.find("lynx") != std::string::npos) return 0xF59E0B;
    if (l.find("commodore") != std::string::npos || l == "c64") return 0x3B82F6;
    if (l.find("amiga") != std::string::npos) return 0x8B5CF6;
    if (l.find("spectrum") != std::string::npos) return 0xEC4899;
    if (l.find("amstrad") != std::string::npos) return 0x14B8A6;
    if (l.find("msx") != std::string::npos) return 0x0EA5E9;
    if (l.find("coleco") != std::string::npos) return 0x84CC16;
    if (l.find("x68000") != std::string::npos) return 0xA855F7;
    if (l.find("scumm") != std::string::npos) return 0x22C55E;
    if (l.find("tic-80") != std::string::npos || l.find("tic80") != std::string::npos) return 0x06B6D4;
    if (l.find("easyrpg") != std::string::npos) return 0xF43F5E;
    if (l.find("cave story") != std::string::npos) return 0x38BDF8;
    if (l.find("virtual boy") != std::string::npos) return 0xDC2626;
    if (l.find("pokemon mini") != std::string::npos) return 0xFACC15;
    if (l.find("game & watch") != std::string::npos) return 0x94A3B8;
    if (l.find("vectrex") != std::string::npos) return 0x2DD4BF;
    if (l.find("channel f") != std::string::npos) return 0xFB7185;
    if (l.find("odyssey") != std::string::npos) return 0x60A5FA;
    if (l.find("wonderswan") != std::string::npos) return 0x38BDF8;
    if (l.find("brickway") != std::string::npos || l.find("port") != std::string::npos) return 0xF59E0B;
    if (l.find("doom") != std::string::npos) return 0xEF4444;
    if (l.find("extra") != std::string::npos) return 0x94A3B8;
    return 0x38BDF8;
}

inline std::string consoleTag(const std::string& name) {
    std::string l = lowerStr(name);
    if (l.find("playstation") != std::string::npos) return "PS1";
    if (l.find("psp") != std::string::npos) return "PSP";
    if (l.find("dreamcast") != std::string::npos) return "DC";
    if (l.find("nintendo ds") != std::string::npos || l == "nds") return "NDS";
    if (l.find("nintendo 64") != std::string::npos || l == "n64") return "N64";
    if (l.find("advance") != std::string::npos) return "GBA";
    if (l.find("color") != std::string::npos) return "GBC";
    if (l == "game boy") return "GB";
    if (l.find("super famicom") != std::string::npos) return "SFC";
    if (l.find("super nintendo") != std::string::npos) return "SNES";
    if (l.find("famicom") != std::string::npos) return "FC";
    if (l.find("nintendo entertainment") != std::string::npos) return "NES";
    if (l.find("genesis") != std::string::npos) return "MD";
    if (l.find("game gear") != std::string::npos) return "GG";
    if (l.find("master system") != std::string::npos) return "SMS";
    if (l.find("sega cd") != std::string::npos) return "SCD";
    if (l.find("32x") != std::string::npos) return "32X";
    if (l.find("neo geo cd") != std::string::npos) return "NGCD";
    if (l.find("neo geo pocket") != std::string::npos) return "NGP";
    if (l.find("neo geo") != std::string::npos) return "NEO";
    if (l.find("cps-1") != std::string::npos) return "CPS1";
    if (l.find("cps-2") != std::string::npos) return "CPS2";
    if (l.find("cps-3") != std::string::npos) return "CPS3";
    if (l.find("mame") != std::string::npos) return "MAME";
    if (l.find("fbneo") != std::string::npos) return "FBN";
    if (l.find("pc engine") != std::string::npos) return "PCE";
    if (l.find("wonderswan") != std::string::npos) return "WS";
    if (l.find("lynx") != std::string::npos) return "LNX";
    if (l.find("7800") != std::string::npos) return "A78";
    if (l.find("2600") != std::string::npos) return "A26";
    if (l.find("5200") != std::string::npos) return "A52";
    if (l.find("commodore") != std::string::npos || l == "c64") return "C64";
    if (l.find("amiga") != std::string::npos) return "AMI";
    if (l.find("spectrum") != std::string::npos) return "ZXS";
    if (l.find("amstrad") != std::string::npos) return "CPC";
    if (l.find("msx") != std::string::npos) return "MSX";
    if (l.find("coleco") != std::string::npos) return "COL";
    if (l.find("x68000") != std::string::npos) return "X68";
    if (l.find("scumm") != std::string::npos) return "SCVM";
    if (l.find("ecwolf") != std::string::npos || l.find("wolf") != std::string::npos) return "WOLF";
    if (l.find("tic-80") != std::string::npos || l.find("tic80") != std::string::npos) return "TIC";
    if (l.find("easyrpg") != std::string::npos) return "ERPG";
    if (l.find("cave story") != std::string::npos) return "CS";
    if (l.find("game & watch") != std::string::npos) return "G&W";
    if (l.find("pokemon mini") != std::string::npos) return "PKMN";
    if (l.find("virtual boy") != std::string::npos) return "VB";
    if (l.find("vectrex") != std::string::npos) return "VECT";
    if (l.find("channel f") != std::string::npos) return "CHNF";
    if (l.find("odyssey") != std::string::npos) return "O2";
    if (l.find("dos") != std::string::npos) return "DOS";
    if (l.find("doom") != std::string::npos) return "DOOM";
    if (l.find("brickway") != std::string::npos || l.find("port") != std::string::npos) return "PORT";
    if (l.find("extra") != std::string::npos) return "EXT";
    return name.substr(0, 4);
}

inline std::string consoleIconFile(const std::string& name) {
    std::string l = lowerStr(name);
    if (l.find("continue") != std::string::npos || l.find("recent") != std::string::npos) return "con_continue.png";
    if (l.find("favorite") != std::string::npos) return "con_fav.png";
    if (l.find("all games") != std::string::npos) return "system.png";
    if (l.find("playstation") != std::string::npos || l.find("ps1") != std::string::npos) return "con_psx.png";
    if (l.find("psp") != std::string::npos) return "con_psp.png";
    if (l.find("dreamcast") != std::string::npos) return "con_dreamcast.png";
    if (l.find("nintendo ds") != std::string::npos || l == "nds") return "con_nds.png";
    if (l.find("nintendo 64") != std::string::npos || l == "n64") return "con_n64.png";
    if (l.find("advance") != std::string::npos || l == "gba") return "con_gba.png";
    if (l.find("color") != std::string::npos || l == "gbc") return "con_gbc.png";
    if (l == "game boy" || l == "gb") return "con_gb.png";
    if (l.find("super famicom") != std::string::npos) return "con_sfc.png";
    if (l.find("super nintendo") != std::string::npos || l == "snes") return "con_snes.png";
    if (l.find("famicom") != std::string::npos) return "con_famicom.png";
    if (l.find("nintendo entertainment") != std::string::npos || l == "nes") return "con_nes.png";
    if (l.find("genesis") != std::string::npos || l.find("mega") != std::string::npos) return "con_genesis.png";
    if (l.find("game gear") != std::string::npos) return "con_gg.png";
    if (l.find("master system") != std::string::npos) return "con_sms.png";
    if (l.find("sega cd") != std::string::npos) return "con_segacd.png";
    if (l.find("32x") != std::string::npos) return "con_32x.png";
    if (l.find("neo geo cd") != std::string::npos) return "con_neogeocd.png";
    if (l.find("neo geo pocket") != std::string::npos) return "con_ngp.png";
    if (l.find("neo geo") != std::string::npos) return "con_neogeo.png";
    if (l.find("cps-1") != std::string::npos) return "con_cps1.png";
    if (l.find("cps-2") != std::string::npos) return "con_cps2.png";
    if (l.find("cps-3") != std::string::npos) return "con_cps3.png";
    if (l.find("mame") != std::string::npos || l.find("arcade") != std::string::npos || l.find("fbneo") != std::string::npos) return "con_mame.png";
    if (l.find("supergrafx") != std::string::npos) return "con_supergrafx.png";
    if (l.find("pc engine") != std::string::npos) return "con_pcengine.png";
    if (l.find("wonderswan") != std::string::npos) return "con_wswan.png";
    if (l.find("lynx") != std::string::npos) return "con_lynx.png";
    if (l.find("7800") != std::string::npos) return "con_atari7800.png";
    if (l.find("2600") != std::string::npos) return "con_atari2600.png";
    if (l.find("5200") != std::string::npos) return "con_atari5200.png";
    if (l.find("commodore") != std::string::npos || l == "c64") return "con_c64.png";
    if (l.find("spectrum") != std::string::npos) return "con_zxspectrum.png";
    if (l.find("amstrad") != std::string::npos) return "con_amstrad.png";
    if (l.find("amiga") != std::string::npos) return "con_amiga.png";
    if (l.find("msx") != std::string::npos) return "con_msx.png";
    if (l.find("coleco") != std::string::npos) return "con_coleco.png";
    if (l.find("x68000") != std::string::npos) return "con_x68000.png";
    if (l.find("scumm") != std::string::npos) return "con_scummvm.png";
    if (l.find("ecwolf") != std::string::npos || l.find("wolf") != std::string::npos) return "con_ecwolf.png";
    if (l.find("quake") != std::string::npos) return "con_quake.png";
    if (l.find("tic-80") != std::string::npos || l.find("tic80") != std::string::npos) return "con_tic80.png";
    if (l.find("easyrpg") != std::string::npos) return "con_easyrpg.png";
    if (l.find("cave story") != std::string::npos) return "con_cavestory.png";
    if (l.find("game & watch") != std::string::npos) return "con_gw.png";
    if (l.find("pokemon mini") != std::string::npos) return "con_pokemini.png";
    if (l.find("virtual boy") != std::string::npos) return "con_virtualboy.png";
    if (l.find("vectrex") != std::string::npos) return "con_vectrex.png";
    if (l.find("channel f") != std::string::npos) return "con_channelf.png";
    if (l.find("odyssey") != std::string::npos) return "con_odyssey2.png";
    if (l.find("lutro") != std::string::npos) return "con_lutro.png";
    if (l.find("flashback") != std::string::npos) return "con_flashback.png";
    if (l.find("chailove") != std::string::npos) return "con_chailove.png";
    if (l.find("doom") != std::string::npos) return "con_doom.png";
    if (l.find("dos") != std::string::npos) return "con_dos.png";
    if (l.find("port") != std::string::npos || l.find("brickway") != std::string::npos) return "con_ports.png";
    if (l.find("extra") != std::string::npos) return "con_extras.png";
    return "con_emu.png";
}

inline std::string canonicalName(const std::string& raw) {
    if (raw == "GBA (ZIP)") return "Game Boy Advance";
    if (raw == "GBC (ZIP)") return "Game Boy (Color)";
    if (raw == "NES (ZIP)") return "Nintendo Entertainment System";
    if (raw == "Sega Genesis (ZIP)") return "Sega Genesis";
    if (raw == "Sega Game Gear (ZIP)") return "Sega Game Gear";
    if (raw == "PS1 (PBP)") return "Playstation";
    if (raw == "DOSBox") return "MS-DOS";
    return raw;
}

inline std::string shortRailName(const std::string& raw) {
    if (raw == "Nintendo Entertainment System") return "NES";
    if (raw == "Super Nintendo") return "SNES";
    if (raw == "Game Boy Advance") return "GBA";
    if (raw == "Game Boy (Color)") return "GB Color";
    if (raw == "Sega Genesis") return "Genesis";
    if (raw == "Sega Master System") return "Master Sys";
    if (raw == "Sega Game Gear") return "Game Gear";
    if (raw == "Arcade (MAME)") return "MAME";
    if (raw == "Nintendo DS") return "DS";
    if (raw == "Nintendo 64") return "N64";
    if (raw == "Playstation") return "PS1";
    if (raw == "Commodore 64") return "C64";
    if (raw == "ZX Spectrum") return "ZX Spec";
    if (raw == "Amstrad CPC") return "Amstrad";
    if (raw == "Sharp X68000") return "X68000";
    if (raw == "Game & Watch") return "G&W";
    if (raw == "Pokemon Mini") return "Poke Mini";
    if (raw == "Virtual Boy") return "V. Boy";
    if (raw == "Fairchild Channel F") return "Channel F";
    if (raw == "Odyssey 2") return "Odyssey²";
    if (raw == "Neo Geo CD") return "NeoGeo CD";
    if (raw == "ECWolf (Wolf3D)") return "Wolf3D";
    if (raw == "ColecoVision") return "Coleco";
    return raw;
}

inline std::string formatDuration(int secs) {
    if (secs < 60) return "<1m";
    int m = secs / 60;
    if (m < 60) return std::to_string(m) + "m";
    return std::to_string(m / 60) + "h " + std::to_string(m % 60) + "m";
}

inline std::string formatAgo(int64_t ts, int64_t nowTs) {
    if (ts <= 0 || nowTs <= ts) return "just now";
    int64_t d = nowTs - ts;
    if (d < 60) return "just now";
    if (d < 3600) return std::to_string(d / 60) + "m ago";
    if (d < 86400) return std::to_string(d / 3600) + "h ago";
    return std::to_string(d / 86400) + "d ago";
}

}  // namespace ryan
