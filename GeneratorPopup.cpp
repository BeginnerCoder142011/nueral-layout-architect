#include "GeneratorPopup.hpp"
#include <Geode/modify/EditorUI.hpp>
#include <algorithm>
#include <fmt/format.h>

using namespace geode::prelude;

namespace {
    const char* difficultyName(int d) {
        switch (d) {
            case 1: return "Auto";
            case 2: return "Easy";
            case 3: return "Normal";
            case 4: return "Hard";
            case 5: return "Harder";
            case 6: return "Insane";
            case 7: return "Easy Demon";
            case 8: return "Med Demon";
            case 9: return "Hard Demon";
            case 10: return "Insane Demon";
            case 11: return "Extreme Demon";
            default: return "Hard";
        }
    }

    const char* speedName(int s) {
        switch (s) {
            case 0: return "0.5x";
            case 1: return "1x";
            case 2: return "2x";
            case 3: return "3x";
            case 4: return "4x";
            default: return "1x";
        }
    }

    const char* gamemodeName(int g) {
        switch (g) {
            case 0: return "Mixed";
            case 1: return "Cube";
            case 2: return "Ship";
            case 3: return "Ball";
            case 4: return "UFO";
            case 5: return "Wave";
            case 6: return "Robot";
            case 7: return "Spider";
            case 8: return "Swing";
            default: return "Mixed";
        }
    }

    const char* themeName(int t) {
        switch (t) {
            case 0: return "Layout Only";
            case 1: return "Neon Cyber";
            case 2: return "Modern Clean";
            case 3: return "Tech Factory";
            case 4: return "Sunset Glow";
            case 5: return "Core / Hell";
            default: return "Neon Cyber";
        }
    }
}

