#include "sys.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <dirent.h>
#include <fstream>
#include <sstream>
#include <sys/stat.h>
#include <unistd.h>

namespace ryan {

std::string System::shellQuote(const std::string& s) {
    std::string out = "'";
    for (char c : s) {
        if (c == '\'') out += "'\\''";
        else out += c;
    }
    out += "'";
    return out;
}

std::string System::readTrim(const std::string& path) const {
    std::ifstream in(path);
    if (!in) return {};
    std::string line;
    std::getline(in, line);
    return trimStr(line);
}

void System::writeWrapperScript() {
    std::string dir = home_ + "/.ryanos";
    mkdir(dir.c_str(), 0755);
    mkdir((dir + "/logs").c_str(), 0755);
    std::string wp = dir + "/run_game.sh";
    std::ofstream out(wp);
    // Anti-crash wrapper: no core dumps, clean stats tracking, persistent crash diagnostics!
    out << R"SH(#!/bin/sh
export PATH="/usr/local/bin:/usr/bin:/bin:/usr/local/sbin:/usr/sbin:/sbin:$PATH"
[ -r /etc/profile.d/sdl_controller.sh ] && . /etc/profile.d/sdl_controller.sh
ID="$1"
TITLE="$2"
CMD="$3"
RYDIR="$HOME/.ryanos"
STATS="$RYDIR/stats.tsv"
mkdir -p "$RYDIR/logs"
ulimit -c 0 2>/dev/null || true

# Flush reclaimable cache right before starting heavy emulators (prevents OOM drops!)
sync
if [ -w /proc/sys/vm/drop_caches ]; then
    echo 1 > /proc/sys/vm/drop_caches 2>/dev/null || true
fi

# Give sun4i-drm a brief breath to release DRM master after ryanos exits
sleep 0.15 2>/dev/null || true

# Inject -v for RetroArch so silent rc=1 errors appear verbatim!
# Log into RAM (/tmp) so SD card I/O never stutters or balloons during long sessions.
RUN_CMD="$CMD"
case "$RUN_CMD" in
    "retroarch -v "*|"retroarch --verbose "*) ;;
    "retroarch "*) RUN_CMD="retroarch -v ${RUN_CMD#retroarch }" ;;
esac

GAMELOG="/tmp/ryanos_last_game.log"
: > "$GAMELOG" 2>/dev/null || GAMELOG="$RYDIR/logs/last_game.log"
T0="$(date +%s)"
# Forward SIGTERM from appctl (START+SELECT) cleanly to the game so saves flush,
# stats.tsv updates, history.log records the real RC, and stale crash notices clear!
CHILD=""
STOP_REQUESTED=0
trap 'STOP_REQUESTED=1; if [ -n "$CHILD" ]; then kill -TERM "$CHILD" 2>/dev/null || true; fi' TERM INT HUP
/bin/sh -c "$RUN_CMD" > "$GAMELOG" 2>&1 &
CHILD=$!
wait "$CHILD"
RC=$?
while kill -0 "$CHILD" 2>/dev/null; do
    wait "$CHILD"
    RC=$?
done
trap - TERM INT HUP
T1="$(date +%s)"
DUR=$((T1 - T0))
[ "$DUR" -lt 0 ] && DUR=0

# Keep only last 45 lines on SD card (capped, tiny, fast) AND append to persistent history.log!
tail -n 45 "$GAMELOG" > "$RYDIR/logs/last_game.log" 2>/dev/null || true
cat "$RYDIR/logs/last_game.log" 2>/dev/null || true
{
    echo "[$(date)] $TITLE ($ID) rc=$RC dur=${DUR}s"
    if [ "$RC" -ne 0 ] && [ "$RC" -ne 143 ] && [ "$RC" -ne 130 ]; then
        grep -iE '\[ERROR\]|Cannot open|Failed to|Permission denied|No such file|not found' "$GAMELOG" 2>/dev/null | tail -n 3 || true
    fi
} >> "$RYDIR/logs/history.log" 2>/dev/null || true
# Cap history.log to last 200 lines so it stays small and readable forever
if [ -f "$RYDIR/logs/history.log" ]; then
    tail -n 200 "$RYDIR/logs/history.log" > "$RYDIR/logs/history.log.tmp" 2>/dev/null && mv -f "$RYDIR/logs/history.log.tmp" "$RYDIR/logs/history.log"
fi

