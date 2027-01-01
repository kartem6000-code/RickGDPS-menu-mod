#include "ModernSettingsPopup.hpp"
#include "audio/AudioDSP.hpp"
#include "render/BloomRenderer.hpp"
#include <Geode/loader/Mod.hpp>
#include <Geode/ui/Notification.hpp>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

using namespace geode::prelude;

namespace {

bool g_modernSettingsOpen = false;
constexpr int kPanelTag = 948321;

struct TabSpec {
    char const* title;
    ccColor3B accent;
};

constexpr TabSpec kTabs[4] = {
    {"Visual", {255, 130, 88}},
    {"Gameplay", {105, 224, 152}},
    {"Audio", {102, 185, 255}},
    {"HUD", {238, 138, 220}},
};

struct ColorPresetSpec {
    char const* label;
    ccColor3B color;
};

constexpr ColorPresetSpec kGlowColorPresets[] = {
    {"Warm", {255, 222, 184}},
    {"Cyan", {130, 232, 255}},
    {"Rose", {255, 156, 206}},
    {"Mint", {148, 255, 198}},
};

constexpr ColorPresetSpec kTrailColorPresets[] = {
    {"Ice", {140, 224, 255}},
    {"Gold", {255, 214, 128}},
    {"Pink", {255, 148, 214}},
    {"Lime", {164, 255, 146}},
};

constexpr ColorPresetSpec kOutlineColorPresets[] = {
    {"White", {245, 248, 255}},
    {"Gold", {255, 214, 118}},
    {"Aqua", {112, 226, 255}},
    {"Red", {255, 126, 126}},
};

constexpr ColorPresetSpec kHitboxColorPresets[] = {
    {"Red", {255, 92, 92}},
    {"Mint", {112, 248, 176}},
    {"Cyan", {112, 214, 255}},
    {"Gold", {255, 212, 110}},
};

constexpr char const* kHitboxShapeLabels[] = {
    "Solid + Edge",
    "Solid Only",
    "Edge Only",
};

constexpr char const* kShaderLabels[] = {
    "Off",
    "VHS",
    "CRT",
    "Glitch",
    "Dreamy",
    "Pixelate",
    "Grayscale",
    "Invert",
    "Chromatic",
    "Sobel",
    "Thermal",
    "Night Vision",
    "Posterize",
    "Vignette",
    "Wave",
};

constexpr int kShaderCount = sizeof(kShaderLabels) / sizeof(kShaderLabels[0]);

constexpr char const* kIdleModeLabels[] = {
    "Minimal",
    "Album + Lyric",
    "Pure Black",
};

constexpr int kIdleModeCount = sizeof(kIdleModeLabels) / sizeof(kIdleModeLabels[0]);

constexpr char const* kLayoutOptions[] = {
    "Top-Left",
    "Top-Center",
    "Top-Right",
    "Bottom-Left",
    "Bottom-Center",
    "Bottom-Right",
};

constexpr int kLayoutOptionCount = sizeof(kLayoutOptions) / sizeof(kLayoutOptions[0]);

constexpr char const* kFontOptions[] = {
    "goldFont.fnt",
    "bigFont.fnt",
    "chatFont.fnt",
};

constexpr int kFontOptionCount = sizeof(kFontOptions) / sizeof(kFontOptions[0]);

constexpr char const* kFontLabels[] = {
    "Gold",
    "Big",
    "Chat",
};

std::string getStringSetting(char const* key, char const* fallback) {
    auto mod = Mod::get();
    if (!mod || !mod->hasSetting(key)) return fallback;
    return mod->getSettingValue<std::string>(key);
}

void setStringSetting(char const* key, std::string const& value) {
    if (auto mod = Mod::get()) {
        mod->setSettingValue<std::string>(key, value);
    }
}

bool getBoolSetting(char const* key, bool fallback) {
    auto mod = Mod::get();
    if (!mod || !mod->hasSetting(key)) return fallback;
    return mod->getSettingValue<bool>(key);
}

void setBoolSetting(char const* key, bool value) {
    if (auto mod = Mod::get()) {
        mod->setSettingValue<bool>(key, value);
    }
}

float getFloatSetting(char const* key, float fallback) {
    auto mod = Mod::get();
    if (!mod || !mod->hasSetting(key)) return fallback;
    return static_cast<float>(mod->getSettingValue<double>(key));
}

void setFloatSetting(char const* key, float value) {
    if (auto mod = Mod::get()) {
        mod->setSettingValue<double>(key, static_cast<double>(value));
    }
}

int getIntSetting(char const* key, int fallback) {
    auto mod = Mod::get();
    if (!mod || !mod->hasSetting(key)) return fallback;
    return static_cast<int>(mod->getSettingValue<int64_t>(key));
}

void setIntSetting(char const* key, int value) {
    if (auto mod = Mod::get()) {
        mod->setSettingValue<int64_t>(key, static_cast<int64_t>(value));
    }
}

ccColor3B getColorSetting(char const* key, ccColor3B fallback) {
    auto mod = Mod::get();
    if (!mod || !mod->hasSetting(key)) return fallback;
    return mod->getSettingValue<ccColor3B>(key);
}

void setColorSetting(char const* key, ccColor3B value) {
    if (auto mod = Mod::get()) {
        mod->setSettingValue<ccColor3B>(key, value);
    }
}

int findStringIndex(std::string const& value, char const* const* options, int count) {
    for (int i = 0; i < count; ++i) {
        if (value == options[i]) return i;
    }
    return 0;
}

std::string formatNumber(float value, float step) {
    char buf[32];
    if (step >= 1.f) {
        std::snprintf(buf, sizeof(buf), "%.0f", std::round(value));
    } else if (step >= 0.1f) {
        std::snprintf(buf, sizeof(buf), "%.1f", value);
    } else {
        std::snprintf(buf, sizeof(buf), "%.2f", value);
    }
    return buf;
}

CCNode* makeBadgeButton(char const* text, float width, float height, ccColor3B fill, ccColor3B textColor, float fontScale = 0.34f) {
    auto root = CCNode::create();
    root->setContentSize({width, height});

    auto bg = CCLayerColor::create({fill.r, fill.g, fill.b, 232}, width, height);
    bg->setPosition({0.f, 0.f});
    root->addChild(bg, 0);

    auto topBorder = CCLayerColor::create({255, 255, 255, 42}, width, 1.f);
    topBorder->setPosition({0.f, height - 1.f});
    root->addChild(topBorder, 1);

    auto label = CCLabelBMFont::create(text, "bigFont.fnt");
    label->setColor(textColor);
    label->setScale(fontScale);
    if (label->getScaledContentSize().width > width - 10.f) {
        label->setScale(fontScale * ((width - 10.f) / label->getScaledContentSize().width));
    }
    label->setPosition({width * 0.5f, height * 0.52f});
    root->addChild(label, 2);

    return root;
}

class ModernSettingsLayer : public CCLayerColor {
protected:
    int m_activeTab = 0;
    CCSize m_panelSize = {476.f, 286.f};
    CCPoint m_panelOrigin = {0.f, 0.f};
    CCNode* m_panel = nullptr;
    CCNode* m_tabBar = nullptr;
    CCNode* m_bodyHost = nullptr;
    ScrollLayer* m_scroll = nullptr;
    CCLabelBMFont* m_sectionHint = nullptr;

