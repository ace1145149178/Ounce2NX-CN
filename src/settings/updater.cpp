#include "updater.hpp"

#include <curl/curl.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

extern "C" {
#include "switch.h"
}

namespace o2n::ui::updater
{
namespace
{
std::string g_selfArg = "sdmc:/switch/ounce2nx/Ounce2NX-cn.nro";

constexpr const char* API_LATEST =
    "https://api.github.com/repos/ace1145149178/Ounce2NX-CN/releases/latest";
constexpr const char* ASSET_NAME = "Ounce2NX-cn.nro";
constexpr const char* NRO_NAME = "Ounce2NX-cn.nro";

// curl scratch: append to a std::string
size_t writeString(void* data, size_t size, size_t nmemb, void* userp)
{
    auto s = static_cast<std::string*>(userp);
    size_t n = size * nmemb;
    s->append(static_cast<const char*>(data), n);
    return n;
}

std::string httpGet(const std::string& url, long* outCode)
{
    std::string body;
    CURL* curl = curl_easy_init();
    if (!curl) {
        return body;
    }
    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "User-Agent: o2n-zh-updater");
    headers = curl_slist_append(headers, "Accept: application/vnd.github+json");
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeString);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &body);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 10L);
    CURLcode rc = curl_easy_perform(curl);
    if (outCode) {
        *outCode = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, outCode);
    }
    if (rc != CURLE_OK) {
        body.clear();
    }
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    return body;
}

// Very small JSON string-field extractor: find "\"key\" ... : \"value\"".
// Enough for the release fields we need; no external JSON dependency.
bool jsonString(const std::string& text, const std::string& key, std::string& out, size_t from = 0)
{
    std::string needle = "\"" + key + "\"";
    size_t k = text.find(needle, from);
    if (k == std::string::npos) {
        return false;
    }
    size_t colon = text.find(':', k + needle.size());
    if (colon == std::string::npos) {
        return false;
    }
    size_t q = text.find('"', colon + 1);
    if (q == std::string::npos) {
        return false;
    }
    std::string r;
    for (size_t i = q + 1; i < text.size(); i++) {
        char c = text[i];
        if (c == '"') {
            break;
        }
        if (c == '\\' && i + 1 < text.size()) {
            char n = text[++i];
            if (n == 'n') r += '\n';
            else if (n == 't') r += '\t';
            else if (n == 'r') r += '\r';
            else r += n;
        } else {
            r += c;
        }
    }
    out = r;
    return true;
}

// Find the browser_download_url of our asset inside the assets array.
std::string findAssetUrl(const std::string& text)
{
    // Walk objects: each asset has "name" and "browser_download_url".
    size_t pos = 0;
    while (true) {
        std::string name;
        size_t npos = text.find("\"name\"", pos);
        if (npos == std::string::npos) break;
        if (!jsonString(text, "name", name, npos)) break;
        size_t afterName = npos + 6;
        size_t urlpos = text.find("\"browser_download_url\"", afterName);
        std::string url;
        if (urlpos != std::string::npos && jsonString(text, "browser_download_url", url, urlpos)) {
            if (name == ASSET_NAME && !url.empty()) {
                return url;
            }
        }
        pos = urlpos == std::string::npos ? afterName : urlpos + 22;
    }
    return {};
}

bool looksLikeNro(const std::string& path)
{
    FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return false;
    unsigned char hdr[0x14] = {0};
    size_t n = std::fread(hdr, 1, sizeof(hdr), f);
    std::fclose(f);
    if (n < 4) return false;
    auto magicAt = [&](size_t off) {
        return n >= off + 4 && hdr[off] == 'N' && hdr[off+1] == 'R' && hdr[off+2] == 'O' && hdr[off+3] == '0';
    };
    return magicAt(0) || magicAt(0x10);
}

std::string dirname(const std::string& p)
{
    size_t s = p.find_last_of("/\\");
    return s == std::string::npos ? std::string(".") : p.substr(0, s);
}

void writeText(const std::string& path, const std::string& text)
{
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return;
    std::fwrite(text.data(), 1, text.size(), f);
    std::fclose(f);
}

std::string readText(const std::string& path)
{
    FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return {};
    char buf[256] = {0};
    size_t n = std::fread(buf, 1, sizeof(buf) - 1, f);
    std::fclose(f);
    buf[n] = 0;
    return std::string(buf);
}
}  // namespace

void setSelfArg(const char* argv0)
{
    if (argv0 && *argv0) {
        g_selfArg = argv0;
    }
}

std::string selfNroPath()
{
    // argv[0] on the console is like "sdmc:/switch/xxx.nro".
    if (g_selfArg.size() > 5 && g_selfArg.compare(0, 5, "sdmc:") == 0 &&
        g_selfArg.find(".nro") != std::string::npos) {
        return g_selfArg;
    }
    return std::string("sdmc:/switch/ounce2nx/") + NRO_NAME;
}

namespace
{
// Updates and their metadata live in the app's own folder, not beside the NRO.
const char* DOWNLOAD_DIR = "sdmc:/switch/ounce2nx/Download";
}

std::string stagedPath() { return std::string(DOWNLOAD_DIR) + "/" + NRO_NAME + ".new"; }
std::string backupPath() { return std::string(DOWNLOAD_DIR) + "/" + NRO_NAME + ".bak"; }

