#include "GeneratorPopup.hpp"
#include "GameplayAnalyzer.hpp"
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

GeneratorPopup* GeneratorPopup::create() {
    auto ret = new GeneratorPopup();
    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool GeneratorPopup::init() {
    if (!Popup::init(440.0f, 285.0f)) return false;

    this->setTitle("Neural Layout Architect (42 Options)");

    const auto& prof = GameplayAnalyzer::get().getProfile();
    m_profileLabel = CCLabelBMFont::create(
        fmt::format("Your Profile: {:.1f} CPS | Sync {:.0f}% | Hold {:.0f}% | Inputs: {}",
            prof.avgCPS, prof.beatSyncAccuracy * 100.0f, prof.holdRatio * 100.0f, prof.totalInputsRecorded).c_str(),
        "goldFont.fnt"
    );
    m_profileLabel->setScale(0.36f);
    m_profileLabel->setPosition({ m_size.width * 0.5f, m_size.height - 34.0f });
    m_mainLayer->addChild(m_profileLabel);

    CCSize scrollSize = { 406.0f, 186.0f };
    m_scrollLayer = ScrollLayer::create(scrollSize);
    m_scrollLayer->setPosition({ (m_size.width - scrollSize.width) * 0.5f, 52.0f });
    m_scrollLayer->enableScrollWheel(true);

    auto bg = CCScale9Sprite::create("square02b_001.png");
    bg->setColor({ 0, 0, 0 });
    bg->setOpacity(95);
    bg->setContentSize(scrollSize);
    bg->setPosition(m_scrollLayer->getPosition() + scrollSize * 0.5f);
    m_mainLayer->addChild(bg);
    m_mainLayer->addChild(m_scrollLayer);

    rebuildScrollContent();

    m_estimateLabel = CCLabelBMFont::create("Est. Objects: 0", "chatFont.fnt");
    m_estimateLabel->setScale(0.62f);
    m_estimateLabel->setPosition({ m_size.width * 0.5f, 41.0f });
    m_mainLayer->addChild(m_estimateLabel);
    updateEstimateLabel();

    auto* btnMenu = CCMenu::create();
    btnMenu->setPosition({ m_size.width * 0.5f, 20.0f });
    m_mainLayer->addChild(btnMenu);

    auto makeBtn = [](const char* text, const char* sprite, float scale) {
        auto spr = ButtonSprite::create(text, "bigFont.fnt", sprite, scale);
        spr->setScale(0.65f);
        return spr;
    };

    auto* genBtn = CCMenuItemSpriteExtra::create(
        makeBtn("GENERATE LEVEL", "GJ_button_01.png", 0.8f),
        this, menu_selector(GeneratorPopup::onGenerate)
    );
    genBtn->setPosition({ -105.0f, 0.0f });
    btnMenu->addChild(genBtn);

    auto* songBtn = CCMenuItemSpriteExtra::create(
        makeBtn("SET SONG", "GJ_button_02.png", 0.8f),
        this, menu_selector(GeneratorPopup::onApplySongOnly)
    );
    songBtn->setPosition({ 18.0f, 0.0f });
    btnMenu->addChild(songBtn);

    auto* scanBtn = CCMenuItemSpriteExtra::create(
        makeBtn("SCAN LVL", "GJ_button_05.png", 0.8f),
        this, menu_selector(GeneratorPopup::onAnalyzeCurrentLevel)
    );
    scanBtn->setPosition({ 125.0f, 0.0f });
    btnMenu->addChild(scanBtn);

    return true;
}

void GeneratorPopup::updateEstimateLabel() {
    if (!m_estimateLabel) return;
    int est = LevelGenerator::estimateObjectCount(m_cfg);
    float units = LevelGenerator::computeTotalUnitsX(m_cfg);
    int blocks = static_cast<int>(units / 30.0f);
    m_estimateLabel->setString(
        fmt::format("Est. Objects: {} (Cap: {}) | Length: {} blocks ({:.1f}s @ 1x)",
            est, m_cfg.maxObjectCount, blocks, units / 311.58f).c_str()
    );
}

void GeneratorPopup::rebuildScrollContent() {
    auto* content = m_scrollLayer->m_contentLayer;
    content->removeAllChildrenWithCleanup(true);

    float totalHeight = 1310.0f;
    content->setContentSize({ m_scrollLayer->getContentWidth(), totalHeight });
    float y = totalHeight - 16.0f;

    // --- SECTION 1: LENGTH (Options 1-5) ---
    addSectionHeader(content, y, "1. ULTRA-SPECIFIC LENGTH CONTROLS");
    addCycleRow(content, y, 1, "Length Measurement Mode", &m_cfg.lengthMode, { "Seconds", "Blocks", "Beats", "GD Tier" });
    addNumberInputRow(content, y, 2, "Exact Seconds (3.0 - 600.0s)", true, nullptr, &m_cfg.targetSeconds);
    addNumberInputRow(content, y, 3, "Exact Blocks (30 - 30000)", false, &m_cfg.targetBlocks, nullptr);
    addIntStepperRow(content, y, 4, "Exact Beat Count", &m_cfg.targetBeats, 8, 1024, 8);
    addCycleRow(content, y, 5, "GD Length Tier Preset", &m_cfg.gdLengthTier, { "Tiny", "Short", "Medium", "Long", "XL", "Marathon" });

    // --- SECTION 2: DIFFICULTY & AI ANALYSIS (Options 6-10) ---
    addSectionHeader(content, y, "2. DIFFICULTY & GAMEPLAY ANALYSIS");
    addCycleRow(content, y, 6, "Difficulty Tier", &m_cfg.difficultyTier, {
        "Auto", "Easy", "Normal", "Hard", "Harder", "Insane",
        "Easy Demon", "Med Demon", "Hard Demon", "Insane Demon", "Extreme Demon"
    });
    addFloatStepperRow(content, y, 7, "Fine Decimal Difficulty (0-10)", &m_cfg.exactDifficulty, 0.5f, 10.0f, 0.25f, "/10");
    addToggleRow(content, y, 8, "Adapt To Your Gameplay Profile", &m_cfg.useGameplayAnalysis);
    addIntStepperRow(content, y, 9, "Max Consecutive Spikes", &m_cfg.maxConsecutiveSpikes, 1, 4, 1);
    addFloatStepperRow(content, y, 10, "Hitbox Tightness Factor", &m_cfg.hitboxForgiveness, 0.50f, 1.00f, 0.05f, "x");

    // --- SECTION 3: OBJECT COUNTS (Options 11-13) ---
    addSectionHeader(content, y, "3. OBJECT COUNTS & DENSITY");
    addNumberInputRow(content, y, 11, "Hard Object Count Cap", false, &m_cfg.maxObjectCount, nullptr);
    addFloatStepperRow(content, y, 12, "Object Density Multiplier", &m_cfg.objectDensity, 0.25f, 2.50f, 0.25f, "x");
    addToggleRow(content, y, 13, "Enforce Strict Object Cap", &m_cfg.enforceStrictObjCap);

    // --- SECTION 4: SONG CHANGER & SYNC (Options 14-20) ---
    addSectionHeader(content, y, "4. SONG CHANGER & BEAT SYNC");
    addToggleRow(content, y, 14, "Use Custom Newgrounds Song ID", &m_cfg.useCustomSong);
    addIntStepperRow(content, y, 15, "Official Song ID (0-22)", &m_cfg.officialSongID, 0, 22, 1);
    addNumberInputRow(content, y, 16, "Custom Song ID (Newgrounds)", false, &m_cfg.customSongID, nullptr);
    addFloatStepperRow(content, y, 17, "Song Start Offset (sec)", &m_cfg.songStartOffset, 0.0f, 180.0f, 5.0f, "s");
    addNumberInputRow(content, y, 18, "Song Tempo (BPM)", true, nullptr, &m_cfg.songBPM);
    addIntStepperRow(content, y, 19, "Beat Snap Subdivision (1/N)", &m_cfg.beatSubdivision, 1, 4, 1);
    addToggleRow(content, y, 20, "Sync Portals To Song Beats", &m_cfg.syncPortalsToBeats);

    // --- SECTION 5: GAMEMODE WEIGHTS (Options 21-28) ---
    addSectionHeader(content, y, "5. GAMEMODE WEIGHTS (0 - 100%)");
    addIntStepperRow(content, y, 21, "Cube Portal Weight", &m_cfg.weightCube, 0, 100, 10);
    addIntStepperRow(content, y, 22, "Ship Portal Weight", &m_cfg.weightShip, 0, 100, 10);
    addIntStepperRow(content, y, 23, "Ball Portal Weight", &m_cfg.weightBall, 0, 100, 10);
    addIntStepperRow(content, y, 24, "UFO Portal Weight", &m_cfg.weightUFO, 0, 100, 10);
    addIntStepperRow(content, y, 25, "Wave Portal Weight", &m_cfg.weightWave, 0, 100, 10);
    addIntStepperRow(content, y, 26, "Robot Portal Weight", &m_cfg.weightRobot, 0, 100, 10);
    addIntStepperRow(content, y, 27, "Spider Portal Weight", &m_cfg.weightSpider, 0, 100, 10);
    addIntStepperRow(content, y, 28, "Swing (2.2) Portal Weight", &m_cfg.weightSwing, 0, 100, 10);

    // --- SECTION 6: MECHANICS & SPEED (Options 29-34) ---
    addSectionHeader(content, y, "6. MECHANICS, SPEED & SIGHTREADABILITY");
    addToggleRow(content, y, 29, "Allow Dual Mode Sections", &m_cfg.allowDualMode);
    addIntStepperRow(content, y, 30, "Dual Section Frequency", &m_cfg.dualFrequency, 0, 100, 10);
    addIntStepperRow(content, y, 31, "Mini Size Portal Frequency", &m_cfg.miniPortalFreq, 0, 100, 10);
    addToggleRow(content, y, 32, "Allow Mirror Portals", &m_cfg.allowMirrorPortals);
    addCycleRow(content, y, 33, "Speed Progression Curve", &m_cfg.speedCurve, { "Constant", "Escalating", "Drop-Synced", "Dynamic" });
    addCycleRow(content, y, 34, "Starting Speed Portal", &m_cfg.baseSpeed, { "0.5x Slow", "1x Normal", "2x Fast", "3x Very Fast", "4x Max" });

    // --- SECTION 7: ORBS, DECO, COINS & SEED (Options 35-42) ---
    addSectionHeader(content, y, "7. ORBS, DECORATION, TRIGGERS & COINS");
    addToggleRow(content, y, 35, "Allow Green/Black/Dash Orbs", &m_cfg.allowAllOrbs);
    addIntStepperRow(content, y, 36, "Jump Orb Frequency", &m_cfg.orbFrequency, 0, 100, 10);
    addIntStepperRow(content, y, 37, "Jump Pad Frequency", &m_cfg.padFrequency, 0, 100, 10);
    addFloatStepperRow(content, y, 38, "Sightread Safe Buffer (Beats)", &m_cfg.sightreadBeats, 0.5f, 4.0f, 0.5f, "b");
    addCycleRow(content, y, 39, "Decoration Style", &m_cfg.decoStyle, {
        "Layout Only", "Modern Clean", "Neon Cyber", "Tech Core", "Minimalist"
    });
    addCycleRow(content, y, 40, "Color Palette Theme", &m_cfg.colorTheme, {
        "Auto Song Mood", "Synthwave", "Monochrome", "Solar", "Abyssal", "Pastel"
    });
    addToggleRow(content, y, 41, "Auto-Place Color Triggers", &m_cfg.autoColorTriggers);
    addIntStepperRow(content, y, 42, "Verified User Coins (0-3)", &m_cfg.userCoinCount, 0, 3, 1);

    m_scrollLayer->moveToTop();
}

void GeneratorPopup::addSectionHeader(CCNode* container, float& y, const char* title) {
    auto* lbl = CCLabelBMFont::create(title, "goldFont.fnt");
    lbl->setScale(0.42f);
    lbl->setAnchorPoint({ 0.0f, 0.5f });
    lbl->setPosition({ 10.0f, y });
    container->addChild(lbl);
    y -= 24.0f;
}

void GeneratorPopup::addToggleRow(CCNode* container, float& y, int num, const char* label, bool* target) {
    auto* lbl = CCLabelBMFont::create(fmt::format("{}. {}", num, label).c_str(), "chatFont.fnt");
    lbl->setScale(0.65f);
    lbl->setAnchorPoint({ 0.0f, 0.5f });
    lbl->setPosition({ 14.0f, y });
    container->addChild(lbl);

    auto* menu = CCMenu::create();
    menu->setPosition({ 360.0f, y });
    container->addChild(menu);

    auto* toggler = CCMenuItemExt::createTogglerWithStandardSprites(
        0.55f,
        [this, target](CCMenuItemToggler* sender) {
            *target = !sender->isToggled();
            this->updateEstimateLabel();
        }
    );
    toggler->toggle(*target);
    menu->addChild(toggler);
    y -= 25.0f;
}

void GeneratorPopup::addCycleRow(CCNode* container, float& y, int num, const char* label, int* target, const std::vector<std::string>& names) {
    auto* lbl = CCLabelBMFont::create(fmt::format("{}. {}", num, label).c_str(), "chatFont.fnt");
    lbl->setScale(0.65f);
    lbl->setAnchorPoint({ 0.0f, 0.5f });
    lbl->setPosition({ 14.0f, y });
    container->addChild(lbl);

    int idx = std::clamp(*target, 0, static_cast<int>(names.size()) - 1);
    auto* valLbl = CCLabelBMFont::create(names[idx].c_str(), "bigFont.fnt");
    valLbl->setScale(0.32f);
    valLbl->setColor({ 120, 240, 255 });
    valLbl->setPosition({ 335.0f, y });
    container->addChild(valLbl);

    auto* menu = CCMenu::create();
    menu->setPosition({ 385.0f, y });
    container->addChild(menu);

    auto* nextSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    nextSpr->setFlipX(true);
    nextSpr->setScale(0.42f);
    auto* nextBtn = CCMenuItemExt::createSpriteExtra(
        nextSpr,
        [this, target, names, valLbl](CCObject*) {
            *target = (*target + 1) % static_cast<int>(names.size());
            valLbl->setString(names[*target].c_str());
            this->updateEstimateLabel();
        }
    );
    menu->addChild(nextBtn);
    y -= 25.0f;
}

void GeneratorPopup::addIntStepperRow(CCNode* container, float& y, int num, const char* label, int* target, int minV, int maxV, int step) {
    auto* lbl = CCLabelBMFont::create(fmt::format("{}. {}", num, label).c_str(), "chatFont.fnt");
    lbl->setScale(0.65f);
    lbl->setAnchorPoint({ 0.0f, 0.5f });
    lbl->setPosition({ 14.0f, y });
    container->addChild(lbl);

    auto* valLbl = CCLabelBMFont::create(fmt::format("{}", *target).c_str(), "bigFont.fnt");
    valLbl->setScale(0.34f);
    valLbl->setPosition({ 342.0f, y });
    container->addChild(valLbl);

    auto* menu = CCMenu::create();
    menu->setPosition({ 0.0f, y });
    container->addChild(menu);

    auto* minusSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    minusSpr->setScale(0.40f);
    auto* minusBtn = CCMenuItemExt::createSpriteExtra(
        minusSpr,
        [this, target, minV, maxV, step, valLbl](CCObject*) {
            *target = std::clamp(*target - step, minV, maxV);
            valLbl->setString(fmt::format("{}", *target).c_str());
            this->updateEstimateLabel();
        }
    );
    minusBtn->setPosition({ 305.0f, 0.0f });
    menu->addChild(minusBtn);

    auto* plusSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    plusSpr->setFlipX(true);
    plusSpr->setScale(0.40f);
    auto* plusBtn = CCMenuItemExt::createSpriteExtra(
        plusSpr,
        [this, target, minV, maxV, step, valLbl](CCObject*) {
            *target = std::clamp(*target + step, minV, maxV);
            valLbl->setString(fmt::format("{}", *target).c_str());
            this->updateEstimateLabel();
        }
    );
    plusBtn->setPosition({ 380.0f, 0.0f });
    menu->addChild(plusBtn);

    y -= 25.0f;
}

void GeneratorPopup::addFloatStepperRow(CCNode* container, float& y, int num, const char* label, float* target, float minV, float maxV, float step, const char* suffix) {
    auto* lbl = CCLabelBMFont::create(fmt::format("{}. {}", num, label).c_str(), "chatFont.fnt");
    lbl->setScale(0.65f);
    lbl->setAnchorPoint({ 0.0f, 0.5f });
    lbl->setPosition({ 14.0f, y });
    container->addChild(lbl);

    std::string suf = suffix;
    auto* valLbl = CCLabelBMFont::create(fmt::format("{:.2f}{}", *target, suf).c_str(), "bigFont.fnt");
    valLbl->setScale(0.32f);
    valLbl->setPosition({ 342.0f, y });
    container->addChild(valLbl);

    auto* menu = CCMenu::create();
    menu->setPosition({ 0.0f, y });
    container->addChild(menu);

    auto* minusSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    minusSpr->setScale(0.40f);
    auto* minusBtn = CCMenuItemExt::createSpriteExtra(
        minusSpr,
        [this, target, minV, maxV, step, suf, valLbl](CCObject*) {
            *target = std::clamp(*target - step, minV, maxV);
            valLbl->setString(fmt::format("{:.2f}{}", *target, suf).c_str());
            this->updateEstimateLabel();
        }
    );
    minusBtn->setPosition({ 302.0f, 0.0f });
    menu->addChild(minusBtn);

    auto* plusSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    plusSpr->setFlipX(true);
    plusSpr->setScale(0.40f);
    auto* plusBtn = CCMenuItemExt::createSpriteExtra(
        plusSpr,
        [this, target, minV, maxV, step, suf, valLbl](CCObject*) {
            *target = std::clamp(*target + step, minV, maxV);
            valLbl->setString(fmt::format("{:.2f}{}", *target, suf).c_str());
            this->updateEstimateLabel();
        }
    );
    plusBtn->setPosition({ 382.0f, 0.0f });
    menu->addChild(plusBtn);

    y -= 25.0f;
}

void GeneratorPopup::addNumberInputRow(CCNode* container, float& y, int num, const char* label, bool isFloat, int* intTarget, float* floatTarget) {
    auto* lbl = CCLabelBMFont::create(fmt::format("{}. {}", num, label).c_str(), "chatFont.fnt");
    lbl->setScale(0.65f);
    lbl->setAnchorPoint({ 0.0f, 0.5f });
    lbl->setPosition({ 14.0f, y });
    container->addChild(lbl);

    auto* input = TextInput::create(95.0f, isFloat ? "0.0" : "0");
    input->setScale(0.65f);
    input->setPosition({ 350.0f, y });
    input->setCommonFilter(isFloat ? CommonFilter::Float : CommonFilter::Uint);
    input->setString(isFloat ? fmt::format("{:.1f}", *floatTarget) : fmt::format("{}", *intTarget));
    input->setCallback([this, isFloat, intTarget, floatTarget](const std::string& str) {
        if (str.empty()) return;
        if (isFloat && floatTarget) {
            if (auto res = numFromString<float>(str)) {
                *floatTarget = std::clamp(res.unwrap(), 1.0f, 600.0f);
            }
        } else if (!isFloat && intTarget) {
            if (auto res = numFromString<int>(str)) {
                *intTarget = std::max(1, res.unwrap());
            }
        }
        updateEstimateLabel();
    });
    container->addChild(input);

    y -= 25.0f;
}

void GeneratorPopup::onGenerate(CCObject*) {
    auto* editorUI = EditorUI::get();
    if (!editorUI) {
        Notification::create("Open the Level Editor first!", NotificationIcon::Error)->show();
        return;
    }

    int placed = LevelGenerator::generateIntoEditor(editorUI, m_cfg);
    Notification::create(
        fmt::format("Generated {} objects cleanly!", placed),
        NotificationIcon::Success
    )->show();
    this->onClose(nullptr);
}

void GeneratorPopup::onApplySongOnly(CCObject*) {
    auto* editor = LevelEditorLayer::get();
    if (!editor) return;
    LevelGenerator::applySongSettings(editor, m_cfg);
    Notification::create("Song settings applied safely!", NotificationIcon::Success)->show();
}

void GeneratorPopup::onAnalyzeCurrentLevel(CCObject*) {
    auto* editor = LevelEditorLayer::get();
    if (!editor || !editor->m_objects) return;
    GameplayAnalyzer::get().analyzeEditorObjects(editor->m_objects);
    const auto& prof = GameplayAnalyzer::get().getProfile();
    m_profileLabel->setString(
        fmt::format("Your Profile: {:.1f} CPS | Sync {:.0f}% | Hold {:.0f}% | Inputs: {}",
            prof.avgCPS, prof.beatSyncAccuracy * 100.0f, prof.holdRatio * 100.0f, prof.totalInputsRecorded).c_str()
    );
    Notification::create("Analyzed level objects & updated profile!", NotificationIcon::Info)->show();
}

void GeneratorPopup::onResetProfile(CCObject*) {
    GameplayAnalyzer::get().resetProfile();
}

// --- Geode Hooks for Editor Button & Gameplay Telemetry ---
namespace {
    int getPlayerModeIndex(PlayerObject* p) {
        if (!p) return 0;
        if (p->m_isShip) return 1;
        if (p->m_isBall) return 2;
        if (p->m_isBird) return 3;
        if (p->m_isDart) return 4;
        if (p->m_isRobot) return 5;
        if (p->m_isSpider) return 6;
        if (p->m_isSwing) return 7;
        return 0;
    }

    float g_elapsedPlayTime = 0.0f;
}

class $modify(ArchitectEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        auto* spr = ButtonSprite::create("AI Gen", "bigFont.fnt", "GJ_button_01.png", 0.75f);
        spr->setScale(0.45f);

        auto* btn = CCMenuItemSpriteExtra::create(
            spr, this, menu_selector(ArchitectEditorUI::onOpenGenerator)
        );
        btn->setID("neural-layout-architect-btn"_spr);

        if (auto* menu = this->getChildByID("editor-buttons-menu")) {
            menu->addChild(btn);
            menu->updateLayout();
        } else {
            auto* fallbackMenu = CCMenu::create();
            fallbackMenu->setPosition({ 45.0f, CCDirector::sharedDirector()->getWinSize().height - 75.0f });
            fallbackMenu->addChild(btn);
            this->addChild(fallbackMenu, 100);
        }

        return true;
    }

    void onOpenGenerator(CCObject*) {
        if (auto* popup = GeneratorPopup::create()) {
            popup->show();
        }
    }
};