# Update stats.tsv atomically
if [ -n "$ID" ]; then
    TMP="$STATS.tmp"
    awk -F'\t' -v id="$ID" -v t1="$T1" -v dur="$DUR" '
        BEGIN { found=0 }
        $1==id { printf "%s\t%d\t%d\t%d\n", $1, $2+1, t1, $4+dur; found=1; next }
        NF>=4 { print }
        END { if(!found) printf "%s\t1\t%d\t%d\n", id, t1, dur }
    ' "$STATS" 2>/dev/null > "$TMP" || printf "%s\t1\t%d\t%d\n" "$ID" "$T1" "$DUR" > "$TMP"
    mv -f "$TMP" "$STATS"
fi

# Clear stale crash notice on clean exit / intentional START+SELECT stop; otherwise capture real crash!
if [ "$STOP_REQUESTED" -eq 1 ] || [ "$RC" -eq 0 ] || [ "$RC" -eq 143 ] || [ "$RC" -eq 130 ]; then
    rm -f "$RYDIR/last_crash.notice" 2>/dev/null || true
else
    REASON="Exit code $RC"
    [ "$RC" -eq 137 ] && REASON="Killed (likely Out-of-Memory OOM, rc=137)"
    [ "$RC" -eq 139 ] && REASON="Segfault (SIGSEGV, rc=139)"
    [ "$RC" -eq 134 ] && REASON="Aborted (SIGABRT, rc=134)"
    ERR_LINE="$(grep -iE '\[ERROR\]|Cannot open|Failed to|Permission denied|No such file|not found' "$GAMELOG" 2>/dev/null | tail -n 1 | cut -c1-120 || true)"
    [ -n "$ERR_LINE" ] && REASON="$REASON | $ERR_LINE"
    {
        echo "=== $TITLE ($ID) ==="
        echo "Reason: $REASON"
        echo "Duration: ${DUR}s | Time: $(date)"
        echo "Cmd: $RUN_CMD"
        echo "--- Error Lines (key) ---"
        grep -iE '\[ERROR\]|\[WARN\].*fail|Cannot open|Failed to|No such file|not found' "$GAMELOG" 2>/dev/null | tail -n 10 || true
        echo "--- last_game.log (tail) ---"
        tail -n 20 "$GAMELOG" 2>/dev/null || true
        echo "--- dmesg OOM/crash check ---"
        dmesg 2>/dev/null | grep -iE "oom|killed process|segfault|out of memory|panic" | tail -n 8 || true
    } > "$RYDIR/logs/last_crash.log"
    echo "$TITLE • $REASON" > "$RYDIR/last_crash.notice"
fi
[ "$GAMELOG" = "/tmp/ryanos_last_game.log" ] && rm -f "$GAMELOG" 2>/dev/null || true
exit "$RC"
)SH";
    out.close();
    chmod(wp.c_str(), 0755);
}

void System::loadCrashInfo() {
    std::string notice = readTrim(home_ + "/.ryanos/last_crash.notice");
    status.hasCrashNotice = !notice.empty();
    status.lastCrashSummary = notice;
    std::ifstream in(home_ + "/.ryanos/logs/last_crash.log");
    if (in) {
        std::ostringstream ss;
        ss << in.rdbuf();
        status.lastCrashLog = ss.str();
    } else {
        status.lastCrashLog = "No crashes recorded — सब बढ़िया चल रहा है!";
    }
}

void System::dismissCrashNotice() {
    unlink((home_ + "/.ryanos/last_crash.notice").c_str());
    status.hasCrashNotice = false;
    status.lastCrashSummary.clear();
}

void System::init(const std::string& homeDir) {
    home_ = homeDir;
    writeWrapperScript();
    loadCrashInfo();
    poll();
}

void System::poll() {
    // Battery
    if (DIR* dp = opendir("/sys/class/power_supply")) {
        while (struct dirent* e = readdir(dp)) {
            if (e->d_name[0] == '.') continue;
            std::string base = std::string("/sys/class/power_supply/") + e->d_name;
            std::string cap = readTrim(base + "/capacity");
            if (!cap.empty()) {
                status.batteryPct = std::clamp(std::atoi(cap.c_str()), 0, 100);
                std::string st = readTrim(base + "/status");
                status.charging = (st == "Charging" || st == "Full");
                break;
            }
        }
        closedir(dp);
    }
    // Memory
    std::ifstream mem("/proc/meminfo");
    std::string k;
    long v = 0;
    std::string unit;
    while (mem >> k >> v >> unit) {
        if (k == "MemTotal:") status.memTotalMb = int(v / 1024);
        else if (k == "MemAvailable:") status.memAvailMb = int(v / 1024);
    }
    // Brightness
    if (DIR* dp = opendir("/sys/class/backlight")) {
        while (struct dirent* e = readdir(dp)) {
            if (e->d_name[0] == '.') continue;
            std::string base = std::string("/sys/class/backlight/") + e->d_name;
            int cur = std::atoi(readTrim(base + "/brightness").c_str());
            int mx = std::atoi(readTrim(base + "/max_brightness").c_str());
            if (mx > 0) {
                status.brightnessPct = std::clamp((cur * 100) / mx, 5, 100);
                break;
            }
        }
        closedir(dp);
    }
    // Clock
    time_t now = time(nullptr);
    tm lt{};
    localtime_r(&now, &lt);
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%02d:%02d", lt.tm_hour, lt.tm_min);
    status.clockStr = buf;
    // USB state (check every UDC controller cleanly so any A33 kernel matches)
    bool usbOn = false;
    if (DIR* dp = opendir("/sys/class/udc")) {
        while (struct dirent* e = readdir(dp)) {
            if (e->d_name[0] == '.') continue;
            std::string st = readTrim(std::string("/sys/class/udc/") + e->d_name + "/state");
            if (st == "configured" || st == "CONFIGURED") { usbOn = true; break; }
        }
        closedir(dp);
    }
    if (!usbOn) {
        std::string st = readTrim("/sys/class/android_usb/android0/state");
        usbOn = (st == "configured" || st == "CONFIGURED");
    }
    status.usbConnected = usbOn;
}

