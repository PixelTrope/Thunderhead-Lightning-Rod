// Administrative rights of the agent process: detection, self-elevation through
// UAC, and the elevated logon task that keeps every later start elevated.
#pragma once
#include <string>

// Whether this Windows has User Account Control (Vista and later).
bool uacPresent();
// Whether this process holds administrative rights: an elevated token where UAC
// exists, membership of Administrators where it does not (XP).
bool processElevated();
// Starts a new copy of this executable through the runas verb; UAC asks for
// consent at the console and the call waits for the answer. True when the copy
// started; err says why not (for example cancelled at the prompt). The caller
// releases the single-instance mutex before, and takes it again on failure.
bool startElevatedCopy(std::string& err);
// Makes the elevated start permanent: registers the scheduled task LightningRod
// (at log on of any user, group Users, highest privileges, no time limit) when
// it is missing or differs, and removes Run-key values and Startup-folder
// shortcuts of this user and the machine that point at this executable, since
// those would start an un-elevated copy first. For an elevated process on a
// Windows with UAC. Returns what was done, for the log.
std::string installElevatedAutostart();
