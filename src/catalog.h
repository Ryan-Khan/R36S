#pragma once

#include <functional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "types.h"

namespace ryan {

struct StatEntry {
    int launches = 0;
    int64_t lastPlayed = 0;
    int totalSecs = 0;
};

using ProgressFn = std::function<void(float pct, const std::string& label)>;

class Catalog {
public:
    void init(const std::string& homeDir, const ProgressFn& onProgress = nullptr);
    void reload(const ProgressFn& onProgress = nullptr);
    int autoArrangeRoms();  // Moves loose ROMs in HOME/roms, HOME/drop, HOME/games -> HOME/roms/<console>/
    void toggleFavorite(const std::string& id);
    void saveFavorites() const;
    void loadStats();
    void loadSettings();
    void saveSettings() const;
    std::vector<int> search(const std::string& query) const;

    std::string home;
    std::vector<Game> games;
    std::vector<ConsoleBucket> consoles;
    std::unordered_set<std::string> favorites;
    std::unordered_map<std::string, StatEntry> stats;
    int theme = 0;
    bool sfxEnabled = true;
    bool hideDupes = false;

private:
    std::string favPath() const { return home + "/.ryanos/favorites.txt"; }
    std::string statsPath() const { return home + "/.ryanos/stats.tsv"; }
    std::string settingsPath() const { return home + "/.ryanos/settings.ini"; }
    void rebuildBuckets();
    void loadFavorites();
    static std::string shellQuote(const std::string& s);
    static std::string stemOf(const std::string& path);
    static std::string extLower(const std::string& path);
    static std::unordered_map<std::string, std::string> indexImages(const std::vector<std::string>& dirs);
    static std::unordered_map<std::string, std::pair<std::string, std::string>> readGamelist(const std::string& dir);
};

}  // namespace ryan