void System::adjustVolume(int delta) {
    status.volumePct = std::clamp(status.volumePct + delta, 0, 100);
    std::string cmd = delta > 0 ? "/usr/local/bin/volstep.sh up >/dev/null 2>&1 &"
                                : "/usr/local/bin/volstep.sh down >/dev/null 2>&1 &";
    (void)std::system(cmd.c_str());
}

void System::adjustBrightness(int delta) {
    status.brightnessPct = std::clamp(status.brightnessPct + delta, 10, 100);
    std::string cmd = delta > 0 ? "/usr/local/bin/brightstep.sh up >/dev/null 2>&1 &"
                                : "/usr/local/bin/brightstep.sh down >/dev/null 2>&1 &";
    (void)std::system(cmd.c_str());
}

void System::freeMemory() {
    (void)std::system("sync; [ -w /proc/sys/vm/drop_caches ] && echo 3 > /proc/sys/vm/drop_caches 2>/dev/null || true");
    poll();
}

bool System::launchGame(const Game& g, std::string* errOut) {
    // Run via /bin/sh so FAT32 HOME permissions / noexec can never block execution.
    std::string wrapped = "/bin/sh " + shellQuote(home_ + "/.ryanos/run_game.sh") + " " +
                          shellQuote(g.id) + " " + shellQuote(g.title) + " " + shellQuote(g.cmd);
    std::string logPath = home_ + "/.ryanos/logs/launcher.log";
    mkdir((home_ + "/.ryanos").c_str(), 0755);
    mkdir((home_ + "/.ryanos/logs").c_str(), 0755);
    if (FILE* lf = std::fopen(logPath.c_str(), "a")) {
        std::fprintf(lf, "launch [%s] term=%d (%zuB): %s\n", g.title.c_str(), g.terminal ? 1 : 0, wrapped.size(), g.cmd.c_str());
        std::fclose(lf);
    }
    if (wrapped.size() >= 3900) {
        // goodluckOS appctl rejects requests >= 4000 characters
        if (errOut) *errOut = "Launch command too long (>3900B)";
        if (FILE* lf = std::fopen(logPath.c_str(), "a")) {
            std::fprintf(lf, "ERROR: launch command too long (%zuB >= 3900B)\n", wrapped.size());
            std::fclose(lf);
        }
        return false;
    }
    // /etc/profile omits /usr/local/bin, and /etc/doas.conf explicitly allows:
    //   permit nopass player as root cmd /usr/local/bin/appctl
    // Run synchronously: appctl just writes one line to /run/appd/control FIFO and exits in <5ms!
    const char* termFlag = g.terminal ? "1" : "0";
    std::string cmd = "doas /usr/local/bin/appctl launch-application " + shellQuote(wrapped) + " " +
                      termFlag + " >> " + shellQuote(logPath) + " 2>&1";
    int rc = std::system(cmd.c_str());
    if (rc != 0) {
        if (errOut) *errOut = "appctl failed (rc=" + std::to_string(rc) + ") — check START log";
        if (FILE* lf = std::fopen(logPath.c_str(), "a")) {
            std::fprintf(lf, "ERROR: doas /usr/local/bin/appctl returned rc=%d\n", rc);
            std::fclose(lf);
        }
        return false;
    }
    return true;
}

void System::reboot() {
    (void)std::system("sync; (doas /sbin/reboot || reboot) >/dev/null 2>&1 &");
}

void System::powerOff() {
    (void)std::system("sync; (doas /sbin/poweroff || poweroff) >/dev/null 2>&1 &");
}

}  // namespace ryan
