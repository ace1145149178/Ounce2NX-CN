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
    // The main font must be the Simplified Chinese system font: it carries the
    // Simplified-only glyphs (for example 启 U+542F) that the Standard
    // (Japanese) font lacks. borealis already loaded it as
    // FONT_CHINESE_SIMPLIFIED; here the Standard font and the other system
    // fonts are added as fallbacks, so a glyph the Simplified font lacks
    // still shows.
    int font = brls::Application::getFont(brls::FONT_CHINESE_SIMPLIFIED);
    if (font == brls::FONT_INVALID) {
        return;
    }
    NVGcontext* vg = brls::Application::getNVGContext();
    PlFontData standard;
    if (R_SUCCEEDED(plGetSharedFontByType(&standard, PlSharedFontType_Standard))) {
        if (brls::Application::loadFontFromMemory("o2n-standard", standard.address,
                                                   standard.size, false)) {
            nvgAddFallbackFontId(vg, font, brls::Application::getFont("o2n-standard"));
        }
    }
    for (const std::string& name :
         {brls::FONT_REGULAR, brls::FONT_CHINESE_SIMPLIFIED_EXT,
          brls::FONT_CHINESE_TRADITIONAL, brls::FONT_KOREAN_REGULAR, brls::FONT_SWITCH_ICONS,
          brls::FONT_MATERIAL_ICONS}) {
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
    for (int i = 1; i < argc; i++) {
        if (std::strcmp(argv[i], "-d") == 0) {
            brls::Logger::setLogLevel(brls::LogLevel::LOG_DEBUG);
        }
    }
    o2n::ui::loadGames();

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
