// Ounce2NX settings app (homebrew NRO). Lists the games under
// sdmc:/switch/ounce2nx/games and edits each one's settings.ini. It does not
// start games: every game is its own installed title on the home screen.
#include <borealis.hpp>

#include <cstdlib>
#include <cstring>

#include "games.hpp"
#include "kit.hpp"
#include "screens.hpp"
#include "script.hpp"
#include "updater.hpp"

#ifdef __SWITCH__
#include <switch.h>

#include <vector>

namespace
{
// borealis draws labels in its default font, which on the console is the
// Simplified Chinese system font; its punctuation and accented letters are
// the wide CJK forms. The default name is given the Standard system font
// instead, with the other system fonts as fallbacks. Before the first label:
// borealis keeps the default font from its first use.
void useStandardFont()
{
    // borealis already made the Simplified Chinese system font the default on
    // the console (getDefaultFont()), with the other system fonts as fallbacks.
    // The upstream code overwrites FONT_CHINESE_SIMPLIFIED with the Standard
    // (Japanese) font, which lacks Simplified-only glyphs (检, 启, ...) and
    // shows '?' for them. Do NOT overwrite it: keep the real Simplified font.
    // Extend its fallback chain with the remaining system fonts so any glyph
    // the base Simplified font lacks (e.g. rare characters) still resolves.
    int font = brls::Application::getFont(brls::FONT_CHINESE_SIMPLIFIED);
    if (font == brls::FONT_INVALID) {
        return;
    }
    NVGcontext* vg = brls::Application::getNVGContext();
    for (const std::string& name :
         {brls::FONT_CHINESE_SIMPLIFIED_EXT, brls::FONT_CHINESE_TRADITIONAL,
          brls::FONT_KOREAN_REGULAR, brls::FONT_SWITCH_ICONS, brls::FONT_MATERIAL_ICONS}) {
        int handle = brls::Application::getFont(name);
        if (handle != brls::FONT_INVALID && handle != font) {
            nvgAddFallbackFontId(vg, font, handle);
        }
    }
}
}
#endif

int main(int argc, char* argv[])
{
    o2n::ui::updater::setSelfArg(argc > 0 ? argv[0] : nullptr);
    for (int i = 1; i < argc; i++) {
        if (std::strcmp(argv[i], "-d") == 0) {
            brls::Logger::setLogLevel(brls::LogLevel::LOG_DEBUG);
        }
    }
    o2n::ui::loadGames();

#ifdef __SWITCH__
    // A launch that reaches here means the previous update (if any) booted.
    o2n::ui::updater::confirmRunning();
    // Apply a staged update downloaded by the System page's check-for-update.
    o2n::ui::updater::applyPending();
#endif

    const std::string lang = o2n::ui::uiLanguage();
    brls::Platform::APP_LOCALE_DEFAULT =
        lang == "zh-CN" ? brls::LOCALE_ZH_CN
        : lang == "en-US" ? brls::LOCALE_EN_US
                           : brls::LOCALE_AUTO;
    if (!brls::Application::init()) {
        brls::Logger::error("borealis did not start");
        return EXIT_FAILURE;
    }
    brls::Application::createWindow("Ounce2NX settings");
#ifdef __SWITCH__
    useStandardFont();
#endif
    o2n::ui::applyStyle();
    brls::Application::getPlatform()->setThemeVariant(brls::ThemeVariant::DARK);
    brls::Application::setGlobalQuit(true); // + exits, as in other homebrew

    brls::Application::pushActivity(o2n::ui::mainActivity());
    o2n::ui::script::start();

    while (brls::Application::mainLoop()) {
    }
    return EXIT_SUCCESS;
}
