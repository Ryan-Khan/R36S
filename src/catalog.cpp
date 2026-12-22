#include "catalog.h"

#include <algorithm>
#include <dirent.h>
#include <fstream>
#include <sstream>
#include <sys/stat.h>

namespace ryan {

namespace {

bool fileExists(const std::string& p) {
    struct stat st{};
    return stat(p.c_str(), &st) == 0 && S_ISREG(st.st_mode);
}

bool dirExists(const std::string& p) {
    struct stat st{};
    return stat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

std::vector<std::string> splitChar(const std::string& s, char sep) {
    std::vector<std::string> out;
    std::stringstream ss(s);
    std::string part;
    while (std::getline(ss, part, sep)) {
        part = trimStr(part);
        if (!part.empty()) out.push_back(part);
    }
    return out;
}

std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
    if (from.empty()) return s;
    size_t pos = 0;
    while ((pos = s.find(from, pos)) != std::string::npos) {
        s.replace(pos, from.size(), to);
        pos += to.size();
    }
    return s;
}

std::string unescapeXml(std::string s) {
    s = replaceAll(s, "&amp;", "&");
    s = replaceAll(s, "&lt;", "<");
    s = replaceAll(s, "&gt;", ">");
    s = replaceAll(s, "&quot;", "\"");
    s = replaceAll(s, "&apos;", "'");
    return s;
}

std::string xmlTag(const std::string& block, const std::string& tag) {
    std::string open = "<" + tag + ">", close = "</" + tag + ">";
    size_t a = block.find(open);
    if (a == std::string::npos) return {};
    a += open.size();
    size_t b = block.find(close, a);
    if (b == std::string::npos) return {};
    return trimStr(unescapeXml(block.substr(a, b - a)));
}

std::string cleanDisplayTitle(std::string t) {
    // Strip leading 5+ digit numeric sort prefixes like "000154 " (NEVER strip real titles like "007 - GoldenEye" or "1942"!)
    if (t.size() > 6 && std::isdigit((unsigned char)t[0])) {
        size_t i = 0;
        while (i < t.size() && std::isdigit((unsigned char)t[i])) ++i;
        if (i >= 5 && i < t.size() && (t[i] == ' ' || t[i] == '-' || t[i] == '_' || t[i] == '.')) {
            while (i < t.size() && (t[i] == ' ' || t[i] == '-' || t[i] == '_' || t[i] == '.')) ++i;
            if (i < t.size()) t = t.substr(i);
        }
    }
    // Strip trailing "(USA)" / "[!]" tags cleanly for hero display
    for (;;) {
        size_t p = t.rfind(" (");
        if (p != std::string::npos && t.back() == ')') {
            std::string inner = lowerStr(t.substr(p + 2, t.size() - p - 3));
            if (inner.find("usa") != std::string::npos || inner.find("eur") != std::string::npos ||
                inner.find("jpn") != std::string::npos || inner.find("world") != std::string::npos ||
                inner.find("en") != std::string::npos || inner.find("rev") != std::string::npos ||
                inner.find("japan") != std::string::npos || inner.find("france") != std::string::npos ||
                inner.find("germany") != std::string::npos || inner.find("sgb") != std::string::npos ||
                inner.find("gb comp") != std::string::npos) {
                t = trimStr(t.substr(0, p));
                continue;
            }
        }
        break;
    }
    // Prettify all-lowercase retrobrews/snake_case stems (e.g. "go-penguin" -> "Go Penguin") while preserving "1942"/"007"/"BRICKWAY"!
    bool hasUpper = false, hasAlpha = false;
    for (unsigned char c : t) {
        if (std::isupper(c)) hasUpper = true;
        if (std::isalpha(c)) hasAlpha = true;
    }
    if (hasAlpha && !hasUpper) {
        bool cap = true;
        for (char& c : t) {
            if (c == '_' || (c == '-' && cap == false)) { c = ' '; cap = true; continue; }
            if (c == ' ' || c == '.') { cap = true; continue; }
            if (cap && std::isalpha((unsigned char)c)) { c = char(std::toupper((unsigned char)c)); cap = false; }
            else cap = false;
        }
    }
    return trimStr(t);
}

static int regionRank(const std::string& romPath) {
    std::string l = lowerStr(romPath);
    if (l.find("(usa)") != std::string::npos) return 0;
    if (l.find("(world)") != std::string::npos) return 1;
    if (l.find("(en") != std::string::npos) return 2;
    if (l.find("(europe)") != std::string::npos || l.find("(eur)") != std::string::npos) return 4;
    if (l.find("(japan)") != std::string::npos || l.find("(jpn)") != std::string::npos) return 6;
    if (l.find("(beta)") != std::string::npos || l.find("(proto)") != std::string::npos) return 8;
    return 3;
}

struct PuppyEntry {
    std::string name;
    std::string category;
    std::string cmd;
    bool isEntry = false;
    bool terminal = false;
    std::vector<std::string> dirs;
    std::vector<std::string> exts;
    std::vector<std::string> imgDirs;
};

}  // namespace

std::string Catalog::shellQuote(const std::string& s) {
    std::string out = "'";
    for (char c : s) {
        if (c == '\'') out += "'\\''";
        else out += c;
    }
    out += "'";
    return out;
}

std::string Catalog::stemOf(const std::string& path) {
    size_t sl = path.rfind('/');
    std::string base = sl == std::string::npos ? path : path.substr(sl + 1);
    size_t dot = base.rfind('.');
    return dot == std::string::npos ? base : base.substr(0, dot);
}

std::string Catalog::extLower(const std::string& path) {
    size_t sl = path.rfind('/');
    std::string base = sl == std::string::npos ? path : path.substr(sl + 1);
    size_t dot = base.rfind('.');
    if (dot == std::string::npos) return {};
    return lowerStr(base.substr(dot + 1));
}

std::unordered_map<std::string, std::string> Catalog::indexImages(const std::vector<std::string>& dirs) {
    std::unordered_map<std::string, std::string> idx;
    for (const auto& idir : dirs) {
        DIR* dp = opendir(idir.c_str());
        if (!dp) continue;
        while (struct dirent* ent = readdir(dp)) {
            std::string fn = ent->d_name;
            if (fn.empty() || fn[0] == '.') continue;
            std::string ex = extLower(fn);
            if (ex != "png" && ex != "jpg" && ex != "jpeg" && ex != "bmp") continue;
            std::string key = lowerStr(stemOf(fn));
            if (idx.find(key) == idx.end()) idx.emplace(std::move(key), idir + "/" + fn);
        }
        closedir(dp);
    }
    return idx;
}

std::unordered_map<std::string, std::pair<std::string, std::string>> Catalog::readGamelist(const std::string& dir) {
    std::unordered_map<std::string, std::pair<std::string, std::string>> out;
    std::ifstream in(dir + "/gamelist.xml");
    if (!in) return out;
    std::ostringstream ss;
    ss << in.rdbuf();
    std::string xml = ss.str();
    size_t pos = 0;
    while ((pos = xml.find("<game", pos)) != std::string::npos) {
        size_t end = xml.find("</game>", pos);
        if (end == std::string::npos) break;
        std::string blk = xml.substr(pos, end - pos);
        pos = end + 7;
        std::string path = xmlTag(blk, "path");
        std::string name = xmlTag(blk, "name");
        std::string img = xmlTag(blk, "image");
        if (path.rfind("./", 0) == 0) path = path.substr(2);
        if (img.rfind("./", 0) == 0) img = dir + "/" + img.substr(2);
        if (!path.empty()) out[lowerStr(stemOf(path))] = {name, img};
    }
    return out;
}

void Catalog::init(const std::string& homeDir, const ProgressFn& onProgress) {
    home = homeDir;
    mkdir((home + "/.ryanos").c_str(), 0755);
    mkdir((home + "/.ryanos/logs").c_str(), 0755);
    if (onProgress) onProgress(0.08f, "Sorting USB games...");
    autoArrangeRoms();
    reload(onProgress);
}

int Catalog::autoArrangeRoms() {
    static const std::pair<const char*, const char*> kExtMap[] = {
        {"gba", "gba"}, {"gbc", "gbc"}, {"gb", "gb"}, {"nds", "nds"},
        {"n64", "n64"}, {"z64", "n64"}, {"v64", "n64"},
        {"nes", "nes"}, {"fds", "nes"},
        {"sfc", "snes"}, {"smc", "snes"},
        {"md", "genesis"}, {"gen", "genesis"}, {"smd", "genesis"},
        {"gg", "gg"}, {"sms", "sms"},
        {"pce", "pcengine"}, {"ngp", "ngp"}, {"ngc", "ngp"},
        {"ws", "wswan"}, {"wsc", "wswan"}, {"lnx", "lynx"}, {"lyx", "lynx"},
        {"a78", "atari7800"}, {"a26", "atari2600"},
        {"a52", "atari5200"}, {"atr", "atari5200"}, {"xex", "atari5200"}, {"xfd", "atari5200"},
        {"d64", "c64"}, {"t64", "c64"}, {"prg", "c64"}, {"crt", "c64"}, {"g64", "c64"}, {"p00", "c64"},
        {"tzx", "zxspectrum"}, {"z80", "zxspectrum"}, {"sna", "zxspectrum"}, {"rzx", "zxspectrum"}, {"scl", "zxspectrum"}, {"trd", "zxspectrum"},
        {"cdt", "amstradcpc"}, {"cpr", "amstradcpc"},
        {"adf", "amiga"}, {"adz", "amiga"}, {"dms", "amiga"}, {"ipf", "amiga"}, {"hdf", "amiga"}, {"lha", "amiga"},
        {"mx1", "msx"}, {"mx2", "msx"}, {"col", "coleco"},
        {"dim", "x68000"}, {"d88", "x68000"}, {"hdm", "x68000"}, {"2hd", "x68000"}, {"xdf", "x68000"},
        {"scummvm", "scummvm"},
        {"wl6", "ecwolf"}, {"wl1", "ecwolf"}, {"sod", "ecwolf"}, {"sdm", "ecwolf"}, {"n3d", "ecwolf"},
        {"tic", "tic80"}, {"ldb", "easyrpg"}, {"easyrpg", "easyrpg"},
        {"mgw", "gameandwatch"}, {"min", "pokemini"},
        {"vb", "virtualboy"}, {"vboy", "virtualboy"},
        {"vec", "vectrex"}, {"chf", "channelf"}, {"o2", "odyssey2"},
        {"cdi", "dreamcast"}, {"gdi", "dreamcast"},
        {"chd", "psx"}, {"pbp", "psx"}, {"cue", "psx"}, {"iso", "psx"},
        {"cso", "psp"}, {"wad", "doom"},
        {"exe", "dos"}, {"bat", "dos"}, {"com", "dos"},
    };
    int moved = 0;
    const std::string romRoot = home + "/roms";
    mkdir(romRoot.c_str(), 0755);
    for (const std::string& srcDir : {romRoot, home + "/drop", home + "/games"}) {
        DIR* dp = opendir(srcDir.c_str());
        if (!dp) continue;
        std::vector<std::pair<std::string, std::string>> moves;
        while (struct dirent* ent = readdir(dp)) {
            std::string fn = ent->d_name;
            if (fn.empty() || fn[0] == '.') continue;
            std::string full = srcDir + "/" + fn;
            if (!fileExists(full)) continue;
            std::string ex = extLower(fn);
            for (const auto& [ext, folder] : kExtMap) {
                if (ex == ext) {
                    moves.push_back({full, romRoot + "/" + folder + "/" + fn});
                    mkdir((romRoot + "/" + folder).c_str(), 0755);
                    break;
                }
            }
        }
        closedir(dp);
        // If a .cue file is being moved, move any matching .bin tracks with it so PS1 games stay intact!
        std::vector<std::pair<std::string, std::string>> binMoves;
        for (const auto& [from, to] : moves) {
            if (extLower(from) != "cue") continue;
            std::string cueStem = lowerStr(stemOf(from));
            size_t sl = to.rfind('/');
            std::string targetDir = sl == std::string::npos ? romRoot : to.substr(0, sl);
            DIR* dp2 = opendir(srcDir.c_str());
            if (!dp2) continue;
            while (struct dirent* ent = readdir(dp2)) {
                std::string bn = ent->d_name;
                if (extLower(bn) != "bin") continue;
                std::string lbn = lowerStr(stemOf(bn));
                if (lbn == cueStem || lbn.rfind(cueStem + " ", 0) == 0 || lbn.rfind(cueStem + "(", 0) == 0) {
                    binMoves.push_back({srcDir + "/" + bn, targetDir + "/" + bn});
                }
            }
            closedir(dp2);
        }
        for (const auto& bm : binMoves) moves.push_back(bm);
        for (const auto& [from, to] : moves) {
            if (fileExists(to)) continue;  // Never overwrite an existing ROM!
            if (rename(from.c_str(), to.c_str()) == 0) ++moved;
        }
    }
    return moved;
}

void Catalog::loadFavorites() {
    favorites.clear();
    std::ifstream in(favPath());
    std::string line;
    while (std::getline(in, line)) {
        line = trimStr(line);
        if (!line.empty()) favorites.insert(line);
    }
}

void Catalog::saveFavorites() const {
    mkdir((home + "/.ryanos").c_str(), 0755);
    std::ofstream out(favPath());
    for (const auto& id : favorites) out << id << "\n";
}

void Catalog::loadStats() {
    stats.clear();
    std::ifstream in(statsPath());
    std::string line;
    while (std::getline(in, line)) {
        auto parts = splitChar(line, '\t');
        if (parts.size() >= 4) {
            StatEntry s;
            s.launches = std::atoi(parts[1].c_str());
            s.lastPlayed = std::atoll(parts[2].c_str());
            s.totalSecs = std::atoi(parts[3].c_str());
            stats[parts[0]] = s;
        }
    }
}

void Catalog::reload(const ProgressFn& onProgress) {
    loadFavorites();
    loadStats();
    loadSettings();
    games.clear();
    consoles.clear();
    if (onProgress) onProgress(0.15f, "Reading consoles...");

    // Parse user overrides FIRST (~/apps.puppy + ~/.local/share/applications/*.puppy) so custom cores
    // like dosbox_pure_libretro.so NEVER get shadowed by stock /usr/share/puppy/apps.puppy defaults!
    std::vector<std::string> puppyFiles;
    puppyFiles.push_back(home + "/apps.puppy");
    if (DIR* pd = opendir((home + "/.local/share/applications").c_str())) {
        while (struct dirent* ent = readdir(pd)) {
            std::string fn = ent->d_name;
            if (extLower(fn) == "puppy") puppyFiles.push_back(home + "/.local/share/applications/" + fn);
        }
        closedir(pd);
    }
    if (fileExists("/usr/share/puppy/apps.puppy")) puppyFiles.push_back("/usr/share/puppy/apps.puppy");

    auto expandTilde = [&](std::string s) {
        if (s == "~") return home;
        if (s.rfind("~/", 0) == 0) return home + s.substr(1);
        return replaceAll(s, " ~/", " " + home + "/");
    };

    std::vector<PuppyEntry> sections;
    for (const auto& pf : puppyFiles) {
        std::ifstream in(pf);
        if (!in) continue;
        PuppyEntry cur;
        bool inSec = false;
        std::string line;
        auto flush = [&]() {
            if (inSec && !cur.name.empty()) sections.push_back(cur);
            cur = {};
        };
        while (std::getline(in, line)) {
            line = trimStr(line);
            if (line.empty() || line[0] == '#') continue;
            if (line[0] == '[' && line.back() == ']') {
                flush();
                inSec = true;
                cur.isEntry = (lowerStr(line) == "[entry]");
                continue;
            }
            size_t eq = line.find('=');
            if (eq == std::string::npos) continue;
            std::string k = trimStr(line.substr(0, eq));
            std::string v = trimStr(line.substr(eq + 1));
            if (k == "NAME") cur.name = v;
            else if (k == "CATEGORY") cur.category = v;
            else if (k == "TERMINAL") cur.terminal = (v == "1" || lowerStr(v) == "true");
            else if (k == "EXECUTE_COMMAND" || k == "COMMAND") cur.cmd = expandTilde(v);
            else if (k == "ENTRY_DIRECTORIES") {
                cur.dirs = splitChar(v, ';');
                for (auto& d : cur.dirs) d = expandTilde(d);
            } else if (k == "ENTRY_EXTENSIONS") {
                cur.exts = splitChar(v, ';');
                for (auto& e : cur.exts) {
                    if (!e.empty() && e[0] == '.') e = e.substr(1);
                    e = lowerStr(e);
                }
            } else if (k == "ENTRY_ICONS_DIRECTORIES") {
                cur.imgDirs = splitChar(v, ';');
                for (auto& d : cur.imgDirs) d = expandTilde(d);
            }
        }
        flush();
    }

    // Track known console folders (even if empty on an OS-only card!)
    std::unordered_map<std::string, std::string> dirHints;
    std::unordered_set<std::string> seenIds;
    std::vector<std::string> knownOrder;
    std::unordered_set<std::string> knownSet;

    auto registerConsole = [&](const std::string& canon, const std::string& dir) {
        if (knownSet.insert(canon).second) knownOrder.push_back(canon);
        if (!dir.empty() && dirHints.find(canon) == dirHints.end()) {
            std::string d = dir;
            if (d.rfind(home, 0) == 0) d = "HOME" + d.substr(home.size());
            dirHints[canon] = d;
        }
    };

    size_t secTotal = std::max<size_t>(1, sections.size());
    size_t secDone = 0;
    for (const auto& sec : sections) {
        ++secDone;
        if (onProgress) {
            float pct = 0.18f + 0.72f * (float(secDone) / float(secTotal));
            onProgress(pct, "Loading " + shortRailName(canonicalName(sec.name)) + "...");
        }
        std::string lcat = lowerStr(sec.category);
        std::string lname = lowerStr(sec.name);
        // Single-app [ENTRY] items (Reboot, System Settings, RetroArch, AlsaMixer, Lsblk, etc.)
        // go neatly into ONE "Extras" sidebar section instead of cluttering the main console rail!
        bool isUtilityCat = (lcat == "system" || lcat == "terminal" || lcat == "tools" ||
                             lcat == "emulators/frontends" || lcat.find("tool") != std::string::npos ||
                             lname == "emulators/frontends" || lname.find("book") != std::string::npos);
        // Single-app [ENTRY] games (CATEGORY=Games, e.g. 2048 & Mr. Boom) go right into "Ports" beside BRICKWAY!
        if (sec.isEntry && sec.dirs.empty() && lcat == "games") {
            if (lname == "brickway" && fileExists(home + "/ports/brickway/brickway")) continue;
            if (!sec.cmd.empty() && sec.cmd != "nope") {
                std::string pid = "port:" + lname;
                if (seenIds.insert(pid).second) {
                    registerConsole("Ports", home + "/ports");
                    Game pg;
                    pg.id = pid;
                    pg.title = sec.name;
                    pg.console = "Ports";
                    pg.tag = "PORT";
                    pg.accent = 0xF59E0B;
                    pg.cmd = sec.cmd;
                    pg.terminal = false;
                    // Auto-pick cover art from HOME/ports/covers/<name>.png (or sanitized slug)
                    std::string slug;
                    for (char ch : lname) {
                        if (std::isalnum((unsigned char)ch)) slug += ch;
                        else if (ch == ' ' || ch == '-' || ch == '_') slug += '_';
                    }
                    for (const std::string& cp : {
                             home + "/ports/covers/" + sec.name + ".png",
                             home + "/ports/covers/" + lname + ".png",
                             home + "/ports/covers/" + slug + ".png"}) {
                        if (fileExists(cp)) { pg.artPath = cp; break; }
                    }
                    pg.favorite = favorites.count(pid) > 0;
                    auto st = stats.find(pid);
                    if (st != stats.end()) {
                        pg.launches = st->second.launches;
                        pg.lastPlayed = st->second.lastPlayed;
                        pg.totalSecs = st->second.totalSecs;
                    }
                    games.push_back(std::move(pg));
                }
            }
            continue;
        }
        if ((sec.isEntry && sec.dirs.empty()) || (isUtilityCat && sec.dirs.empty())) {
            // Skip BRICKWAY here when the native port is registered under Ports (avoid duplicate!)
            if (lname == "brickway" && fileExists(home + "/ports/brickway/brickway")) continue;
            if (!sec.cmd.empty() && sec.cmd != "nope") {
                std::string eid = "extra:" + lname;
                if (seenIds.insert(eid).second) {
                    Game eg;
                    eg.id = eid;
                    eg.title = sec.name;
                    eg.console = "Extras";
                    eg.tag = sec.terminal ? "TERM" : "APP";
                    eg.accent = 0x94A3B8;
                    eg.cmd = sec.cmd;
                    eg.terminal = sec.terminal;
                    eg.favorite = favorites.count(eid) > 0;
                    auto st = stats.find(eid);
                    if (st != stats.end()) {
                        eg.launches = st->second.launches;
                        eg.lastPlayed = st->second.lastPlayed;
                        eg.totalSecs = st->second.totalSecs;
                    }
                    games.push_back(std::move(eg));
                }
            }
            continue;
        }
        if (isUtilityCat) continue;
        // Never fall back to stock /usr/share/puppy/apps.puppy DOSBox (references missing dosbox_libretro.so!)
        if (sec.name == "DOSBox" && sec.cmd.find("dosbox_libretro.so") != std::string::npos) continue;
        std::string canon = canonicalName(sec.name);
        if (!sec.dirs.empty()) registerConsole(canon, sec.dirs[0]);
        else registerConsole(canon, "");

        for (const auto& dir : sec.dirs) {
            if (!dirExists(dir)) continue;
            auto gl = readGamelist(dir);
            // Index image directories ONCE (turns ~60,000 FAT32 stat() calls into ~25 readdir() calls!)
            std::vector<std::string> allImgDirs = sec.imgDirs;
            allImgDirs.push_back(dir + "/downloaded_images");
            allImgDirs.push_back(dir + "/images");
            allImgDirs.push_back(dir + "/media/images");
            auto imgIdx = indexImages(allImgDirs);

            DIR* dp = opendir(dir.c_str());
            if (!dp) continue;
            while (struct dirent* ent = readdir(dp)) {
                std::string fn = ent->d_name;
                if (fn.empty() || fn[0] == '.') continue;
                if (ent->d_type == DT_DIR) continue;
                std::string full = dir + "/" + fn;
                if (ent->d_type == DT_UNKNOWN && !fileExists(full)) continue;
                std::string ex = extLower(fn);
                if (!sec.exts.empty() && std::find(sec.exts.begin(), sec.exts.end(), ex) == sec.exts.end()) continue;
                std::string stem = stemOf(fn);
                if (lowerStr(stem) == "gamelist") continue;

                std::string id = canon + ":" + fn;
                if (!seenIds.insert(id).second) continue;

                Game g;
                g.id = id;
                g.console = canon;
                g.tag = consoleTag(canon);
                g.accent = consoleAccent(canon);
                g.romPath = full;
                g.title = cleanDisplayTitle(stem);
                std::string lstem = lowerStr(stem);
                auto it = gl.find(lstem);
                if (it != gl.end()) {
                    if (!it->second.first.empty()) g.title = cleanDisplayTitle(it->second.first);
                    if (!it->second.second.empty()) g.artPath = it->second.second;
                }
                if (g.artPath.empty()) {
                    auto im = imgIdx.find(lstem);
                    if (im != imgIdx.end()) g.artPath = im->second;
                }

                std::string cmd = sec.cmd;
                if (cmd.find("%s") != std::string::npos) cmd = replaceAll(cmd, "%s", shellQuote(full));
                else if (cmd.find("%f") != std::string::npos) cmd = replaceAll(cmd, "%f", shellQuote(full));
                else if (!cmd.empty()) cmd += " " + shellQuote(full);
                g.cmd = cmd;

                g.favorite = favorites.count(g.id) > 0;
                auto st = stats.find(g.id);
                if (st != stats.end()) {
                    g.launches = st->second.launches;
                    g.lastPlayed = st->second.lastPlayed;
                    g.totalSecs = st->second.totalSecs;
                }
                if (!g.cmd.empty()) games.push_back(std::move(g));
            }
            closedir(dp);
        }
    }

    // Native port: BRICKWAY v4 if present!
    std::string bwBin = home + "/ports/brickway/brickway";
    if (fileExists(bwBin)) {
        registerConsole("Ports", home + "/ports");
        Game bw;
        bw.id = "port:brickway";
        bw.title = "BRICKWAY";
        bw.console = "Ports";
        bw.tag = "PORT";
        bw.accent = 0xF59E0B;
        bw.desc = "Native 3D LEGO-inspired city racer";
        bw.cmd = "cd " + shellQuote(home + "/ports/brickway") + " && ./brickway";
        for (const char* ap : {"/ports/brickway/cover.png", "/ports/brickway/assets/cover.png"}) {
            if (fileExists(home + ap)) { bw.artPath = home + ap; break; }
        }
        bw.favorite = favorites.count(bw.id) > 0;
        auto st = stats.find(bw.id);
        if (st != stats.end()) {
            bw.launches = st->second.launches;
            bw.lastPlayed = st->second.lastPlayed;
            bw.totalSecs = st->second.totalSecs;
        }
        games.push_back(std::move(bw));
    }

    std::sort(games.begin(), games.end(), [](const Game& a, const Game& b) {
        return lowerStr(a.title) < lowerStr(b.title);
    });

    // Save virtual buckets at top; show ONLY game players with >= 1 game, sorted by game count (DESC)!
    consoles.clear();
    ConsoleBucket cont{"continue", "Continue", "Recently Played", "REC", "HOME/roms", 0x38BDF8, true, {}, 0};
    ConsoleBucket fav{"favorites", "Favorites", "Favorites और Stars", "FAV", "HOME/roms", 0xFBBF24, true, {}, 0};
    ConsoleBucket all{"all", "All Games", "All Games और Ports", "ALL", "HOME/roms", 0x22D3EE, true, {}, 0};
    for (int i = 0; i < (int)games.size(); ++i) {
        if (games[i].favorite) fav.games.push_back(i);
        if (games[i].launches > 0) cont.games.push_back(i);
    }
    std::sort(cont.games.begin(), cont.games.end(), [&](int a, int b) {
        return games[a].lastPlayed > games[b].lastPlayed;
    });

    std::vector<ConsoleBucket> nonEmpty;
    for (const auto& canon : knownOrder) {
        ConsoleBucket b;
        b.key = canon;
        b.name = shortRailName(canon);
        b.fullName = canon;
        b.tag = consoleTag(canon);
        b.accent = consoleAccent(canon);
        b.dirHint = dirHints.count(canon) ? dirHints[canon] : "HOME/roms";
        std::unordered_map<std::string, int> bestByTitle;
        for (int i = 0; i < (int)games.size(); ++i) {
            if (games[i].console != canon) continue;
            if (!hideDupes) {
                b.games.push_back(i);
            } else {
                std::string k = lowerStr(games[i].title);
                auto it = bestByTitle.find(k);
                if (it == bestByTitle.end()) {
                    bestByTitle[k] = int(b.games.size());
                    b.games.push_back(i);
                } else {
                    int prevIdx = b.games[it->second];
                    if (regionRank(games[i].romPath) < regionRank(games[prevIdx].romPath) ||
                        (!games[i].artPath.empty() && games[prevIdx].artPath.empty())) {
                        b.games[it->second] = i;
                    }
                }
            }
        }
        if (!b.games.empty()) {
            for (int gi : b.games) all.games.push_back(gi);
            nonEmpty.push_back(std::move(b));
        }
    }
    std::sort(all.games.begin(), all.games.end(), [&](int a, int b) {
        return lowerStr(games[a].title) < lowerStr(games[b].title);
    });
    consoles.push_back(cont);
    consoles.push_back(fav);
    consoles.push_back(all);
    std::sort(nonEmpty.begin(), nonEmpty.end(), [](const ConsoleBucket& a, const ConsoleBucket& b) {
        if (a.games.size() != b.games.size()) return a.games.size() > b.games.size();
        return lowerStr(a.name) < lowerStr(b.name);
    });
    for (auto& b : nonEmpty) consoles.push_back(std::move(b));

    // Place all bundled system/terminal/utility apps in ONE clean "Extras" section at the bottom!
    ConsoleBucket extras{"extras", "Extras", "Extras — Apps और Tools", "EXT", "apps.puppy", 0x94A3B8, false, {}, 0};
    for (int i = 0; i < (int)games.size(); ++i) {
        if (games[i].console == "Extras") extras.games.push_back(i);
    }
    if (!extras.games.empty()) consoles.push_back(std::move(extras));
    if (onProgress) onProgress(1.0f, "Ready!");
}

void Catalog::loadSettings() {
    std::ifstream in(settingsPath());
    if (!in) return;
    std::string line;
    while (std::getline(in, line)) {
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string k = trimStr(line.substr(0, eq));
        std::string v = trimStr(line.substr(eq + 1));
        if (k == "theme") theme = std::clamp(std::atoi(v.c_str()), 0, int(Theme::Count) - 1);
        else if (k == "sfx") sfxEnabled = (v != "0" && lowerStr(v) != "false");
        else if (k == "hide_dupes") hideDupes = (v == "1" || lowerStr(v) == "true");
    }
}

void Catalog::saveSettings() const {
    mkdir((home + "/.ryanos").c_str(), 0755);
    std::ofstream out(settingsPath());
    out << "theme=" << theme << "\n";
    out << "sfx=" << (sfxEnabled ? 1 : 0) << "\n";
    out << "hide_dupes=" << (hideDupes ? 1 : 0) << "\n";
}

void Catalog::rebuildBuckets() {
    if (consoles.size() < 2) return;
    consoles[0].games.clear();
    consoles[1].games.clear();
    for (int i = 0; i < (int)games.size(); ++i) {
        if (games[i].launches > 0) consoles[0].games.push_back(i);
        if (games[i].favorite) consoles[1].games.push_back(i);
    }
    std::sort(consoles[0].games.begin(), consoles[0].games.end(), [&](int a, int b) {
        return games[a].lastPlayed > games[b].lastPlayed;
    });
}

void Catalog::toggleFavorite(const std::string& id) {
    bool add = favorites.count(id) == 0;
    if (add) favorites.insert(id);
    else favorites.erase(id);
    for (auto& g : games) {
        if (g.id == id) g.favorite = add;
    }
    saveFavorites();
    rebuildBuckets();
}

std::vector<int> Catalog::search(const std::string& query) const {
    std::string q = lowerStr(trimStr(query));
    std::vector<int> prefix, contains;
    for (int i = 0; i < (int)games.size(); ++i) {
        if (q.empty()) {
            if ((int)prefix.size() < 120) prefix.push_back(i);
            continue;
        }
        std::string lt = lowerStr(games[i].title);
        std::string lc = lowerStr(games[i].console) + " " + lowerStr(games[i].tag);
        size_t p = lt.find(q);
        if (p == 0) prefix.push_back(i);
        else if (p != std::string::npos || lc.find(q) != std::string::npos) contains.push_back(i);
    }
    for (int idx : contains) prefix.push_back(idx);
    if (prefix.size() > 120) prefix.resize(120);
    return prefix;
}

}  // namespace ryan
