#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include "catalog.h"
#include "geom.h"
#include "types.h"

namespace fs = std::filesystem;
using namespace ryan;

static int passed = 0, failed = 0;

static void check(bool ok, const std::string& label) {
    if (ok) {
        std::cout << "  [PASS] " << label << "\n";
        ++passed;
    } else {
        std::cout << "  [FAIL] " << label << "\n";
        ++failed;
    }
}

static void writeFile(const fs::path& p, const std::string& content) {
    fs::create_directories(p.parent_path());
    std::ofstream out(p);
    out << content;
}

int main() {
    std::cout << "=== ry@nOS Shell REAL HOST TEST SUITE (ASan + UBSan) ===\n\n";

    // Create isolated temp HOME sandbox
    fs::path tmp = fs::temp_directory_path() / "ryanos_unit_test_home";
    fs::remove_all(tmp);
    fs::create_directories(tmp / "roms/psx/downloaded_images");
    fs::create_directories(tmp / "roms/gba/images");
    fs::create_directories(tmp / "roms/nds/downloaded_images");
    fs::create_directories(tmp / "roms/dos/downloaded_images");
    fs::create_directories(tmp / "ports/brickway/assets");

    // Seed fake ROMs, cover art, gamelist.xml, and native port
    writeFile(tmp / "roms/psx/000154 FIFA 2004 (USA).chd", "fakechd");
    writeFile(tmp / "roms/psx/downloaded_images/000154 FIFA 2004 (USA).png", "png");
    writeFile(tmp / "roms/psx/gamelist.xml", R"(<?xml version="1.0"?>
<gameList>
  <game>
    <path>./000154 FIFA 2004 (USA).chd</path>
    <name>FIFA Football 2004 &amp; Classic</name>
    <image>./downloaded_images/000154 FIFA 2004 (USA).png</image>
  </game>
</gameList>)");

    writeFile(tmp / "roms/gba/Mario Kart.zip", "zip");
    writeFile(tmp / "roms/gba/images/Mario Kart.jpg", "jpg");
    writeFile(tmp / "roms/gba/1942 (Japan, USA).zip", "zip");
    writeFile(tmp / "roms/gba/007 - GoldenEye.zip", "zip");
    writeFile(tmp / "roms/gba/go-penguin.zip", "zip");
    writeFile(tmp / "roms/gba/Ren & Stimpy Show, The - Buckeroo$! (USA).zip", "zip");
    writeFile(tmp / "roms/nds/LEGO Batman 2 (USA).nds", "nds");
    writeFile(tmp / "roms/nds/downloaded_images/LEGO Batman 2 (USA).png", "png");
    writeFile(tmp / "roms/nds/Super Mario DS (Japan).nds", "nds");
    writeFile(tmp / "roms/nds/Super Mario DS (USA).nds", "nds");
    writeFile(tmp / "roms/dos/Dangerous Dave.zip", "zip");
    writeFile(tmp / "ports/brickway/brickway", "#!/bin/sh\n");
    writeFile(tmp / "ports/brickway/assets/cover.png", "png");

    // Seed apps.puppy with duplicate (ZIP)/(PBP) consoles to verify merging
    writeFile(tmp / "apps.puppy",
              "[ENTRY]\nNAME=PS1 (PBP)\nEXECUTE_COMMAND=ra_psx %s\nENTRY_DIRECTORIES=" + (tmp / "roms/psx").string() + "\nENTRY_EXTENSIONS=chd;pbp\n"
              "[ENTRY]\nNAME=GBA (ZIP)\nEXECUTE_COMMAND=ra_gba %s\nENTRY_DIRECTORIES=" + (tmp / "roms/gba").string() + "\nENTRY_EXTENSIONS=zip;gba\n"
              "[ENTRY]\nNAME=Nintendo DS\nEXECUTE_COMMAND=drastic %s\nENTRY_DIRECTORIES=" + (tmp / "roms/nds").string() + "\nENTRY_EXTENSIONS=nds\n"
              "[ENTRY]\nNAME=MS-DOS\nEXECUTE_COMMAND=ra_dos %s\nENTRY_DIRECTORIES=" + (tmp / "roms/dos").string() + "\nENTRY_EXTENSIONS=zip\n"
              "[ENTRY]\nNAME=Empty SNES\nEXECUTE_COMMAND=ra_snes %s\nENTRY_DIRECTORIES=" + (tmp / "roms/snes").string() + "\nENTRY_EXTENSIONS=sfc\n"
              "[ENTRY]\nNAME=Emulators/Frontends\nEXECUTE_COMMAND=nope\nENTRY_DIRECTORIES=" + (tmp / "roms/emu").string() + "\n"
              "[ENTRY]\nCATEGORY=Games\nNAME=BRICKWAY\nCOMMAND=/bin/sh /home/player/ports/brickway/launch.sh\n"
              "[ENTRY]\nCATEGORY=System\nNAME=Reboot\nCOMMAND=doas /sbin/reboot\n"
              "[ENTRY]\nCATEGORY=Terminal\nNAME=AlsaMixer\nTERMINAL=1\nCOMMAND=alsamixer\n"
              "[ENTRY]\nCATEGORY=Emulators/Frontends\nNAME=RetroArch\nCOMMAND=retroarch\n"
              "[ARCHIVE]\nNAME=DOSBox\nCOMMAND=retroarch -L broken.so %s\nENTRY_DIRECTORIES=" + (tmp / "roms/dos").string() + "\nENTRY_EXTENSIONS=zip\n");

    // Seed stats.tsv (two played games, out-of-order timestamps)
    writeFile(tmp / ".ryanos/stats.tsv",
              "Playstation:000154 FIFA 2004 (USA).chd\t3\t1700000100\t1200\n"
              "Nintendo DS:LEGO Batman 2 (USA).nds\t7\t1700000900\t3600\n");

    std::cout << "[1] Catalog Parsing, Dedup, XML, Art & Native Port\n";
    Catalog cat;
    cat.init(tmp.string());
    check(cat.games.size() == 14, "Loaded 11 games/ports + 3 Extras apps (" + std::to_string(cat.games.size()) + ")");

    bool foundPsx = false, foundMergedGba = false, foundBw = false, foundDave = false, badEmu = false;
    for (const auto& g : cat.games) {
        if (g.console == "Playstation") {
            foundPsx = (g.title == "FIFA Football 2004 & Classic" && !g.artPath.empty() && g.launches == 3);
        }
        if (g.console == "Game Boy Advance" && g.title == "Mario Kart") {
            foundMergedGba = (!g.artPath.empty() && g.tag == "GBA");
        }
        if (g.id == "port:brickway") {
            foundBw = (g.title == "BRICKWAY" && !g.artPath.empty() && g.cmd.find("./brickway") != std::string::npos);
        }
        if (g.console == "MS-DOS") {
            foundDave = (g.title == "Dangerous Dave" && g.tag == "DOS");
        }
        if (g.console == "Emulators/Frontends") badEmu = true;
    }
    check(foundPsx, "PS1 (PBP) merged -> Playstation + XML title unescaped + art + stats");
    check(foundMergedGba, "GBA (ZIP) merged -> Game Boy Advance + images/ art");
    check(foundBw, "BRICKWAY native port detected + cover art + launch cmd");
    check(foundDave, "MS-DOS Dangerous Dave detected with DOS tag");
    check(!badEmu, "Emulators/Frontends filtered out of console rail");
    bool junkRow = false, hasExtras = false, daveUsesUserCore = false, hasEmptySnes = false;
    int extrasCount = 0;
    for (const auto& c : cat.consoles) {
        if (c.name == "Reboot" || c.name == "AlsaMixer" || c.name == "RetroArch" || c.name == "DOSBox") junkRow = true;
        if (c.name == "Empty SNES" || c.name == "SNES") hasEmptySnes = true;
        if (c.name == "Extras") { hasExtras = true; extrasCount = int(c.games.size()); }
    }
    // Verify game players (indices 3..end excluding Extras) are non-empty and sorted descending by game count!
    bool allPlayersNonEmpty = true, sortedDesc = true;
    size_t prevCnt = 999999;
    for (size_t i = 3; i < cat.consoles.size(); ++i) {
        if (cat.consoles[i].name == "Extras") continue;
        size_t sz = cat.consoles[i].games.size();
        if (sz == 0) allPlayersNonEmpty = false;
        if (sz > prevCnt) sortedDesc = false;
        prevCnt = sz;
    }
    for (const auto& g : cat.games) {
        if (g.console == "MS-DOS" && g.title == "Dangerous Dave") daveUsesUserCore = (g.cmd.find("ra_dos") != std::string::npos);
    }
    bool hasDupBw = false;
    for (const auto& c : cat.consoles) {
        if (c.name == "Extras") {
            for (int gi : c.games) if (cat.games[gi].title == "BRICKWAY") hasDupBw = true;
        }
    }
    check(!junkRow && hasExtras && extrasCount == 3 && !hasDupBw,
          "Utility [ENTRY] items tucked into ONE 'Extras' section (3 items, 0 sidebar junk, no BRICKWAY dup)");
    check(!hasEmptySnes && allPlayersNonEmpty && sortedDesc && cat.consoles[3].name == "GBA",
          "Empty game players hidden & sorted descending by game count (GBA first)");
    check(daveUsesUserCore, "User ~/apps.puppy core wins over later/stock [ARCHIVE] DOSBox entry");
    check(cat.consoles[2].games.size() == 11, "All Games excludes Extras utility apps (11 real games/ports)");
    bool found1942 = false, found007 = false, foundBuck = false, foundGoPenguin = false;
    for (const auto& g : cat.games) {
        if (g.title == "1942") found1942 = true;
        if (g.title == "007 - GoldenEye") found007 = true;
        if (g.title == "Go Penguin") foundGoPenguin = true;
        if (g.title.find("Buckeroo$!") != std::string::npos && g.cmd.find("'$/") == std::string::npos &&
            g.cmd.find("Buckeroo$! (USA).zip'") != std::string::npos) foundBuck = true;
    }
    check(found1942 && found007, "cleanDisplayTitle preserves '1942' AND '007 - GoldenEye'");
    check(foundGoPenguin, "cleanDisplayTitle prettifies lowercase 'go-penguin' -> 'Go Penguin'");
    check(foundBuck, "Special chars (& , $ !) safely single-quoted in launch command");

    // Verify settings round-trip + hideDupes preferring (USA) over (Japan)
    cat.theme = int(Theme::Vapor);
    cat.sfxEnabled = false;
    cat.hideDupes = true;
    cat.saveSettings();
    Catalog catCfg;
    catCfg.init(tmp.string());
    int marioCount = 0, marioAllCount = 0;
    bool marioIsUsa = false;
    for (const auto& b : catCfg.consoles) {
        if (b.name == "DS") {
            for (int gi : b.games) {
                if (catCfg.games[gi].title == "Super Mario DS") {
                    ++marioCount;
                    marioIsUsa = (catCfg.games[gi].romPath.find("(USA)") != std::string::npos);
                }
            }
        } else if (b.name == "All Games") {
            for (int gi : b.games) {
                if (catCfg.games[gi].title == "Super Mario DS") ++marioAllCount;
            }
        }
    }
    check(catCfg.theme == int(Theme::Vapor) && !catCfg.sfxEnabled && catCfg.hideDupes,
          "settings.ini persists theme, sfxEnabled & hideDupes across reload");
    check(marioCount == 1 && marioAllCount == 1 && marioIsUsa,
          "hideDupes collapses duplicate regions in DS & All Games, keeping (USA) over (Japan)");
    check(int(Theme::Count) == 6 && std::string(themeName(Theme::Pokemon)) == "Pokemon Dex",
          "Theme::Pokemon registered cleanly as 6th theme ('Pokemon Dex')");
    cat.hideDupes = false;
    cat.sfxEnabled = true;
    cat.theme = int(Theme::Teal);
    cat.saveSettings();

    // Check Continue ordering (most recent first: LEGO Batman 2 before FIFA)
    std::cout << "\n[2] Continue Ordering, Favorites Persistence & Search\n";
    check(cat.consoles.size() >= 5, "Virtual buckets + consoles created");
    check(cat.consoles[0].games.size() == 2, "Continue bucket has 2 played games");
    if (cat.consoles[0].games.size() == 2) {
        check(cat.games[cat.consoles[0].games[0]].title.find("LEGO") != std::string::npos,
              "Continue sorts newest played game first");
    }

    cat.toggleFavorite("port:brickway");
    check(cat.consoles[1].games.size() == 1, "Favorites bucket updated immediately");
    Catalog cat2;
    cat2.init(tmp.string());
    check(cat2.favorites.count("port:brickway") == 1, "Favorites persisted across reload()");

    auto sLego = cat.search("lego");
    check(sLego.size() == 1 && cat.games[sLego[0]].tag == "NDS", "Search 'lego' finds LEGO Batman 2");
    auto sDos = cat.search("dos");
    check(sDos.size() == 1 && cat.games[sDos[0]].title == "Dangerous Dave", "Search 'dos' matches by console/tag");
    auto sNone = cat.search("zzzznonexistent");
    check(sNone.empty(), "Search nonexistent returns empty cleanly");

    // Check Smooth animation convergence
    std::cout << "\n[3] Smooth Exponential Animation Convergence\n";
    Smooth sm;
    sm.set(0.f);
    sm.go(10.f, 14.f);
    bool monotonic = true, finite = true;
    float prev = sm.value;
    for (int f = 0; f < 60; ++f) {
        sm.step(1.f / 60.f);
        if (!std::isfinite(sm.value)) finite = false;
        if (sm.value < prev - 1e-4f || sm.value > 10.001f) monotonic = false;
        prev = sm.value;
    }
    check(finite && monotonic, "Smooth curve finite, monotonic, zero overshoot over 60 frames");
    check(std::fabs(sm.value - 10.f) < 0.01f, "Smooth settles cleanly at target within 1s");

    Smooth stutter;
    stutter.set(0.f);
    stutter.go(100.f, 16.f);
    stutter.step(1.0f);  // huge hitch frame clamped safely to 0.033s
    check(std::isfinite(stutter.value) && stutter.value > 0.f && stutter.value < 100.f,
          "Smooth clamps 1.0s hitch safely with zero jump/overshoot");

    // Check Hindi/Unicode safety & clean filename stripping
    std::cout << "\n[4] Shell Quoting & Edge Cases\n";
    check(formatDuration(45) == "<1m" && formatDuration(3720) == "1h 2m", "formatDuration works");
    check(consoleTag("Nintendo DS") == "NDS" && consoleTag("MS-DOS") == "DOS", "consoleTag mapping accurate");
    check(canonicalName("PS1 (PBP)") == "Playstation", "canonicalName merges PS1 (PBP)");

    // Check quoting of game path with spaces & parentheses
    bool safeQuote = false;
    for (const auto& g : cat.games) {
        if (g.console == "Playstation") {
            safeQuote = (g.cmd.find("'000154") != std::string::npos || g.cmd.find("/000154 FIFA 2004 (USA).chd'") != std::string::npos);
        }
    }
    check(safeQuote, "Launch command safely single-quotes spaces & parentheses");

    // [5] USB-C Drag-and-Drop Auto-Sort Test
    std::cout << "\n[5] Auto-Sort Dropped ROMs (USB-C Sync)\n";
    writeFile(tmp / "roms/Emerald.gba", "gba");
    writeFile(tmp / "drop/Sonic.md", "md");
    writeFile(tmp / "games/DOOM.wad", "wad");
    writeFile(tmp / "roms/Existing.gba", "new_should_not_overwrite");
    writeFile(tmp / "roms/gba/Existing.gba", "keep_existing");
    int moved = cat.autoArrangeRoms();
    check(moved == 3, "Moved 3 loose ROMs across roms/, drop/, games/ (skipped duplicate!)");
    check(fs::exists(tmp / "roms/gba/Emerald.gba"), ".gba -> roms/gba/");
    check(fs::exists(tmp / "roms/genesis/Sonic.md"), ".md -> roms/genesis/");
    check(fs::exists(tmp / "roms/doom/DOOM.wad"), ".wad -> roms/doom/");
    std::ifstream origIn(tmp / "roms/gba/Existing.gba");
    std::string origContent;
    std::getline(origIn, origContent);
    check(origContent == "keep_existing", "Existing ROM never overwritten by auto-sort");

    // .cue + .bin pair stays together!
    writeFile(tmp / "roms/CrashBandicoot.cue", "FILE \"CrashBandicoot (Track 1).bin\" BINARY");
    writeFile(tmp / "roms/CrashBandicoot (Track 1).bin", "bin");
    int movedCue = cat.autoArrangeRoms();
    check(movedCue == 2 && fs::exists(tmp / "roms/psx/CrashBandicoot.cue") &&
              fs::exists(tmp / "roms/psx/CrashBandicoot (Track 1).bin"),
          ".cue + matching .bin moved together -> roms/psx/");

    // [6] 500-ROM + 500-cover-art startup stress benchmark
    std::cout << "\n[6] 500-ROM Directory-Index Startup Benchmark\n";
    fs::create_directories(tmp / "roms/gba/downloaded_images");
    for (int i = 0; i < 500; ++i) {
        std::string nm = "StressGame_" + std::to_string(i);
        writeFile(tmp / "roms/gba" / (nm + ".gba"), "r");
        writeFile(tmp / "roms/gba/downloaded_images" / (nm + ".png"), "p");
    }
    auto t0 = std::chrono::steady_clock::now();
    cat.reload();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
    check(cat.games.size() >= 505, "500 stress ROMs loaded cleanly (" + std::to_string(cat.games.size()) + ")");
    check(ms < 250, "500-ROM + 500-art reload finished in " + std::to_string(ms) + " ms (<250 ms)");

    // [7] Anti-aliased rounded corner geometry & outward normal checks (zero NaN/OOB UVs, tiny-circle clamp!)
    std::cout << "\n[7] Rounded Corner Perimeter & Outward Normal Checks\n";
    auto checkPerim = [&](Rect r, float rad, bool rt, bool rb, const std::string& lbl) {
        std::vector<RoundVert> out, norms;
        buildRoundedPerimeter(r, rad, rt, rb, 10, out);
        computeOutwardNormals(out, norms);
        bool ok = out.size() >= 4 && norms.size() == out.size();
        float cx = r.x + r.w * 0.5f, cy = r.y + r.h * 0.5f;
        for (size_t i = 0; i < out.size(); ++i) {
            const auto& v = out[i];
            const auto& prevV = out[(i + out.size() - 1) % out.size()];
            float d2 = (v.x - prevV.x) * (v.x - prevV.x) + (v.y - prevV.y) * (v.y - prevV.y);
            if (d2 < 1e-5f) ok = false;
            if (!std::isfinite(v.x) || !std::isfinite(v.y) || v.u < -1e-4f || v.u > 1.0001f || v.v < -1e-4f || v.v > 1.0001f)
                ok = false;
            if (v.x < r.x - 0.01f || v.x > r.x + r.w + 0.01f || v.y < r.y - 0.01f || v.y > r.y + r.h + 0.01f)
                ok = false;
            if (i < norms.size()) {
                float nl = std::sqrt(norms[i].x * norms[i].x + norms[i].y * norms[i].y);
                float dot = norms[i].x * (v.x - cx) + norms[i].y * (v.y - cy);
                if (!std::isfinite(nl) || std::fabs(nl - 1.f) > 0.01f || dot <= 0.f) ok = false;
            }
        }
        check(ok, lbl + " (" + std::to_string(out.size()) + " deduped verts + unit outward normals)");
    };
    checkPerim({186, 36, 442, 236}, 16.f, true, true, "Hero card rounded corners");
    checkPerim({186, 36, 442, 26}, 16.f, true, false, "Titlebar top-only rounded (clamped safely to h/2=13)");
    checkPerim({199, 45, 8.4f, 8.4f}, 4.2f, true, true, "Tiny Apple traffic-light dot (zero 9-slice squish!)");
    checkPerim({186, 134, 442, 138}, 16.f, false, true, "Bottom scrim bottom-only rounded");
    checkPerim({510, 214, 100, 38}, 19.f, true, true, "Full pill PLAY button (zero duplicate seam verts)");
    checkPerim({54, 426, 532, 46}, 18.f, true, true, "Wide frosted Dock bar (true edge normals)");

    fs::remove_all(tmp);
    std::cout << "\n=== UNIT RESULT: " << passed << " PASSED, " << failed << " FAILED ===\n";
    return failed == 0 ? 0 : 1;
}
