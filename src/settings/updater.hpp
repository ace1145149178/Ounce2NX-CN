// In-app updater: check the localization fork's latest GitHub release and
// download its NRO to a staged file, applied on the next launch.
#pragma once

#include <functional>
#include <string>

namespace o2n::ui::updater
{
// Called once from main() with argv[0] so we can find our own NRO file.
void setSelfArg(const char* argv0);

// The running NRO (argv[0] on the console), and the staged new file next to it.
std::string selfNroPath();
std::string stagedPath();
std::string backupPath();

// Current app version (O2N_UI_VERSION, e.g. "0.1.5") and the latest release tag
// from GitHub. Both return an empty string on failure.
std::string currentVersion();
std::string latestVersion();  // blocking: call from a worker thread

// Compare versions numerically ("v0.1.6-zh-CN" > "0.1.5"). >0 means a newer.
int compareVersions(const std::string& a, const std::string& b);

struct DownloadResult
{
    bool ok = false;
    std::string version;  // the tag that was downloaded
    std::string error;
};
// Download the latest release's Ounce2NX-cn.nro to stagedPath().
// Blocking: call from a worker thread.
DownloadResult downloadLatest();

// Called at startup: if a staged update is present and newer, back up the
// running NRO and replace it with the staged one. Returns true if applied.
bool applyPending();
// Called at startup after applyPending: a previous update that reached this
// point means the new NRO started successfully, so its backup can be removed.
void confirmRunning();
}