    bool init() override {
        if (!CCLayerColor::initWithColor({6, 9, 15, 198})) return false;

        this->setTouchEnabled(true);
        this->setTouchMode(kCCTouchesOneByOne);
        this->setKeypadEnabled(true);

        auto win = CCDirector::sharedDirector()->getWinSize();
        m_panelSize = {
            std::min(488.f, win.width - 28.f),
            std::min(292.f, win.height - 22.f)
        };
        m_panelOrigin = {
            (win.width - m_panelSize.width) * 0.5f,
            (win.height - m_panelSize.height) * 0.5f
        };

        m_panel = CCNode::create();
        m_panel->setTag(kPanelTag);
        m_panel->setContentSize(m_panelSize);
        m_panel->setPosition(m_panelOrigin);
        this->addChild(m_panel, 2);

        auto outerGlow = CCLayerColor::create({42, 74, 128, 72}, m_panelSize.width + 8.f, m_panelSize.height + 8.f);
        outerGlow->setPosition({-4.f, -4.f});
        m_panel->addChild(outerGlow, 0);

        auto card = CCLayerColor::create({15, 20, 30, 248}, m_panelSize.width, m_panelSize.height);
        card->setPosition({0.f, 0.f});
        m_panel->addChild(card, 1);

        auto header = CCLayerColor::create({22, 30, 46, 255}, m_panelSize.width, 46.f);
        header->setPosition({0.f, m_panelSize.height - 46.f});
        m_panel->addChild(header, 2);

        auto headerLine = CCLayerColor::create({255, 255, 255, 26}, m_panelSize.width, 1.f);
        headerLine->setPosition({0.f, m_panelSize.height - 46.f});
        m_panel->addChild(headerLine, 3);

        auto title = CCLabelBMFont::create("BetterVisual & Audio", "goldFont.fnt");
        title->setAnchorPoint({0.f, 0.5f});
        title->setScale(0.56f);
        title->setPosition({14.f, m_panelSize.height - 17.f});
        m_panel->addChild(title, 4);

        m_sectionHint = CCLabelBMFont::create("Live graphics, gameplay and audio controls", "chatFont.fnt");
        m_sectionHint->setAnchorPoint({0.f, 0.5f});
        m_sectionHint->setScale(0.68f);
        m_sectionHint->setColor({176, 194, 222});
        m_sectionHint->setPosition({15.f, m_panelSize.height - 34.f});
        m_panel->addChild(m_sectionHint, 4);

        auto headerMenu = CCMenu::create();
        headerMenu->setPosition({0.f, 0.f});
        m_panel->addChild(headerMenu, 5);

        auto resetSprite = makeBadgeButton("Reset Tab", 68.f, 22.f, {48, 58, 80}, {235, 242, 255}, 0.30f);
        auto resetItem = CCMenuItemSpriteExtra::create(resetSprite, this, menu_selector(ModernSettingsLayer::onResetTab));
        resetItem->setPosition({m_panelSize.width - 78.f, m_panelSize.height - 23.f});
        headerMenu->addChild(resetItem);

        auto closeSprite = makeBadgeButton("X", 26.f, 22.f, {164, 54, 66}, {255, 245, 245}, 0.36f);
        auto closeItem = CCMenuItemSpriteExtra::create(closeSprite, this, menu_selector(ModernSettingsLayer::onClose));
        closeItem->setPosition({m_panelSize.width - 23.f, m_panelSize.height - 23.f});
        headerMenu->addChild(closeItem);

        m_tabBar = CCNode::create();
        m_tabBar->setContentSize({m_panelSize.width - 24.f, 28.f});
        m_tabBar->setPosition({12.f, m_panelSize.height - 80.f});
        m_panel->addChild(m_tabBar, 4);

        m_bodyHost = CCNode::create();
        m_bodyHost->setContentSize({m_panelSize.width - 24.f, m_panelSize.height - 92.f});
        m_bodyHost->setPosition({12.f, 10.f});
        m_panel->addChild(m_bodyHost, 4);

        this->rebuildTabs();
        this->rebuildContent();
        return true;
    }