std::string currentVersion()
{
    return O2N_UI_VERSION;
}

int compareVersions(const std::string& a, const std::string& b)
{
    // Numeric compare of dot-separated leading digits (ignore suffixes).
    auto parts = [](const std::string& s) {
        std::vector<long> v;
        size_t i = 0;
        if (i < s.size() && (s[i] == 'v' || s[i] == 'V')) i++;
        std::string cur;
        while (i < s.size() && ((s[i] >= '0' && s[i] <= '9') || s[i] == '.')) {
            if (s[i] == '.') { v.push_back(cur.empty() ? 0 : std::strtol(cur.c_str(), nullptr, 10)); cur.clear(); }
            else cur += s[i];
            i++;
        }
        v.push_back(cur.empty() ? 0 : std::strtol(cur.c_str(), nullptr, 10));
        return v;
    };
    auto pa = parts(a), pb = parts(b);
    size_t n = pa.size() > pb.size() ? pa.size() : pb.size();
    while (pa.size() < n) pa.push_back(0);
    while (pb.size() < n) pb.push_back(0);
    for (size_t i = 0; i < n; i++) {
        if (pa[i] < pb[i]) return -1;
        if (pa[i] > pb[i]) return 1;
    }
    return 0;
}

std::string latestVersion()
{
    long code = 0;
    std::string body = httpGet(API_LATEST, &code);
    if (body.empty() || (code != 0 && code != 200)) return {};
    std::string tag;
    if (!jsonString(body, "tag_name", tag)) return {};
    return tag;  // e.g. "v0.1.6-zh-CN"
}

DownloadResult downloadLatest()
{
    DownloadResult out;
    long code = 0;
    std::string body = httpGet(API_LATEST, &code);
    if (body.empty() || (code != 0 && code != 200)) {
        out.error = "api";
        return out;
    }
    std::string tag;
    if (!jsonString(body, "tag_name", tag) || tag.empty()) {
        out.error = "tag";
        return out;
    }
    if (compareVersions(tag, currentVersion()) <= 0) {
        out.error = "current";
        out.version = tag;
        return out;
    }
    std::string url = findAssetUrl(body);
    if (url.empty()) {
        out.error = "asset";
        return out;
    }

    std::string staged = stagedPath();
    std::string tmp = staged + ".part";
    std::error_code dirEc;
    std::filesystem::create_directories(DOWNLOAD_DIR, dirEc);
    FILE* f = std::fopen(tmp.c_str(), "wb");
    if (!f) {
        out.error = "open";
        return out;
    }
    CURL* curl = curl_easy_init();
    if (!curl) {
        std::fclose(f);
        out.error = "curl";
        return out;
    }
    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "User-Agent: o2n-zh-updater");
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, f);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 120L);
    CURLcode rc = curl_easy_perform(curl);
    long dcode = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &dcode);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    std::fclose(f);
    if (rc != CURLE_OK || (dcode != 0 && (dcode < 200 || dcode >= 300))) {
        std::remove(tmp.c_str());
        out.error = "download";
        return out;
    }
    if (!looksLikeNro(tmp)) {
        std::remove(tmp.c_str());
        out.error = "invalid";
        return out;
    }
    // Move .part -> .new
    std::error_code ec;
    std::filesystem::rename(tmp, staged, ec);
    if (ec) {
        out.error = "rename";
        return out;
    }
    // Record the pending version.
    writeText(staged + ".ver", tag);
    out.ok = true;
    out.version = tag;
    return out;
}

bool applyPending()
{
    std::string staged = stagedPath();
    if (!looksLikeNro(staged)) {
        return false;
    }
    std::string ver = readText(staged + ".ver");
    if (ver.empty() || compareVersions(ver, currentVersion()) <= 0) {
        // Not a newer version; discard.
        std::remove(staged.c_str());
        std::remove((staged + ".ver").c_str());
        return false;
    }
    std::string self = selfNroPath();
    std::error_code ec;
    // Keep one backup.
    std::filesystem::remove(backupPath(), ec);
    ec.clear();
    std::filesystem::rename(self, backupPath(), ec);
    if (ec) return false;
    ec.clear();
    std::filesystem::rename(staged, self, ec);
    if (ec) {
        // Restore backup on failure.
        std::error_code ec2;
        std::filesystem::rename(backupPath(), self, ec2);
        return false;
    }
    std::remove((staged + ".ver").c_str());
    // Mark that a new backup was created; confirmRunning() clears it on the
    // next successful start, once we know the new version boots.
    writeText(std::string(DOWNLOAD_DIR) + "/" + NRO_NAME + ".updating", "1");
    return true;
}

void confirmRunning()
{
    // If this marker exists, the previous launch applied an update and this
    // launch means the new NRO started fine -> drop the old-version backup.
    std::string self = selfNroPath();
    std::string marker = std::string(DOWNLOAD_DIR) + "/" + NRO_NAME + ".updating";
    FILE* f = std::fopen(marker.c_str(), "rb");
    if (!f) {
        return;
    }
    std::fclose(f);
    std::filesystem::remove(backupPath());
    std::remove(marker.c_str());
}
}
