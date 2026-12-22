#pragma once

#include <string>

#include "types.h"

namespace ryan {

struct SysStatus {
    int batteryPct = 100;
    bool charging = false;
    int volumePct = 70;
    int brightnessPct = 80;
    int memAvailMb = 310;
    int memTotalMb = 512;
    bool usbConnected = false;
    std::string clockStr = "12:00";
    std::string lastCrashSummary;
    std::string lastCrashLog;
    bool hasCrashNotice = false;
};

class System {
public:
    void init(const std::string& homeDir);
    void poll();
    void adjustVolume(int delta);
    void adjustBrightness(int delta);
    void freeMemory();
    void dismissCrashNotice();
    void loadCrashInfo();
    bool launchGame(const Game& g, std::string* errOut = nullptr);
    void reboot();
    void powerOff();

    SysStatus status;

private:
    std::string home_;
    std::string readTrim(const std::string& path) const;
    void writeWrapperScript();
    static std::string shellQuote(const std::string& s);
};

}  // namespace ryan