    void rebuildTabs() {
        m_tabBar->removeAllChildrenWithCleanup(true);
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_tabBar->addChild(menu);

        float totalW = m_tabBar->getContentSize().width;
        float gap = 6.f;
        float tabW = (totalW - gap * 3.f) / 4.f;
        float tabH = 26.f;

        for (int i = 0; i < 4; ++i) {
            bool active = (i == m_activeTab);
            ccColor3B fill = active ? kTabs[i].accent : ccColor3B{28, 36, 52};
            ccColor3B textColor = active ? ccColor3B{16, 20, 28} : ccColor3B{214, 225, 244};
            auto spr = makeBadgeButton(kTabs[i].title, tabW, tabH, fill, textColor, 0.34f);
            auto item = CCMenuItemSpriteExtra::create(spr, this, menu_selector(ModernSettingsLayer::onSelectTab));
            item->setTag(i);
            item->setPosition({tabW * 0.5f + i * (tabW + gap), tabH * 0.5f});
            menu->addChild(item);
        }
    }

    void rebuildContent() {
        m_bodyHost->removeAllChildrenWithCleanup(true);

        float bodyW = m_bodyHost->getContentSize().width;
        float bodyH = m_bodyHost->getContentSize().height;

        auto frame = CCLayerColor::create({11, 15, 24, 235}, bodyW, bodyH);
        frame->setPosition({0.f, 0.f});
        m_bodyHost->addChild(frame, 0);

        m_scroll = ScrollLayer::create({bodyW, bodyH});
        m_scroll->setPosition({0.f, 0.f});
        m_bodyHost->addChild(m_scroll, 2);

        std::vector<CCNode*> rows;
        float listW = bodyW - 12.f;

        auto addSection = [&](char const* labelText) {
            auto row = CCNode::create();
            row->setContentSize({listW, 22.f});

            auto accent = CCLayerColor::create({kTabs[m_activeTab].accent.r, kTabs[m_activeTab].accent.g, kTabs[m_activeTab].accent.b, 220}, 3.f, 13.f);
            accent->setPosition({4.f, 4.f});
            row->addChild(accent);

            auto lbl = CCLabelBMFont::create(labelText, "goldFont.fnt");
            lbl->setAnchorPoint({0.f, 0.5f});
            lbl->setScale(0.38f);
            lbl->setPosition({12.f, 11.f});
            row->addChild(lbl);

            rows.push_back(row);
        };

        auto addRow = [&](CCNode* row) {
            if (row) rows.push_back(row);
        };

        if (m_activeTab == 0) {
            m_sectionHint->setString("Shaders, bloom, resolution scaling and visual enhancements");
            addSection("Shaders & Atmosphere");
            addRow(makeIntCycleRow(listW, "active-shader", "Fullscreen Shader", kShaderLabels, kShaderCount));
            addRow(makeFloatRow(listW, "shader-intensity", "Shader Intensity", 0.f, 2.f, 0.1f));
            addRow(makeBoolRow(listW, "enable-bloom", "Bloom Glow"));
            addRow(makeFloatRow(listW, "bloom-intensity", "Bloom Intensity", 0.f, 3.f, 0.1f));
            addRow(makeFloatRow(listW, "bloom-threshold", "Bloom Threshold", 0.f, 1.f, 0.05f));
            addRow(makeFloatRow(listW, "bloom-radius", "Bloom Radius", 0.f, 25.f, 1.f));
            addRow(makeBoolRow(listW, "enable-chromatic", "Chromatic Aberration"));
            addRow(makeFloatRow(listW, "chromatic-offset", "Chromatic Offset", 0.f, 10.f, 0.5f));

            addSection("Resolution & Performance");
            addRow(makeFloatRow(listW, "render-scale", "Render Scale", 0.25f, 2.f, 0.05f));
            addRow(makeBoolRow(listW, "supersampling", "2x Supersampling (SSAA)"));
            addRow(makeBoolRow(listW, "smooth-particles", "Smooth Particles"));
            addRow(makeBoolRow(listW, "force-glow", "Force Object Glow"));
            addRow(makeBoolRow(listW, "no-shake", "Disable Camera Shake"));
            addRow(makeBoolRow(listW, "no-mirror", "Disable Mirror Portal"));
            addRow(makeBoolRow(listW, "no-pulse", "Disable Object Pulse"));
            addRow(makeBoolRow(listW, "hide-bg", "Hide Background"));

            addSection("Player Trail & Lighting");
            addRow(makeBoolRow(listW, "custom-trail", "Custom Player Trail"));
            addRow(makeFloatRow(listW, "trail-length", "Trail Length", 0.1f, 3.f, 0.1f));
            addRow(makeFloatRow(listW, "trail-width", "Trail Width", 1.f, 30.f, 1.f));
            addRow(makeColorRow(listW, "trail-color", "Trail Color", kTrailColorPresets, 4));
            addRow(makeBoolRow(listW, "player-glow", "Player Ambient Glow"));
            addRow(makeFloatRow(listW, "player-glow-size", "Player Glow Size", 0.5f, 3.f, 0.1f));
            addRow(makeColorRow(listW, "player-glow-color", "Player Glow Color", kGlowColorPresets, 4));
            addRow(makeBoolRow(listW, "player-outline", "Player Outline"));
            addRow(makeColorRow(listW, "player-outline-color", "Outline Color", kOutlineColorPresets, 4));
        } else if (m_activeTab == 1) {
            m_sectionHint->setString("Practice utilities, speedhack, hitboxes and quick controls");
            addSection("Assists & Speed");
            addRow(makeBoolRow(listW, "noclip", "Noclip"));
            addRow(makeBoolRow(listW, "noclip-tint", "Noclip Death Tint"));
            addRow(makeFloatRow(listW, "speedhack", "Speedhack", 0.1f, 5.f, 0.05f));
            addRow(makeBoolRow(listW, "speedhack-audio", "Sync Audio Pitch"));
            addRow(makeBoolRow(listW, "auto-retry", "Instant Auto-Retry"));
            addRow(makeBoolRow(listW, "no-respawn-blink", "No Respawn Blink"));
            addRow(makeBoolRow(listW, "practice-music", "Normal Music in Practice"));
            addRow(makeBoolRow(listW, "safe-mode", "Safe Mode (No Progress)"));

            addSection("Hitboxes & Quick Bar");
            addRow(makeBoolRow(listW, "show-hitboxes", "Show Hitboxes"));
            addRow(makeBoolRow(listW, "hitboxes-on-death", "Hitboxes on Death Only"));
            addRow(makeIntCycleRow(listW, "hitbox-shape", "Hitbox Style", kHitboxShapeLabels, 3));
            addRow(makeFloatRow(listW, "hitbox-opacity", "Hitbox Opacity", 0.1f, 1.f, 0.05f));
            addRow(makeColorRow(listW, "hitbox-color", "Hazard Hitbox Color", kHitboxColorPresets, 4));
            addRow(makeBoolRow(listW, "quick-bar-enabled", "In-Game Quick Bar"));
            addRow(makeFloatRow(listW, "quick-bar-opacity", "Quick Bar Opacity", 0.2f, 1.f, 0.05f));
        } else if (m_activeTab == 2) {
            m_sectionHint->setString("Studio EQ, bass boost, reverb, pitch and music studio");
            addSection("Master & Tone");
            addRow(makeBoolRow(listW, "audio-enabled", "Enable Studio DSP"));
            addRow(makeFloatRow(listW, "master-volume", "Master Volume", 0.f, 2.f, 0.05f));
            addRow(makeFloatRow(listW, "sfx-volume", "SFX Volume", 0.f, 2.f, 0.05f));
            addRow(makeFloatRow(listW, "music-volume", "Music Volume", 0.f, 2.f, 0.05f));
            addRow(makeFloatRow(listW, "bass-boost", "Bass Boost (dB)", -12.f, 18.f, 1.f));
            addRow(makeFloatRow(listW, "treble-boost", "Treble Boost (dB)", -12.f, 18.f, 1.f));
            addRow(makeFloatRow(listW, "stereo-width", "Stereo Width", 0.f, 2.f, 0.1f));

            addSection("Space, Pitch & Studio");
            addRow(makeFloatRow(listW, "reverb-mix", "Reverb Mix", 0.f, 1.f, 0.05f));
            addRow(makeFloatRow(listW, "reverb-room", "Reverb Room Size", 0.1f, 1.f, 0.05f));
            addRow(makeFloatRow(listW, "echo-mix", "Echo Mix", 0.f, 1.f, 0.05f));
            addRow(makeFloatRow(listW, "echo-delay", "Echo Delay (ms)", 50.f, 1000.f, 25.f));
            addRow(makeFloatRow(listW, "pitch-shift", "Pitch Shift", 0.5f, 2.f, 0.05f));
            addRow(makeBoolRow(listW, "nightcore-mode", "Nightcore Mode"));
            addRow(makeBoolRow(listW, "slowed-reverb", "Slowed + Reverb"));
            addRow(makeBoolRow(listW, "studio-auto-pause", "Pause Level Music in Studio"));
            addRow(makeIntCycleRow(listW, "studio-idle-mode", "AMOLED Idle Mode", kIdleModeLabels, kIdleModeCount));
            addRow(makeFloatRow(listW, "studio-idle-timeout", "Idle Timeout (sec)", 5.f, 120.f, 5.f));
        } else {
            m_sectionHint->setString("FPS, CPS, clock, playtime and overlay layout");
            addSection("Overlay Counters");
            addRow(makeBoolRow(listW, "show-fps", "FPS Counter"));
            addRow(makeBoolRow(listW, "show-cps", "CPS Counter"));
            addRow(makeBoolRow(listW, "show-clock", "Real-Time Clock"));
            addRow(makeBoolRow(listW, "clock-seconds", "Clock Show Seconds"));
            addRow(makeBoolRow(listW, "show-playtime", "Session Playtime"));
            addRow(makeBoolRow(listW, "show-attempts", "Attempt Counter"));
            addRow(makeBoolRow(listW, "show-percent", "Exact Percentage"));
            addRow(makeBoolRow(listW, "hide-ui", "Hide All Game UI"));

            addSection("HUD Appearance");
            addRow(makeStringCycleRow(listW, "hud-position", "HUD Position", kLayoutOptions, kLayoutOptions, kLayoutOptionCount));
            addRow(makeStringCycleRow(listW, "hud-font", "HUD Font", kFontOptions, kFontLabels, kFontOptionCount));
            addRow(makeFloatRow(listW, "hud-scale", "HUD Scale", 0.3f, 1.2f, 0.05f));
            addRow(makeFloatRow(listW, "hud-opacity", "HUD Opacity", 0.1f, 1.f, 0.05f));
            addRow(makeBoolRow(listW, "hud-rainbow", "Rainbow HUD Text"));
        }

        float rowGap = 4.f;
        float contentH = 8.f;
        for (auto* row : rows) {
            contentH += row->getContentSize().height + rowGap;
        }
        contentH = std::max(contentH, bodyH);

        auto content = m_scroll->m_contentLayer;
        content->removeAllChildrenWithCleanup(true);
        content->setContentSize({bodyW, contentH});

        float y = contentH - 6.f;
        for (auto* row : rows) {
            float h = row->getContentSize().height;
            y -= h;
            row->setPosition({6.f, y});
            content->addChild(row);
            y -= rowGap;
        }

        m_scroll->moveToTop();
    }

