#pragma once

#include <windows.h>
#include <string>

namespace tlr {

// Reads temperatures from a running SpeedFan through the shared memory block
// it publishes: file mapping SFSharedMemory_ALM, layout version 1, packed:
// WORD version, WORD flags, int MemSize, int handle, WORD NumTemps, WORD
// NumFans, WORD NumVolts, int temps[32] in hundredths of a degree Celsius,
// int fans[32], int volts[32]. The block carries no sensor names; the hottest
// plausible temperature is taken as the processor, which on a render node is
// the hottest part (an absent sensor reads a large negative value).
class SpeedFanReader {
public:
    SpeedFanReader();
    // Hottest reading in tenths of a degree Celsius; false when SpeedFan is not
    // running or publishes no plausible value yet.
    bool read(int& tenthsC);
    // When speedfan.exe is not running, start the installed one (Program
    // Files\SpeedFan\speedfan.exe), at most once every ten minutes. Returns a
    // line for the log, empty when nothing was done.
    std::string startIfNeeded();
private:
    unsigned long long lastStartMs_;
    bool missingLogged_;
};

} // namespace tlr