GeneratorPopup* GeneratorPopup::create(EditorUI* editorUI) {
    auto ret = new GeneratorPopup();
    if (ret && ret->init(editorUI)) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool GeneratorPopup::init(EditorUI* editorUI) {
    if (!this->initWithColor({0, 0, 0, 165})) return false;
    m_editorUI = editorUI;

    auto winSize = CCDirector::sharedDirector()->getWinSize();

    m_mainLayer = CCLayer::create();
    this->addChild(m_mainLayer);

    auto bg = cocos2d::extension::CCScale9Sprite::create("GJ_square01.png");
    bg->setContentSize({440.f, 290.f});
    bg->setPosition(winSize / 2.f);
    m_mainLayer->addChild(bg);

    auto title = CCLabelBMFont::create("Neural Layout Architect (42 Options)", "goldFont.fnt");
    title->setScale(0.62f);
    title->setPosition({winSize.width / 2.f, winSize.height / 2.f + 126.f});
    m_mainLayer->addChild(title);

    m_statusLabel = CCLabelBMFont::create("Ready - Scroll to customize all 42 parameters", "chatFont.fnt");
    m_statusLabel->setScale(0.68f);
    m_statusLabel->setColor({150, 240, 255});
    m_statusLabel->setPosition({winSize.width / 2.f, winSize.height / 2.f + 106.f});
    m_mainLayer->addChild(m_statusLabel);

    auto listBg = cocos2d::extension::CCScale9Sprite::create("square02b_001.png");
    listBg->setColor({0, 0, 0});
    listBg->setOpacity(95);
    listBg->setContentSize({396.f, 182.f});
    listBg->setPosition({winSize.width / 2.f, winSize.height / 2.f + 4.f});
    m_mainLayer->addChild(listBg);

    m_scrollLayer = geode::ScrollLayer::create({0.f, 0.f, 390.f, 178.f});
    m_scrollLayer->setPosition({winSize.width / 2.f - 195.f, winSize.height / 2.f - 85.f});
    m_mainLayer->addChild(m_scrollLayer, 2);

    this->buildOptionsList();

    m_buttonMenu = CCMenu::create();
    m_buttonMenu->setPosition({0.f, 0.f});
    m_mainLayer->addChild(m_buttonMenu, 5);

    auto closeSpr = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
    closeSpr->setScale(0.75f);
    auto closeBtn = CCMenuItemSpriteExtra::create(closeSpr, this, menu_selector(GeneratorPopup::onClose));
    closeBtn->setPosition({winSize.width / 2.f - 208.f, winSize.height / 2.f + 132.f});
    m_buttonMenu->addChild(closeBtn);

    auto analyzeSpr = ButtonSprite::create("Analyze Level", "goldFont.fnt", "GJ_button_04.png", 0.65f);
    auto analyzeBtn = CCMenuItemSpriteExtra::create(analyzeSpr, this, menu_selector(GeneratorPopup::onAnalyzeClicked));
    analyzeBtn->setPosition({winSize.width / 2.f - 95.f, winSize.height / 2.f - 114.f});
    m_buttonMenu->addChild(analyzeBtn);

    auto genSpr = ButtonSprite::create("Generate Layout", "goldFont.fnt", "GJ_button_01.png", 0.72f);
    auto genBtn = CCMenuItemSpriteExtra::create(genSpr, this, menu_selector(GeneratorPopup::onGenerateClicked));
    genBtn->setPosition({winSize.width / 2.f + 85.f, winSize.height / 2.f - 114.f});
    m_buttonMenu->addChild(genBtn);

    this->setKeypadEnabled(true);
    this->setTouchEnabled(true);
    return true;
}

void GeneratorPopup::addSectionHeader(CCNode* parent, float& y, const char* title) {
    y -= 22.f;
    auto lbl = CCLabelBMFont::create(title, "goldFont.fnt");
    lbl->setScale(0.52f);
    lbl->setAnchorPoint({0.f, 0.5f});
    lbl->setPosition({10.f, y});
    parent->addChild(lbl);
    y -= 6.f;
}

void GeneratorPopup::addToggleRow(CCNode* parent, float& y, int optionId, const char* label, bool initialValue) {
    y -= 24.f;
    auto lbl = CCLabelBMFont::create(label, "bigFont.fnt");
    lbl->setScale(0.36f);
    lbl->setAnchorPoint({0.f, 0.5f});
    lbl->setPosition({14.f, y});
    parent->addChild(lbl);

    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    parent->addChild(menu);

    auto toggler = CCMenuItemToggler::createWithStandardSprites(
        this, menu_selector(GeneratorPopup::onToggleOption), 0.62f
    );
    toggler->setTag(optionId);
    toggler->toggle(initialValue);
    toggler->setPosition({355.f, y});
    menu->addChild(toggler);
}

void GeneratorPopup::addStepperRow(CCNode* parent, float& y, int optionId, const char* label, const std::string& valueText) {
    y -= 24.f;
    auto lbl = CCLabelBMFont::create(label, "bigFont.fnt");
    lbl->setScale(0.36f);
    lbl->setAnchorPoint({0.f, 0.5f});
    lbl->setPosition({14.f, y});
    parent->addChild(lbl);

    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    parent->addChild(menu);

    auto leftSpr = CCSprite::createWithSpriteFrameName("edit_leftBtn_001.png");
    leftSpr->setScale(0.65f);
    auto leftBtn = CCMenuItemSpriteExtra::create(leftSpr, this, menu_selector(GeneratorPopup::onStepDown));
    leftBtn->setTag(optionId);
    leftBtn->setPosition({260.f, y});
    menu->addChild(leftBtn);

    auto valLbl = CCLabelBMFont::create(valueText.c_str(), "bigFont.fnt");
    valLbl->setScale(0.35f);
    valLbl->setPosition({315.f, y});
    parent->addChild(valLbl);

    auto rightSpr = CCSprite::createWithSpriteFrameName("edit_rightBtn_001.png");
    rightSpr->setScale(0.65f);
    auto rightBtn = CCMenuItemSpriteExtra::create(rightSpr, this, menu_selector(GeneratorPopup::onStepUp));
    rightBtn->setTag(optionId);
    rightBtn->setPosition({370.f, y});
    menu->addChild(rightBtn);
}

void GeneratorPopup::buildOptionsList() {
    auto content = m_scrollLayer->m_contentLayer;
    content->removeAllChildrenWithCleanup(true);

    float totalHeight = 1220.f;
    content->setContentSize({390.f, totalHeight});
    float y = totalHeight - 4.f;

    // Section 1: Core & Pacing (1-4)
    addSectionHeader(content, y, "--- 1. Core & Pacing ---");
    addStepperRow(content, y, 1, "1. Length (Seconds)", fmt::format("{}s", m_config.lengthSeconds));
    addStepperRow(content, y, 2, "2. Difficulty Tier", difficultyName(m_config.difficulty));
    addStepperRow(content, y, 3, "3. Starting Speed", speedName(m_config.startSpeed));
    addStepperRow(content, y, 4, "4. Speed Change Rate", fmt::format("{}%", m_config.speedChangeFreq));

    // Section 2: Gamemodes & Portals (5-18)
    addSectionHeader(content, y, "--- 2. Gamemodes & Portals ---");
    addStepperRow(content, y, 5, "5. Primary Gamemode", gamemodeName(m_config.primaryGamemode));
    addToggleRow(content, y, 6, "6. Allow Cube Sections", m_config.allowCube);
    addToggleRow(content, y, 7, "7. Allow Ship Sections", m_config.allowShip);
    addToggleRow(content, y, 8, "8. Allow Ball Sections", m_config.allowBall);
    addToggleRow(content, y, 9, "9. Allow UFO Sections", m_config.allowUFO);
    addToggleRow(content, y, 10, "10. Allow Wave Sections", m_config.allowWave);
    addToggleRow(content, y, 11, "11. Allow Robot Sections", m_config.allowRobot);
    addToggleRow(content, y, 12, "12. Allow Spider Sections", m_config.allowSpider);
    addToggleRow(content, y, 13, "13. Allow Swing Sections", m_config.allowSwing);
    addStepperRow(content, y, 14, "14. Gamemode Switch Rate", fmt::format("{}%", m_config.gamemodeSwitchRate));
    addStepperRow(content, y, 15, "15. Dual Mode Frequency", fmt::format("{}%", m_config.dualFreq));
    addStepperRow(content, y, 16, "16. Mini Size Frequency", fmt::format("{}%", m_config.miniFreq));
    addStepperRow(content, y, 17, "17. Mirror Portal Freq", fmt::format("{}%", m_config.mirrorFreq));
    addStepperRow(content, y, 18, "18. Gravity Flip Freq", fmt::format("{}%", m_config.gravityFlipFreq));

    // Section 3: Orbs & Pads (19-23)
    addSectionHeader(content, y, "--- 3. Orbs & Pads ---");
    addStepperRow(content, y, 19, "19. Orb Density", fmt::format("{}%", m_config.orbDensity));
    addToggleRow(content, y, 20, "20. Yellow & Pink Orbs", m_config.useBasicOrbs);
    addToggleRow(content, y, 21, "21. Blue & Green Orbs", m_config.useGravityOrbs);
    addToggleRow(content, y, 22, "22. Red, Black & Dash Orbs", m_config.useSpecialOrbs);
    addStepperRow(content, y, 23, "23. Jump Pad Density", fmt::format("{}%", m_config.padDensity));

    // Section 4: Hazards, Physics & Coins (24-32)
    addSectionHeader(content, y, "--- 4. Hazards, Physics & Coins ---");
    addStepperRow(content, y, 24, "24. Spike Hazard Density", fmt::format("{}%", m_config.spikeDensity));
    addStepperRow(content, y, 25, "25. Sawblade Density", fmt::format("{}%", m_config.sawDensity));
    addStepperRow(content, y, 26, "26. Slope / Ramp Usage", fmt::format("{}%", m_config.slopeFreq));
    addStepperRow(content, y, 27, "27. Moving Platforms", fmt::format("{}%", m_config.movingPlatFreq));
    addStepperRow(content, y, 28, "28. Height Verticality", fmt::format("{}%", m_config.verticality));
    addToggleRow(content, y, 29, "29. Sightreadable Lead-In", m_config.fairLeadIn);
    addToggleRow(content, y, 30, "30. Verify Jump Physics", m_config.verifyPhysics);
    addToggleRow(content, y, 31, "31. Append After Level End", m_config.continueFromEnd);
    addStepperRow(content, y, 32, "32. Auto-Place Coins", fmt::format("{}", m_config.coinCount));

    // Section 5: Decoration & Triggers (33-38)
    addSectionHeader(content, y, "--- 5. Decoration & Triggers ---");
    addStepperRow(content, y, 33, "33. Decoration Theme", themeName(m_config.decoTheme));
    addStepperRow(content, y, 34, "34. Block Detail Density", fmt::format("{}%", m_config.blockDecoDensity));
    addStepperRow(content, y, 35, "35. Air / BG Deco Density", fmt::format("{}%", m_config.airDecoDensity));
    addToggleRow(content, y, 36, "36. Ground & Ceiling Trim", m_config.bordersEnabled);
    addToggleRow(content, y, 37, "37. Color Pulse Triggers", m_config.pulseTriggers);
    addToggleRow(content, y, 38, "38. Camera Zoom Triggers", m_config.cameraTriggers);

    // Section 6: Audio & Beat Sync (39-42)
    addSectionHeader(content, y, "--- 6. Audio & Beat Sync ---");
    addStepperRow(content, y, 39, "39. Song BPM", fmt::format("{} BPM", m_config.bpm));
    addToggleRow(content, y, 40, "40. Snap to Musical Beats", m_config.beatSync);
    addToggleRow(content, y, 41, "41. Use Custom Song ID", m_config.useCustomSong);

    y -= 26.f;
    auto songLbl = CCLabelBMFont::create(
        m_config.useCustomSong ? "42. Custom Newgrounds ID:" : "42. Official Track (0-21):",
        "bigFont.fnt"
    );
    songLbl->setScale(0.36f);
    songLbl->setAnchorPoint({0.f, 0.5f});
    songLbl->setPosition({14.f, y});
    content->addChild(songLbl);

    m_songInput = geode::TextInput::create(95.f, "0");
    m_songInput->setCommonFilter(geode::CommonFilter::Int);
    m_songInput->setString(std::to_string(
        m_config.useCustomSong ? m_config.customSongID : m_config.officialSongID
    ));
    m_songInput->setPosition({325.f, y});
    content->addChild(m_songInput);

    m_scrollLayer->moveToTop();
}

void GeneratorPopup::refreshUI() {
    float prevY = m_scrollLayer->m_contentLayer->getPositionY();
    this->buildOptionsList();
    m_scrollLayer->m_contentLayer->setPositionY(prevY);
}

void GeneratorPopup::onToggleOption(CCObject* sender) {
    auto* toggler = static_cast<CCMenuItemToggler*>(sender);
    bool newState = !toggler->isToggled();
    switch (toggler->getTag()) {
        case 6: m_config.allowCube = newState; break;
        case 7: m_config.allowShip = newState; break;
        case 8: m_config.allowBall = newState; break;
        case 9: m_config.allowUFO = newState; break;
        case 10: m_config.allowWave = newState; break;
        case 11: m_config.allowRobot = newState; break;
        case 12: m_config.allowSpider = newState; break;
        case 13: m_config.allowSwing = newState; break;
        case 20: m_config.useBasicOrbs = newState; break;
        case 21: m_config.useGravityOrbs = newState; break;
        case 22: m_config.useSpecialOrbs = newState; break;
        case 29: m_config.fairLeadIn = newState; break;
        case 30: m_config.verifyPhysics = newState; break;
        case 31: m_config.continueFromEnd = newState; break;
        case 36: m_config.bordersEnabled = newState; break;
        case 37: m_config.pulseTriggers = newState; break;
        case 38: m_config.cameraTriggers = newState; break;
        case 40: m_config.beatSync = newState; break;
        case 41:
            m_config.useCustomSong = newState;
            this->refreshUI();
            break;
        default: break;
    }
}

void GeneratorPopup::onStepDown(CCObject* sender) {
    switch (sender->getTag()) {
        case 1: m_config.lengthSeconds = std::max(15, m_config.lengthSeconds - 15); break;
        case 2: m_config.difficulty = std::max(1, m_config.difficulty - 1); break;
        case 3: m_config.startSpeed = std::max(0, m_config.startSpeed - 1); break;
        case 4: m_config.speedChangeFreq = std::max(0, m_config.speedChangeFreq - 10); break;
        case 5: m_config.primaryGamemode = std::max(0, m_config.primaryGamemode - 1); break;
        case 14: m_config.gamemodeSwitchRate = std::max(0, m_config.gamemodeSwitchRate - 10); break;
        case 15: m_config.dualFreq = std::max(0, m_config.dualFreq - 10); break;
        case 16: m_config.miniFreq = std::max(0, m_config.miniFreq - 10); break;
        case 17: m_config.mirrorFreq = std::max(0, m_config.mirrorFreq - 10); break;
        case 18: m_config.gravityFlipFreq = std::max(0, m_config.gravityFlipFreq - 10); break;
        case 19: m_config.orbDensity = std::max(0, m_config.orbDensity - 10); break;
        case 23: m_config.padDensity = std::max(0, m_config.padDensity - 10); break;
        case 24: m_config.spikeDensity = std::max(0, m_config.spikeDensity - 10); break;
        case 25: m_config.sawDensity = std::max(0, m_config.sawDensity - 10); break;
        case 26: m_config.slopeFreq = std::max(0, m_config.slopeFreq - 10); break;
        case 27: m_config.movingPlatFreq = std::max(0, m_config.movingPlatFreq - 10); break;
        case 28: m_config.verticality = std::max(0, m_config.verticality - 10); break;
        case 32: m_config.coinCount = std::max(0, m_config.coinCount - 1); break;
        case 33: m_config.decoTheme = std::max(0, m_config.decoTheme - 1); break;
        case 34: m_config.blockDecoDensity = std::max(0, m_config.blockDecoDensity - 10); break;
        case 35: m_config.airDecoDensity = std::max(0, m_config.airDecoDensity - 10); break;
        case 39: m_config.bpm = std::max(60, m_config.bpm - 4); break;
        default: break;
    }
    this->refreshUI();
}

void GeneratorPopup::onStepUp(CCObject* sender) {
    switch (sender->getTag()) {
        case 1: m_config.lengthSeconds = std::min(180, m_config.lengthSeconds + 15); break;
        case 2: m_config.difficulty = std::min(11, m_config.difficulty + 1); break;
        case 3: m_config.startSpeed = std::min(4, m_config.startSpeed + 1); break;
        case 4: m_config.speedChangeFreq = std::min(100, m_config.speedChangeFreq + 10); break;
        case 5: m_config.primaryGamemode = std::min(8, m_config.primaryGamemode + 1); break;
        case 14: m_config.gamemodeSwitchRate = std::min(100, m_config.gamemodeSwitchRate + 10); break;
        case 15: m_config.dualFreq = std::min(100, m_config.dualFreq + 10); break;
        case 16: m_config.miniFreq = std::min(100, m_config.miniFreq + 10); break;
        case 17: m_config.mirrorFreq = std::min(100, m_config.mirrorFreq + 10); break;
        case 18: m_config.gravityFlipFreq = std::min(100, m_config.gravityFlipFreq + 10); break;
        case 19: m_config.orbDensity = std::min(100, m_config.orbDensity + 10); break;
        case 23: m_config.padDensity = std::min(100, m_config.padDensity + 10); break;
        case 24: m_config.spikeDensity = std::min(100, m_config.spikeDensity + 10); break;
        case 25: m_config.sawDensity = std::min(100, m_config.sawDensity + 10); break;
        case 26: m_config.slopeFreq = std::min(100, m_config.slopeFreq + 10); break;
        case 27: m_config.movingPlatFreq = std::min(100, m_config.movingPlatFreq + 10); break;
        case 28: m_config.verticality = std::min(100, m_config.verticality + 10); break;
        case 32: m_config.coinCount = std::min(3, m_config.coinCount + 1); break;
        case 33: m_config.decoTheme = std::min(5, m_config.decoTheme + 1); break;
        case 34: m_config.blockDecoDensity = std::min(100, m_config.blockDecoDensity + 10); break;
        case 35: m_config.airDecoDensity = std::min(100, m_config.airDecoDensity + 10); break;
        case 39: m_config.bpm = std::min(240, m_config.bpm + 4); break;
        default: break;
    }
    this->refreshUI();
}

void GeneratorPopup::onAnalyzeClicked(CCObject*) {
    if (!m_editorUI || !m_editorUI->m_editorLayer) return;
    auto res = GameplayAnalyzer::analyzeEditor(m_editorUI->m_editorLayer);
    m_statusLabel->setString(res.summaryText.c_str());
}

void GeneratorPopup::onGenerateClicked(CCObject*) {
    if (m_songInput) {
        int val = geode::utils::numFromString<int>(m_songInput->getString()).unwrapOr(0);
        if (m_config.useCustomSong) {
            m_config.customSongID = std::max(0, val);
        } else {
            m_config.officialSongID = std::clamp(val, 0, 21);
        }
    }

    int spawned = LevelGenerator::generateIntoEditor(m_editorUI, m_config);
    m_statusLabel->setString(fmt::format("Generated {} verified objects!", spawned).c_str());
}

void GeneratorPopup::onClose(CCObject*) {
    this->removeFromParentAndCleanup(true);
}

void GeneratorPopup::keyBackClicked() {
    this->onClose(nullptr);
}

class $modify(ArchitectEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        auto spr = CircleButtonSprite::createWithSpriteFrameName(
            "GJ_hammerIcon_001.png", 1.f,
            CircleBaseColor::Cyan, CircleBaseSize::Small
        );
        auto btn = CCMenuItemSpriteExtra::create(
            spr, this, menu_selector(ArchitectEditorUI::onOpenArchitect)
        );
        btn->setID("neural-layout-architect-btn"_spr);

        if (auto menu = this->getChildByID("editor-buttons-menu")) {
            menu->addChild(btn);
            menu->updateLayout();
        } else if (auto pauseMenu = this->getChildByID("pause-button-menu")) {
            pauseMenu->addChild(btn);
            pauseMenu->updateLayout();
        } else {
            auto fallback = CCMenu::create();
            fallback->setPosition({45.f, CCDirector::sharedDirector()->getWinSize().height - 45.f});
            fallback->addChild(btn);
            this->addChild(fallback, 100);
        }

        return true;
    }

    void onOpenArchitect(CCObject*) {
        if (auto popup = GeneratorPopup::create(this)) {
            popup->show();
        }
    }
};