    CCNode* makeRowBase(float width, char const* titleText, float height = 30.f) {
        auto row = CCNode::create();
        row->setContentSize({width, height});

        auto bg = CCLayerColor::create({20, 27, 40, 240}, width, height);
        bg->setPosition({0.f, 0.f});
        row->addChild(bg, 0);

        auto border = CCLayerColor::create({255, 255, 255, 16}, width, 1.f);
        border->setPosition({0.f, 0.f});
        row->addChild(border, 1);

        auto label = CCLabelBMFont::create(titleText, "bigFont.fnt");
        label->setAnchorPoint({0.f, 0.5f});
        label->setScale(0.32f);
        label->setColor({236, 242, 252});
        label->setPosition({10.f, height * 0.52f});
        row->addChild(label, 2);

        return row;
    }

    CCNode* makeBoolRow(float width, char const* key, char const* titleText) {
        float h = 30.f;
        auto row = makeRowBase(width, titleText, h);
        bool enabled = getBoolSetting(key, false);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        row->addChild(menu, 3);

        auto spr = makeBadgeButton(
            enabled ? "ON" : "OFF",
            58.f,
            20.f,
            enabled ? ccColor3B{72, 198, 128} : ccColor3B{56, 66, 86},
            enabled ? ccColor3B{12, 24, 18} : ccColor3B{208, 218, 236},
            0.33f
        );
        auto item = CCMenuItemSpriteExtra::create(spr, this, menu_selector(ModernSettingsLayer::onToggleBool));
        item->setUserObject(CCString::create(key));
        item->setPosition({width - 37.f, h * 0.5f});
        menu->addChild(item);

        return row;
    }