class $modify(ArchitectPlayLayer, PlayLayer) {
    void resetLevel() {
        PlayLayer::resetLevel();
        g_elapsedPlayTime = 0.0f;
        GameplayAnalyzer::get().onAttemptStart();
    }

    void update(float dt) {
        PlayLayer::update(dt);
        g_elapsedPlayTime += dt;
        if (m_player1) {
            GameplayAnalyzer::get().onTick(dt, getPlayerModeIndex(m_player1));
        }
    }

    void destroyPlayer(PlayerObject* player, GameObject* obj) {
        if (player && player == m_player1) {
            GameplayAnalyzer::get().onPlayerDeath(getPlayerModeIndex(player));
        }
        PlayLayer::destroyPlayer(player, obj);
    }
};

class $modify(ArchitectPlayerObject, PlayerObject) {
    bool pushButton(PlayerButton btn) {
        bool res = PlayerObject::pushButton(btn);
        if (btn == PlayerButton::Jump && PlayLayer::get() && PlayLayer::get()->m_player1 == this) {
            GameplayAnalyzer::get().onInputDown(
                g_elapsedPlayTime,
                getPlayerModeIndex(this),
                this->getPositionY()
            );
        }
        return res;
    }

    bool releaseButton(PlayerButton btn) {
        bool res = PlayerObject::releaseButton(btn);
        if (btn == PlayerButton::Jump && PlayLayer::get() && PlayLayer::get()->m_player1 == this) {
            GameplayAnalyzer::get().onInputUp(g_elapsedPlayTime);
        }
        return res;
    }
};
