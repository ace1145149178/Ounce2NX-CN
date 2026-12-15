#include "kit.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace o2n::ui
{
// A dark slate palette with one mint accent for what is focused, chosen or
// the main action. applyStyle maps borealis's own colours onto it.
namespace color
{
NVGcolor background() { return nvgRGB(22, 24, 29); }
NVGcolor card() { return nvgRGB(31, 34, 41); }
NVGcolor raised() { return nvgRGB(42, 46, 55); }
NVGcolor stroke() { return nvgRGBA(255, 255, 255, 26); }
NVGcolor text() { return nvgRGB(242, 244, 247); }
NVGcolor secondary() { return nvgRGBA(242, 244, 247, 158); }
NVGcolor accent() { return nvgRGB(61, 220, 180); }
NVGcolor good() { return nvgRGB(72, 199, 116); }
NVGcolor warn() { return nvgRGB(255, 184, 64); }
NVGcolor bad() { return nvgRGB(255, 96, 96); }
}

namespace
{
const brls::ButtonStyle STYLE_PRIMARY = {
    .shadowType = brls::ShadowType::NONE,
    .hideHighlightBackground = true,
    .highlightPadding = "brls/button/primary_highlight_padding",
    .borderThickness = "brls/button/border_thickness",
    .enabledBackgroundColor = "o2n/accent",
    .enabledLabelColor = "o2n/on_accent",
    .enabledBorderColor = "o2n/accent",
    .disabledBackgroundColor = "o2n/raised",
    .disabledLabelColor = "brls/text_disabled",
    .disabledBorderColor = "o2n/stroke",
};
const brls::ButtonStyle STYLE_PLAIN = {
    .shadowType = brls::ShadowType::NONE,
    .hideHighlightBackground = false,
    .highlightPadding = "brls/button/primary_highlight_padding",
    .borderThickness = "brls/button/border_thickness",
    .enabledBackgroundColor = "o2n/raised",
    .enabledLabelColor = "brls/text",
    .enabledBorderColor = "o2n/stroke",
    .disabledBackgroundColor = "o2n/raised",
    .disabledLabelColor = "brls/text_disabled",
    .disabledBorderColor = "o2n/stroke",
};
const brls::ButtonStyle STYLE_DANGER = {
    .shadowType = brls::ShadowType::NONE,
    .hideHighlightBackground = true,
    .highlightPadding = "brls/button/primary_highlight_padding",
    .borderThickness = "brls/button/border_thickness",
    .enabledBackgroundColor = "o2n/danger",
    .enabledLabelColor = "brls/text",
    .enabledBorderColor = "o2n/danger",
    .disabledBackgroundColor = "o2n/raised",
    .disabledLabelColor = "brls/text_disabled",
    .disabledBorderColor = "o2n/stroke",
};
}

void applyStyle()
{
    brls::Style style = brls::getStyle();
    style.addMetric("brls/button/corner_radius", 10);
    style.addMetric("brls/button/text_size", 19);
    style.addMetric("brls/sidebar/item_font_size", 20);
    style.addMetric("brls/sidebar/padding_top", 24);
    // The sidebar's items sit as far from its right edge as from the
    // screen's, and their text lines up with the header's icon.
    style.addMetric("brls/sidebar/padding_left", 45);
    style.addMetric("brls/sidebar/padding_right", 45);
    // Text inside setting rows starts where text inside cards starts.
    style.addMetric("brls/listitem/descriptionIndent", INSET);
    style.addMetric("brls/tab_frame/sidebar_width", 330);
    style.addMetric("brls/tab_frame/content_padding_sides", 0);
    style.addMetric("brls/tab_frame/content_padding_top_bottom", 0);
    style.addMetric("brls/header/font_size", 19);

    NVGcolor accentLight = nvgRGB(140, 240, 214);
    for (brls::Theme* theme : {&brls::Theme::getDarkTheme(), &brls::Theme::getLightTheme()}) {
        theme->addColor("o2n/accent", color::accent());
        theme->addColor("o2n/on_accent", nvgRGB(10, 26, 22));
        theme->addColor("o2n/raised", color::raised());
        theme->addColor("o2n/stroke", color::stroke());
        theme->addColor("o2n/danger", nvgRGBA(255, 96, 96, 220));

        theme->addColor("brls/clear", color::background());
        theme->addColor("brls/background", color::card()); // dialogs, dropdowns
        theme->addColor("brls/text", color::text());
        theme->addColor("brls/text_disabled", nvgRGBA(242, 244, 247, 80));
        theme->addColor("brls/backdrop", nvgRGBA(0, 0, 0, 190));
        theme->addColor("brls/accent", color::accent());
        theme->addColor("brls/click_pulse", nvgRGBA(61, 220, 180, 40));

        theme->addColor("brls/highlight/background", color::raised());
        theme->addColor("brls/highlight/color1", color::accent());
        theme->addColor("brls/highlight/color2", accentLight);

        theme->addColor("brls/applet_frame/separator", color::stroke());
        theme->addColor("brls/sidebar/background", nvgRGB(27, 29, 35));
        theme->addColor("brls/sidebar/active_item", color::accent());
        theme->addColor("brls/sidebar/separator", color::stroke());
        theme->addColor("brls/header/border", color::stroke());
        theme->addColor("brls/header/rectangle", color::accent());
        theme->addColor("brls/header/subtitle", color::secondary());

        theme->addColor("brls/button/primary_enabled_background", color::accent());
        theme->addColor("brls/button/primary_enabled_text", nvgRGB(10, 26, 22));
        theme->addColor("brls/button/default_enabled_background", color::raised());
        theme->addColor("brls/button/default_enabled_text", color::text());
        theme->addColor("brls/button/enabled_border_color", color::stroke());

        theme->addColor("brls/list/listItem_value_color", color::accent());
        theme->addColor("brls/spinner/bar_color", color::accent());
    }
}

brls::Box* column()
{
    auto b = new brls::Box(brls::Axis::COLUMN);
    b->setAlignItems(brls::AlignItems::STRETCH);
    return b;
}

brls::Box* row()
{
    auto b = new brls::Box(brls::Axis::ROW);
    b->setAlignItems(brls::AlignItems::CENTER);
    return b;
}

brls::Label* text(const std::string& value, float size, NVGcolor c)
{
    auto l = new brls::Label();
    l->setText(value);
    l->setFontSize(size);
    l->setTextColor(c);
    return l;
}

brls::Label* note(const std::string& value, float size)
{
    auto l = text(value, size, color::secondary());
    l->setIsWrapping(true);
    return l;
}

brls::Box* card()
{
    auto b = column();
    b->setBackgroundColor(color::card());
    b->setCornerRadius(14);
    b->setBorderColor(color::stroke());
    b->setBorderThickness(1);
    b->setPadding(18, INSET, 18, INSET);
    return b;
}

brls::Box* pill(const std::string& value, NVGcolor c)
{
    auto b = row();
    NVGcolor fill = c;
    fill.a = 0.16f;
    b->setBackgroundColor(fill);
    b->setBorderColor(c);
    b->setBorderThickness(1.5f);
    b->setCornerRadius(13);
    b->setPadding(4, 12, 4, 12);
    b->addView(text(value, 15, c));
    return b;
}

void setPill(brls::Box* b, const std::string& value, NVGcolor c)
{
    NVGcolor fill = c;
    fill.a = 0.16f;
    b->setBackgroundColor(fill);
    b->setBorderColor(c);
    if (!b->getChildren().empty()) {
        if (auto l = dynamic_cast<brls::Label*>(b->getChildren()[0])) {
            l->setText(value);
            l->setTextColor(c);
        }
    }
}

brls::Header* section(const std::string& title)
{
    auto h = new brls::Header();
    h->setTitle(title);
    h->setMarginTop(28);
    return h;
}

brls::Button* button(const std::string& label, ButtonKind kind, std::function<void()> onClick)
{
    auto b = new brls::Button();
    b->setText(label);
    b->setStyle(kind == ButtonKind::Primary ? &STYLE_PRIMARY
                : kind == ButtonKind::Danger ? &STYLE_DANGER
                                             : &STYLE_PLAIN);
    b->setHeight(52);
    b->registerClickAction([onClick](brls::View*) {
        onClick();
        return true;
    });
    return b;
}

Page::Page()
{
    content = column();
    // The first card's top lines up with the sidebar's first item.
    content->setPadding(24, SIDE, 40, SIDE);
    setContentView(content);
    // Every press moves focus and scrolls to it, as in the system settings
    // (NATURAL scrolls only while a direction is held and skips rows that
    // are not fully on screen).
    setScrollingBehavior(brls::ScrollingBehavior::CENTERED);
    // A page with nothing to focus takes the focus itself (getDefaultFocus),
    // without a frame, so that up and down can scroll it.
    setFocusable(true);
    setHideHighlight(true);
    setHideClickAnimation(true);
    registerAction(
        "", brls::BUTTON_NAV_DOWN, [this](brls::View*) { return move(brls::FocusDirection::DOWN); },
        true, true);
    registerAction(
        "", brls::BUTTON_NAV_UP, [this](brls::View*) { return move(brls::FocusDirection::UP); },
        true, true);
}

brls::View* Page::getNextFocus(brls::FocusDirection direction, brls::View* currentView)
{
    bool vertical = direction == brls::FocusDirection::UP || direction == brls::FocusDirection::DOWN;
    if (vertical && (currentView == content || currentView == this)) {
        // Nothing on the page can take the focus further that way.
        if (probing) {
            atEdge = true;
            return nullptr;
        }
        // ScrollingFrame answers the page itself here while it can scroll,
        // which sends the focus back to the page's first view.
        if (currentView == content) {
            return brls::Box::getNextFocus(direction, currentView);
        }
    }
    if (currentView == this) {
        return hasParent() ? getParent()->getNextFocus(direction, this) : nullptr;
    }
    return brls::ScrollingFrame::getNextFocus(direction, currentView);
}

brls::View* Page::getDefaultFocus()
{
    if (brls::View* v = content->getDefaultFocus()) {
        return v;
    }
    return getContentHeight() > getScrollingAreaHeight() + 1 ? this : nullptr;
}

// Runs before borealis navigates (an action on an ancestor of the focus).
// False lets the focus move as usual.
bool Page::move(brls::FocusDirection direction)
{
    brls::View* cur = brls::Application::getCurrentFocus();
    if (!cur) {
        return false;
    }
    bool down = direction == brls::FocusDirection::DOWN;
    float area = getScrollingAreaHeight();
    if (cur != this) {
        // A focused view scrolled out of sight that way is scrolled back to
        // first; else the focus moves if anything on the page can take it.
        brls::Rect f = cur->getFrame();
        float top = getY(), bottom = top + area;
        bool hidden = down ? f.getMinY() >= bottom : f.getMaxY() <= top;
        if (!hidden) {
            probing = true;
            atEdge = false;
            brls::View* next = cur->getNextFocus(direction, cur);
            probing = false;
            if (next && !atEdge) {
                return false;
            }
        }
    }
    return scrollBy(down ? area / 3 : -area / 3);
}

bool Page::scrollBy(float dy)
{
    float max = std::max(0.0f, getContentHeight() - getScrollingAreaHeight());
    float from = getContentOffsetY();
    float to = std::clamp(from + dy, 0.0f, max);
    if (std::fabs(to - from) < 0.5f) {
        return false;
    }
    setContentOffsetY(to, true);
    return true;
}

void addSetting(brls::Box* box, Setting& s)
{
    // The cell and its note in one box, so scrolling to the focused cell
    // also brings its note into view. The line goes under the note, not
    // between the cell and its note.
    // The note starts below the focus frame, which reaches a few pixels past
    // the cell.
    auto pair = column();
    s.cell->setLineBottom(0);
    s.cell->setHeight(64);
    pair->addView(s.cell);
    s.noteLabel = note("");
    s.noteLabel->setMarginLeft(INSET);
    s.noteLabel->setMarginRight(INSET);
    s.noteLabel->setLineHeight(1.35f);
    s.noteLabel->setMarginTop(8);
    s.noteLabel->setMarginBottom(16);
    pair->addView(s.noteLabel);
    pair->setLineBottom(1);
    pair->setLineColor(color::stroke());
    box->addView(pair);
}


std::string trNote(const std::string& en)
{
    static const char* k[] = {
        "Ambient occlusion: Game's choice",
        "Ambient occlusion: Off",
        "Anisotropic filtering: Game's choice",
        "Anisotropic filtering: Off",
        "Anti-aliasing: Forced FXAA",
        "Anti-aliasing: Game's choice",
        "Anti-aliasing: Off",
        "Audio filters: Faster",
        "Audio filters: Game's code",
        "Blurrier at flat angles, lighter",
        "Blurrier, lighter",
        "Close to FSR 1, much lighter",
        "Coarser fog, lighter",
        "Coarser shadows",
        "Disables shadows (cloud shadows stay)",
        "Even coarser shadows",
        "Flatter shading, lighter",
        "Indirect lighting: Game's choice",
        "Indirect lighting: Half resolution",
        "Large shadow map: 1024",
        "Large shadow map: 1792",
        "Large shadow map: 2048",
        "Large shadow map: 3584",
        "Large shadow map: 4096",
        "Large shadow map: 448",
        "Large shadow map: 512",
        "Large shadow map: 7168 (the game's)",
        "Large shadow map: 8192 (the game's)",
        "Large shadow map: 896",
        "Large shadow map: Off",
        "Level of detail: Game's choice",
        "Level of detail: Lower",
        "Level of detail: Lowest",
        "Lighter still, blockier",
        "Lighter, slightly blockier",
        "Lightest",
        "Lightest, softest",
        "Lightest. Far and dot shadows stay",
        "Motion blur: Game's choice",
        "Motion blur: Off",
        "Nearby shadow map: 1024 (the game's)",
        "Nearby shadow map: 512",
        "Nearby shadow map: 768",
        "Nearby shadow map: Off",
        "Only when the GPU has time left",
        "Saves ~195 MiB, coarser shadows",
        "Saves ~244 MiB, coarser shadows",
        "Saves ~256 MiB, even coarser shadows",
        "Saves ~259 MiB, coarsest shadows",
        "Saves ~260 MiB, no scenery shadows. Cloud shadows stay",
        "Saves ~288 MiB, coarser shadows",
        "Saves ~360 MiB, coarser shadows",
        "Saves ~378 MiB, even coarser shadows",
        "Saves ~382 MiB, coarsest shadows",
        "Saves ~384 MiB, no shadows",
        "Screen reflections: Game's choice",
        "Screen reflections: Half resolution",
        "Screen reflections: Off",
        "Shadow distance: Game's choice",
        "Shadow map: 1024",
        "Shadow map: 2048 (the game's)",
        "Shadow map: 512",
        "Shadow map: Off",
        "Shadows end much sooner",
        "Shadows end sooner",
        "Sharper motion, lighter",
        "Sharpest, heaviest",
        "Simpler distant scenery, lighter",
        "Simplest distant scenery, lightest",
        "Smoother saving",
        "Upscaling: Bilinear",
        "Upscaling: Bilinear + sharpening",
        "Upscaling: FSR 1",
        "Uses ~260 MiB",
        "Uses ~384 MiB",
        "Volumetric fog: Game's choice",
        "Volumetric fog: Lower",
        // Graphics-setting notes (from settings_model.c).
        "Lower: lighter, blurrier",
        "3D only, text stays sharp",
        "Text gets stretched too",
        "Lighter than FSR 1",
        "Drops get a plain stretch",
        "Plain stretch, text too",
        "Render resolution is already the lowest",
        "Must be below the render resolution",
        "Lowers 3D resolution to hold the FPS limit",
        "Needs an FPS limit",
        "Dynamic resolution is off",
        "Dynamic resolution needs an FPS limit",
        "Dynamic resolution aims for this",
        "Dynamic resolution needs a limit",
        "Less memory, blurrier textures",
        // 0.1.5 additions.
        "Coarser terrain and models from a quarter of the distance",
        "Coarser terrain and models from half the distance",
        "Disables shadows",
        "Drops to 20 fps after a slow frame",
        "Frame rate mode",
        "Frame rate mode: Game's choice",
        "Frame rate mode: Hold 30 fps",
        "SMAA",
        "Shadow map: 1368 (the game's)",
        "Shadow map: 344",
        "Shadow map: 688",
        "Sharper, light",
        "Stays at 30 fps; slow scenes run slower",
        // Texture detail (0.1.4) option group and its notes.
        "Texture detail: Full",
        "Texture detail: 512",
        "Texture detail: 512 colour",
        "Texture detail: 256",
        "Texture detail: 256 colour",
        "Texture detail: 128",
        "The game's own sizes, most memory",
        "Sharper, much more memory",
        "Colour textures at 512, the rest at 256",
        "Sharper, more memory",
        "Colour textures at 256, the rest at 128",
        "Least memory",
        // Option group titles (the text before ": " in a label).
        "Texture detail",
        "Ambient occlusion",
        "Anisotropic filtering",
        "Anti-aliasing",
        "Audio filters",
        "Indirect lighting",
        "Large shadow map",
        "Level of detail",
        "Motion blur",
        "Nearby shadow map",
        "Screen reflections",
        "Shadow distance",
        "Shadow map",
        "Volumetric fog",
    };
    for (const char* s : k) {
        if (en == s) {
            std::string r = tr(s);
            return r == s ? en : r;  // keep English if no translation
        }
    }
    // Keys containing '/' cannot be JSON pointers; map them here.
    if (en == "Shadow distance: 1/2") return "阴影距离：1/2";
    if (en == "Shadow distance: 3/4") return "阴影距离：3/4";
    // Patterns with sizes/numbers: "%ux%u", "Down to %ux%u to hold %u fps",
    // "Lowest resolution must be below %ux%u".
    {
        unsigned w, h;
        if (std::sscanf(en.c_str(), "No effect at %ux%u", &w, &h) == 2) {
            return tr("No effect at {0}x{1}", w, h);
        }
        unsigned f;
        if (std::sscanf(en.c_str(), "Down to %ux%u to hold %u fps", &w, &h, &f) == 3) {
            return tr("Down to {0}x{1} to hold {2} fps", w, h, f);
        }
        if (std::sscanf(en.c_str(), "Lowest resolution must be below %ux%u", &w, &h) == 2) {
            return tr("Lowest resolution must be below {0}x{1}", w, h);
        }
    }
    return en;
}

void setNote(Setting& s, const std::string& value, NVGcolor c)
{
    std::string shown = trNote(value);
    s.noteLabel->setText(shown);
    s.noteLabel->setTextColor(c);
    s.noteLabel->setVisibility(shown.empty() ? brls::Visibility::GONE : brls::Visibility::VISIBLE);
}

void toast(const std::string& message)
{
    brls::Application::notify(message);
}

void alert(const std::string& title, const std::string& message)
{
    auto d = new brls::Dialog(title.empty() ? message : title + "\n\n" + message);
    d->addButton(tr("OK"), [] {});
    d->open();
}

void confirm(const std::string& message, const std::string& yes, std::function<void()> onYes,
             bool destructive)
{
    auto d = new brls::Dialog(message);
    d->addButton(tr("Cancel"), [] {});
    d->addButton(yes, [onYes] { onYes(); });
    (void)destructive;
    d->open();
}
}