    CCNode* makeFloatRow(float width, char const* key, char const* titleText, float minVal, float maxVal, float step) {
        float h = 30.f;
        auto row = makeRowBase(width, titleText, h);
        float val = std::clamp(getFloatSetting(key, minVal), minVal, maxVal);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        row->addChild(menu, 3);

        auto minusSpr = makeBadgeButton("-", 22.f, 20.f, {46, 56, 78}, {238, 244, 255}, 0.42f);
        auto minusItem = CCMenuItemSpriteExtra::create(minusSpr, this, menu_selector(ModernSettingsLayer::onStepFloat));
        minusItem->setTag(-1);
        minusItem->setUserObject(CCString::createWithFormat("%s|%f|%f|%f", key, minVal, maxVal, step));
        minusItem->setPosition({width - 102.f, h * 0.5f});
        menu->addChild(minusItem);

        auto valText = formatNumber(val, step);
        auto valBadge = makeBadgeButton(valText.c_str(), 52.f, 20.f, {28, 38, 56}, {255, 224, 150}, 0.32f);
        valBadge->setPosition({width - 89.f, h * 0.5f - 10.f});
        row->addChild(valBadge, 2);

        auto plusSpr = makeBadgeButton("+", 22.f, 20.f, {46, 56, 78}, {238, 244, 255}, 0.40f);
        auto plusItem = CCMenuItemSpriteExtra::create(plusSpr, this, menu_selector(ModernSettingsLayer::onStepFloat));
        plusItem->setTag(1);
        plusItem->setUserObject(CCString::createWithFormat("%s|%f|%f|%f", key, minVal, maxVal, step));
        plusItem->setPosition({width - 24.f, h * 0.5f});
        menu->addChild(plusItem);

        return row;
    }

