#pragma once
#include <Geode/Geode.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/TextInput.hpp>
#include "LevelGenerator.hpp"

class GeneratorPopup : public geode::Popup {
protected:
    bool init() override;

    GeneratorConfig m_cfg;
    geode::ScrollLayer* m_scrollLayer = nullptr;
    cocos2d::CCLabelBMFont* m_estimateLabel = nullptr;
    cocos2d::CCLabelBMFont* m_profileLabel = nullptr;

    void rebuildScrollContent();
    void updateEstimateLabel();

    void addSectionHeader(cocos2d::CCNode* container, float& y, const char* title);
    void addToggleRow(cocos2d::CCNode* container, float& y, int num, const char* label, bool* target);
    void addCycleRow(cocos2d::CCNode* container, float& y, int num, const char* label, int* target, const std::vector<std::string>& names);
    void addIntStepperRow(cocos2d::CCNode* container, float& y, int num, const char* label, int* target, int minV, int maxV, int step);
    void addFloatStepperRow(cocos2d::CCNode* container, float& y, int num, const char* label, float* target, float minV, float maxV, float step, const char* suffix = "");
    void addNumberInputRow(cocos2d::CCNode* container, float& y, int num, const char* label, bool isFloat, int* intTarget, float* floatTarget);

    void onGenerate(cocos2d::CCObject*);
    void onApplySongOnly(cocos2d::CCObject*);
    void onAnalyzeCurrentLevel(cocos2d::CCObject*);
    void onResetProfile(cocos2d::CCObject*);

public:
    static GeneratorPopup* create();
};
