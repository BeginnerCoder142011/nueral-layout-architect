#include "GameplayAnalyzer.hpp"
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

GameplayAnalyzer& GameplayAnalyzer::get() {
    static GameplayAnalyzer instance;
    return instance;
}

void GameplayAnalyzer::onAttemptStart() {
    m_recentClickTimes.clear();
    m_lastDownTime = -1.0f;
    m_sessionTime = 0.0f;
    m_sessionClicks = 0;
    m_sessionHoldTime = 0.0f;
    m_profile.totalAttemptsAnalyzed++;
}

void GameplayAnalyzer::onInputDown(float levelTime, int modeIndex, float playerY) {
    m_lastDownTime = levelTime;
    m_sessionClicks++;
    m_profile.totalInputsRecorded++;
    m_recentClickTimes.push_back(levelTime);

    // Rolling 1.0-second CPS window
    while (!m_recentClickTimes.empty() && (levelTime - m_recentClickTimes.front()) > 1.0f) {
        m_recentClickTimes.erase(m_recentClickTimes.begin());
    }
    float instantCPS = static_cast<float>(m_recentClickTimes.size());
    if (instantCPS > m_profile.peakCPS) {
        m_profile.peakCPS = std::min(instantCPS, 20.0f);
    }

    // Measure 120-BPM quarter-beat alignment heuristic
    float beatPhase = std::fmod(levelTime * 2.0f, 1.0f);
    float distFromBeat = std::min(beatPhase, 1.0f - beatPhase);
    float syncScore = std::clamp(1.0f - (distFromBeat * 2.5f), 0.0f, 1.0f);
    m_profile.beatSyncAccuracy = m_profile.beatSyncAccuracy * 0.96f + syncScore * 0.04f;

    if (modeIndex >= 0 && modeIndex < 8) {
        m_profile.modeComfort[modeIndex] = std::min(1.0f, m_profile.modeComfort[modeIndex] + 0.003f);
    }
}

void GameplayAnalyzer::onInputUp(float levelTime) {
    if (m_lastDownTime >= 0.0f && levelTime >= m_lastDownTime) {
        float hold = std::min(levelTime - m_lastDownTime, 3.0f);
        m_sessionHoldTime += hold;
        if (m_sessionTime > 0.2f) {
            float ratio = std::clamp(m_sessionHoldTime / m_sessionTime, 0.0f, 1.0f);
            m_profile.holdRatio = m_profile.holdRatio * 0.92f + ratio * 0.08f;
        }
    }
    m_lastDownTime = -1.0f;
}

void GameplayAnalyzer::onPlayerDeath(int modeIndex) {
    if (modeIndex >= 0 && modeIndex < 8) {
        float penalty = (m_modeTimeSurvived[modeIndex] < 2.5f) ? 0.035f : 0.01f;
        m_profile.modeComfort[modeIndex] = std::max(0.15f, m_profile.modeComfort[modeIndex] - penalty);
        m_modeTimeSurvived[modeIndex] = 0.0f;
    }
    save();
}

void GameplayAnalyzer::onTick(float dt, int modeIndex) {
    if (dt <= 0.0f || dt > 0.25f) return;
    m_sessionTime += dt;
    if (modeIndex >= 0 && modeIndex < 8) {
        m_modeTimeSurvived[modeIndex] += dt;
    }
    if (m_sessionTime > 1.0f) {
        float liveAvg = static_cast<float>(m_sessionClicks) / m_sessionTime;
        m_profile.avgCPS = std::clamp(m_profile.avgCPS * 0.98f + liveAvg * 0.02f, 0.8f, 16.0f);
    }
}

void GameplayAnalyzer::analyzeEditorObjects(CCArray* objects) {
    if (!objects) return;
    int portalCount = 0;
    int orbCount = 0;
    for (auto* obj : CCArrayExt<GameObject*>(objects)) {
        if (!obj) continue;
        int id = obj->m_objectID;
        if (id == 12 || id == 13 || id == 47 || id == 111 || id == 660 || id == 745 || id == 1331 || id == 1933) {
            portalCount++;
        } else if (id == 36 || id == 84 || id == 141 || id == 1022 || id == 1330 || id == 1333 || id == 1704 || id == 1751) {
            orbCount++;
        }
    }
    if (orbCount > 5) {
        m_profile.avgCPS = std::clamp(m_profile.avgCPS + 0.15f, 1.0f, 15.0f);
    }
    save();
}

void GameplayAnalyzer::resetProfile() {
    m_profile = PlayerGameplayProfile{};
    save();
}

void GameplayAnalyzer::save() {
    auto* mod = Mod::get();
    mod->setSavedValue("ga_avg_cps", m_profile.avgCPS);
    mod->setSavedValue("ga_peak_cps", m_profile.peakCPS);
    mod->setSavedValue("ga_hold_ratio", m_profile.holdRatio);
    mod->setSavedValue("ga_beat_sync", m_profile.beatSyncAccuracy);
    mod->setSavedValue("ga_inputs", m_profile.totalInputsRecorded);
    mod->setSavedValue("ga_attempts", m_profile.totalAttemptsAnalyzed);
    for (int i = 0; i < 8; i++) {
        mod->setSavedValue(fmt::format("ga_mode_{}", i), m_profile.modeComfort[i]);
    }
}

void GameplayAnalyzer::load() {
    auto* mod = Mod::get();
    m_profile.avgCPS = mod->getSavedValue<float>("ga_avg_cps", 3.2f);
    m_profile.peakCPS = mod->getSavedValue<float>("ga_peak_cps", 6.5f);
    m_profile.holdRatio = mod->getSavedValue<float>("ga_hold_ratio", 0.25f);
    m_profile.beatSyncAccuracy = mod->getSavedValue<float>("ga_beat_sync", 0.65f);
    m_profile.totalInputsRecorded = mod->getSavedValue<int>("ga_inputs", 0);
    m_profile.totalAttemptsAnalyzed = mod->getSavedValue<int>("ga_attempts", 0);
    for (int i = 0; i < 8; i++) {
        m_profile.modeComfort[i] = mod->getSavedValue<float>(fmt::format("ga_mode_{}", i), 0.75f);
    }
}