    CCNode* makeIntCycleRow(float width, char const* key, char const* titleText, char const* const* labels, int count) {
        float h = 30.f;
        auto row = makeRowBase(width, titleText, h);
        int idx = std::clamp(getIntSetting(key, 0), 0, std::max(0, count - 1));

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        row->addChild(menu, 3);

        auto spr = makeBadgeButton(labels[idx], 112.f, 20.f, {48, 66, 98}, {236, 244, 255}, 0.30f);
        auto item = CCMenuItemSpriteExtra::create(spr, this, menu_selector(ModernSettingsLayer::onCycleInt));
        item->setTag(count);
        item->setUserObject(CCString::create(key));
        item->setPosition({width - 64.f, h * 0.5f});
        menu->addChild(item);

        return row;
    }

    CCNode* makeStringCycleRow(float width, char const* key, char const* titleText, char const* const* values, char const* const* labels, int count) {
        float h = 30.f;
        auto row = makeRowBase(width, titleText, h);
        std::string cur = getStringSetting(key, values[0]);
        int idx = findStringIndex(cur, values, count);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        row->addChild(menu, 3);

        auto spr = makeBadgeButton(labels[idx], 108.f, 20.f, {48, 66, 98}, {236, 244, 255}, 0.30f);
        auto item = CCMenuItemSpriteExtra::create(spr, this, menu_selector(ModernSettingsLayer::onCycleString));
        item->setUserObject(CCString::create(key));
        item->setPosition({width - 62.f, h * 0.5f});
        menu->addChild(item);

        return row;
    }

    CCNode* makeColorRow(float width, char const* key, char const* titleText, ColorPresetSpec const* presets, int count) {
        float h = 30.f;
        auto row = makeRowBase(width, titleText, h);
        ccColor3B cur = getColorSetting(key, presets[0].color);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        row->addChild(menu, 3);

        float swatchW = 24.f;
        float gap = 5.f;
        float startX = width - 12.f - (count * swatchW + (count - 1) * gap) + swatchW * 0.5f;

        for (int i = 0; i < count; ++i) {
            bool selected = (cur.r == presets[i].color.r && cur.g == presets[i].color.g && cur.b == presets[i].color.b);
            auto holder = CCNode::create();
            holder->setContentSize({swatchW, 20.f});

            if (selected) {
                auto ring = CCLayerColor::create({255, 255, 255, 245}, swatchW + 4.f, 24.f);
                ring->setPosition({-2.f, -2.f});
                holder->addChild(ring, 0);
            }

            auto fill = CCLayerColor::create({presets[i].color.r, presets[i].color.g, presets[i].color.b, 255}, swatchW, 20.f);
            fill->setPosition({0.f, 0.f});
            holder->addChild(fill, 1);

            auto item = CCMenuItemSpriteExtra::create(holder, this, menu_selector(ModernSettingsLayer::onPickColor));
            item->setTag((presets[i].color.r << 16) | (presets[i].color.g << 8) | presets[i].color.b);
            item->setUserObject(CCString::create(key));
            item->setPosition({startX + i * (swatchW + gap), h * 0.5f});
            menu->addChild(item);
        }

        return row;
    }

