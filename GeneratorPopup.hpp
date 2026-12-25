#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/TextInput.hpp>
#include "LevelGenerator.hpp"
#include <string>
#include <vector>

class GeneratorPopup : public FLAlertLayer {
protected:
    EditorUI* m_editorUI = nullptr;
    GeneratorConfig m_config;
    geode::ScrollLayer* m_scrollLayer = nullptr;
    cocos2d::CCLabelBMFont* m_statusLabel = nullptr;
    geode::TextInput* m_songInput = nullptr;

    bool init(EditorUI* editorUI);
    void buildOptionsList();
    void addSectionHeader(cocos2d::CCNode* parent, float& y, const char* title);
    void addToggleRow(cocos2d::CCNode* parent, float& y, int optionId, const char* label, bool initialValue);
    void addStepperRow(cocos2d::CCNode* parent, float& y, int optionId, const char* label, const std::string& valueText);
    void refreshUI();

    void onToggleOption(cocos2d::CCObject* sender);
    void onStepDown(cocos2d::CCObject* sender);
    void onStepUp(cocos2d::CCObject* sender);
    void onAnalyzeClicked(cocos2d::CCObject*);
    void onGenerateClicked(cocos2d::CCObject*);
    void onClose(cocos2d::CCObject*);
    void keyBackClicked() override;

public:
    static GeneratorPopup* create(EditorUI* editorUI);
};
