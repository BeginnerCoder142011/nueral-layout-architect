#pragma once
#include <Geode/Geode.hpp>
#include <array>
#include <vector>

struct PlayerGameplayProfile {
    float avgCPS = 3.2f;
    float peakCPS = 6.5f;
    float holdRatio = 0.25f;          // 0.0 = pure tapper, 1.0 = long holds
    float beatSyncAccuracy = 0.65f;   // 0.0 to 1.0
    float avgJumpHeight = 65.0f;
    int totalInputsRecorded = 0;
    int totalAttemptsAnalyzed = 0;
    // Comfort scores (0.1 to 1.0) for Cube, Ship, Ball, UFO, Wave, Robot, Spider, Swing
    std::array<float, 8> modeComfort = { 0.85f, 0.70f, 0.75f, 0.70f, 0.65f, 0.75f, 0.75f, 0.65f };
};

class GameplayAnalyzer {
public:
    static GameplayAnalyzer& get();

    void onAttemptStart();
    void onInputDown(float levelTime, int modeIndex, float playerY);
    void onInputUp(float levelTime);
    void onPlayerDeath(int modeIndex);
    void onTick(float dt, int modeIndex);

    // Also inspects existing editor objects to learn your building style
    void analyzeEditorObjects(cocos2d::CCArray* objects);

    const PlayerGameplayProfile& getProfile() const { return m_profile; }
    void resetProfile();
    void save();
    void load();

private:
    GameplayAnalyzer() { load(); }

    PlayerGameplayProfile m_profile;
    std::vector<float> m_recentClickTimes;
    float m_lastDownTime = -1.0f;
    float m_sessionTime = 0.0f;
    int m_sessionClicks = 0;
    float m_sessionHoldTime = 0.0f;
    std::array<float, 8> m_modeTimeSurvived = { 0 };
};