    void onSelectTab(CCObject* sender) {
        auto item = static_cast<CCMenuItem*>(sender);
        if (!item) return;
        m_activeTab = std::clamp(item->getTag(), 0, 3);
        this->rebuildTabs();
        this->rebuildContent();
    }

    void onToggleBool(CCObject* sender) {
        auto item = static_cast<CCMenuItem*>(sender);
        auto keyObj = item ? typeinfo_cast<CCString*>(item->getUserObject()) : nullptr;
        if (!keyObj) return;
        char const* key = keyObj->getCString();
        setBoolSetting(key, !getBoolSetting(key, false));
        this->applyLiveHooks(key);
        this->rebuildContent();
    }

    void onStepFloat(CCObject* sender) {
        auto item = static_cast<CCMenuItem*>(sender);
        auto specObj = item ? typeinfo_cast<CCString*>(item->getUserObject()) : nullptr;
        if (!specObj) return;

        char keyBuf[96] = {0};
        float minVal = 0.f;
        float maxVal = 1.f;
        float step = 0.1f;
        if (std::sscanf(specObj->getCString(), "%95[^|]|%f|%f|%f", keyBuf, &minVal, &maxVal, &step) != 4) {
            return;
        }

        float cur = getFloatSetting(keyBuf, minVal);
        float next = cur + static_cast<float>(item->getTag()) * step;
        next = std::round(next / step) * step;
        next = std::clamp(next, minVal, maxVal);
        setFloatSetting(keyBuf, next);
        this->applyLiveHooks(keyBuf);
        this->rebuildContent();
    }

    void onCycleInt(CCObject* sender) {
        auto item = static_cast<CCMenuItem*>(sender);
        auto keyObj = item ? typeinfo_cast<CCString*>(item->getUserObject()) : nullptr;
        if (!keyObj) return;
        int count = std::max(1, item->getTag());
        char const* key = keyObj->getCString();
        int next = (getIntSetting(key, 0) + 1) % count;
        setIntSetting(key, next);
        this->applyLiveHooks(key);
        this->rebuildContent();
    }

    void onCycleString(CCObject* sender) {
        auto item = static_cast<CCMenuItem*>(sender);
        auto keyObj = item ? typeinfo_cast<CCString*>(item->getUserObject()) : nullptr;
        if (!keyObj) return;
        std::string key = keyObj->getCString();

        if (key == "hud-position") {
            int idx = (findStringIndex(getStringSetting(key.c_str(), kLayoutOptions[0]), kLayoutOptions, kLayoutOptionCount) + 1) % kLayoutOptionCount;
            setStringSetting(key.c_str(), kLayoutOptions[idx]);
        } else if (key == "hud-font") {
            int idx = (findStringIndex(getStringSetting(key.c_str(), kFontOptions[0]), kFontOptions, kFontOptionCount) + 1) % kFontOptionCount;
            setStringSetting(key.c_str(), kFontOptions[idx]);
        }
        this->rebuildContent();
    }

    void onPickColor(CCObject* sender) {
        auto item = static_cast<CCMenuItem*>(sender);
        auto keyObj = item ? typeinfo_cast<CCString*>(item->getUserObject()) : nullptr;
        if (!keyObj) return;
        int packed = item->getTag();
        ccColor3B color{
            static_cast<GLubyte>((packed >> 16) & 0xFF),
            static_cast<GLubyte>((packed >> 8) & 0xFF),
            static_cast<GLubyte>(packed & 0xFF),
        };
        setColorSetting(keyObj->getCString(), color);
        this->rebuildContent();
    }

    void applyLiveHooks(char const* key) {
        if (!key) return;
        if (std::strncmp(key, "bloom-", 6) == 0 || std::strcmp(key, "enable-bloom") == 0) {
            BloomRenderer::get().reloadSettings();
        }
        if (
            std::strcmp(key, "audio-enabled") == 0 ||
            std::strcmp(key, "master-volume") == 0 ||
            std::strcmp(key, "bass-boost") == 0 ||
            std::strcmp(key, "treble-boost") == 0 ||
            std::strcmp(key, "stereo-width") == 0 ||
            std::strcmp(key, "reverb-mix") == 0 ||
            std::strcmp(key, "reverb-room") == 0 ||
            std::strcmp(key, "echo-mix") == 0 ||
            std::strcmp(key, "echo-delay") == 0 ||
            std::strcmp(key, "pitch-shift") == 0 ||
            std::strcmp(key, "nightcore-mode") == 0 ||
            std::strcmp(key, "slowed-reverb") == 0
        ) {
            AudioDSP::get().syncFromSettings();
        }
    }

    void onResetTab(CCObject*) {
        if (m_activeTab == 0) {
            setIntSetting("active-shader", 0);
            setFloatSetting("shader-intensity", 1.f);
            setBoolSetting("enable-bloom", false);
            setFloatSetting("bloom-intensity", 0.8f);
            setFloatSetting("bloom-threshold", 0.55f);
            setFloatSetting("bloom-radius", 4.f);
            setBoolSetting("enable-chromatic", false);
            setFloatSetting("chromatic-offset", 2.f);
            setFloatSetting("render-scale", 1.f);
            setBoolSetting("supersampling", false);
            setBoolSetting("smooth-particles", true);
            setBoolSetting("force-glow", false);
            setBoolSetting("no-shake", false);
            setBoolSetting("no-mirror", false);
            setBoolSetting("no-pulse", false);
            setBoolSetting("hide-bg", false);
            setBoolSetting("custom-trail", false);
            setFloatSetting("trail-length", 1.f);
            setFloatSetting("trail-width", 10.f);
            setBoolSetting("player-glow", false);
            setFloatSetting("player-glow-size", 1.2f);
            setBoolSetting("player-outline", false);
            BloomRenderer::get().reloadSettings();
        } else if (m_activeTab == 1) {
            setBoolSetting("noclip", false);
            setBoolSetting("noclip-tint", true);
            setFloatSetting("speedhack", 1.f);
            setBoolSetting("speedhack-audio", true);
            setBoolSetting("auto-retry", false);
            setBoolSetting("no-respawn-blink", false);
            setBoolSetting("practice-music", false);
            setBoolSetting("safe-mode", false);
            setBoolSetting("show-hitboxes", false);
            setBoolSetting("hitboxes-on-death", false);
            setIntSetting("hitbox-shape", 0);
            setFloatSetting("hitbox-opacity", 0.45f);
            setBoolSetting("quick-bar-enabled", true);
            setFloatSetting("quick-bar-opacity", 0.85f);
        } else if (m_activeTab == 2) {
            setBoolSetting("audio-enabled", true);
            setFloatSetting("master-volume", 1.f);
            setFloatSetting("sfx-volume", 1.f);
            setFloatSetting("music-volume", 1.f);
            setFloatSetting("bass-boost", 0.f);
            setFloatSetting("treble-boost", 0.f);
            setFloatSetting("stereo-width", 1.f);
            setFloatSetting("reverb-mix", 0.f);
            setFloatSetting("reverb-room", 0.5f);
            setFloatSetting("echo-mix", 0.f);
            setFloatSetting("echo-delay", 250.f);
            setFloatSetting("pitch-shift", 1.f);
            setBoolSetting("nightcore-mode", false);
            setBoolSetting("slowed-reverb", false);
            setBoolSetting("studio-auto-pause", true);
            setIntSetting("studio-idle-mode", 0);
            setFloatSetting("studio-idle-timeout", 15.f);
            AudioDSP::get().syncFromSettings();
        } else {
            setBoolSetting("show-fps", false);
            setBoolSetting("show-cps", false);
            setBoolSetting("show-clock", false);
            setBoolSetting("clock-seconds", false);
            setBoolSetting("show-playtime", false);
            setBoolSetting("show-attempts", false);
            setBoolSetting("show-percent", false);
            setBoolSetting("hide-ui", false);
            setStringSetting("hud-position", "Top-Left");
            setStringSetting("hud-font", "goldFont.fnt");
            setFloatSetting("hud-scale", 0.6f);
            setFloatSetting("hud-opacity", 0.85f);
            setBoolSetting("hud-rainbow", false);
        }
        Notification::create("Tab settings reset", NotificationIcon::Info, 1.f)->show();
        this->rebuildContent();
    }

    void closeSelf() {
        g_modernSettingsOpen = false;
        this->removeFromParentAndCleanup(true);
    }

    void onClose(CCObject*) {
        this->closeSelf();
    }

    void keyBackClicked() override {
        this->closeSelf();
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent* event) override {
        if (!touch) return true;
        auto loc = this->convertToNodeSpace(touch->getLocation());
        CCRect panelRect{m_panelOrigin.x, m_panelOrigin.y, m_panelSize.width, m_panelSize.height};
        if (!panelRect.containsPoint(loc)) {
            this->closeSelf();
        }
        return true;
    }

public:
    static ModernSettingsLayer* create() {
        auto ret = new ModernSettingsLayer();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

} // namespace

namespace ModernSettingsPopup {

void open() {
    auto scene = CCDirector::sharedDirector()->getRunningScene();
    if (!scene) return;
    if (scene->getChildByTag(kPanelTag)) return;

    auto layer = ModernSettingsLayer::create();
    if (!layer) return;
    layer->setTag(kPanelTag);
    g_modernSettingsOpen = true;
    scene->addChild(layer, 10000);
}

bool isOpen() {
    auto scene = CCDirector::sharedDirector()->getRunningScene();
    return g_modernSettingsOpen && scene && scene->getChildByTag(kPanelTag) != nullptr;
}

} // namespace ModernSettingsPopup
