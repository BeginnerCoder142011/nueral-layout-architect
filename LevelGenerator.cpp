#include "LevelGenerator.hpp"
#include "GameplayAnalyzer.hpp"
#include <algorithm>
#include <cmath>
#include <random>
#include <sstream>

using namespace geode::prelude;

namespace {
    // GD exact horizontal speeds in units/sec (1 block = 30 units)
    constexpr float kSpeedUnitsPerSec[5] = { 251.16f, 311.58f, 387.42f, 468.00f, 576.00f };
    constexpr int kSpeedPortalIDs[5] = { 200, 201, 202, 203, 1334 };
    // Cube, Ship, Ball, UFO, Wave, Robot, Spider, Swing
    constexpr int kModePortalIDs[8] = { 12, 13, 47, 111, 660, 745, 1331, 1933 };

    struct ObjEmitter {
        std::vector<std::string> chunks;
        std::string current;
        int currentCount = 0;
        int totalObjects = 0;
        int hardCap = 6000;
        bool enforceCap = true;

        void add(int id, float x, float y, float rot = 0.0f, float scale = 1.0f, int colorChannel = 0) {
            if (enforceCap && totalObjects >= hardCap) return;
            current += fmt::format("1,{},2,{:.1f},3,{:.1f}", id, x, y);
            if (std::abs(rot) > 0.01f) current += fmt::format(",6,{:.1f}", rot);
            if (std::abs(scale - 1.0f) > 0.01f) current += fmt::format(",32,{:.2f}", scale);
            if (colorChannel > 0) current += fmt::format(",21,{}", colorChannel);
            current += ";";
            currentCount++;
            totalObjects++;
            if (currentCount >= 1400) {
                chunks.push_back(std::move(current));
                current.clear();
                currentCount = 0;
            }
        }

        void addColorTrigger(float x, float y, int targetCol, int r, int g, int b, float fadeTime) {
            if (enforceCap && totalObjects >= hardCap) return;
            current += fmt::format("1,899,2,{:.1f},3,{:.1f},7,{},8,{},9,{},10,{:.2f},23,{};",
                x, y, r, g, b, fadeTime, targetCol);
            currentCount++;
            totalObjects++;
            if (currentCount >= 1400) {
                chunks.push_back(std::move(current));
                current.clear();
                currentCount = 0;
            }
        }

        void flush() {
            if (!current.empty()) {
                chunks.push_back(std::move(current));
                current.clear();
                currentCount = 0;
            }
        }
    };

    void getThemeColors(int theme, int section, int& bgR, int& bgG, int& bgB, int& objR, int& objG, int& objB) {
        int idx = (theme == 0) ? (section % 5) + 1 : theme;
        switch (idx) {
            case 1: // Synthwave
                bgR = 26; bgG = 12; bgB = 54; objR = 0; objG = 240; objB = 255; break;
            case 2: // Monochrome
                bgR = 22; bgG = 22; bgB = 26; objR = 245; objG = 245; objB = 250; break;
            case 3: // Solar
                bgR = 52; bgG = 20; bgB = 12; objR = 255; objG = 185; objB = 40; break;
            case 4: // Abyssal
                bgR = 10; bgG = 28; bgB = 42; objR = 60; objG = 255; objB = 175; break;
            default: // Pastel
                bgR = 45; bgG = 35; bgB = 62; objR = 255; objG = 150; objB = 210; break;
        }
    }
}

float LevelGenerator::computeTotalUnitsX(const GeneratorConfig& cfg) {
    int spd = std::clamp(cfg.baseSpeed, 0, 4);
    float unitsPerSec = kSpeedUnitsPerSec[spd];
    float sec = cfg.targetSeconds;

    if (cfg.lengthMode == 1) {
        return std::clamp(cfg.targetBlocks, 30, 30000) * 30.0f;
    } else if (cfg.lengthMode == 2) {
        float bpm = std::clamp(cfg.songBPM, 60.0f, 260.0f);
        sec = (static_cast<float>(cfg.targetBeats) / bpm) * 60.0f;
    } else if (cfg.lengthMode == 3) {
        constexpr float tierSecs[6] = { 8.0f, 20.0f, 45.0f, 85.0f, 140.0f, 300.0f };
        sec = tierSecs[std::clamp(cfg.gdLengthTier, 0, 5)];
    }
    return std::clamp(sec, 3.0f, 600.0f) * unitsPerSec;
}

int LevelGenerator::estimateObjectCount(const GeneratorConfig& cfg) {
    float totalBlocks = computeTotalUnitsX(cfg) / 30.0f;
    float basePerBlock = (cfg.decoStyle == 0) ? 1.4f : (2.2f + cfg.decoStyle * 0.65f);
    int est = static_cast<int>(totalBlocks * basePerBlock * cfg.objectDensity);
    if (cfg.enforceStrictObjCap) {
        est = std::min(est, cfg.maxObjectCount);
    }
    return std::max(est, 15);
}

void LevelGenerator::applySongSettings(LevelEditorLayer* editor, const GeneratorConfig& cfg) {
    if (!editor || !editor->m_levelSettings) return;
    auto* settings = editor->m_levelSettings;
    if (cfg.useCustomSong && cfg.customSongID > 0) {
        settings->m_customSongID = cfg.customSongID;
        if (editor->m_level) editor->m_level->m_songID = cfg.customSongID;
    } else {
        int safeSong = std::clamp(cfg.officialSongID, 0, 22);
        settings->m_customSongID = 0;
        settings->m_songID = safeSong;
        if (editor->m_level) editor->m_level->m_songID = safeSong;
    }
}

int LevelGenerator::generateIntoEditor(EditorUI* editorUI, const GeneratorConfig& cfg) {
    if (!editorUI) return 0;
    auto* editor = LevelEditorLayer::get();
    if (!editor) return 0;

    if (cfg.clearExistingFirst && editor->m_objects && editor->m_objects->count() > 0) {
        editor->removeAllObjects();
    }

    applySongSettings(editor, cfg);

    uint32_t seed = (cfg.randomSeed != 0) ? static_cast<uint32_t>(cfg.randomSeed) : std::random_device{}();
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> dist01(0.0f, 1.0f);

    const auto& profile = GameplayAnalyzer::get().getProfile();
    float diffFactor = std::clamp(cfg.exactDifficulty / 10.0f, 0.05f, 1.0f);
    if (cfg.useGameplayAnalysis && profile.totalInputsRecorded > 15) {
        float skillScale = std::clamp(profile.avgCPS / 6.0f, 0.55f, 1.25f);
        diffFactor = std::clamp(diffFactor * 0.7f + (skillScale * 0.3f), 0.05f, 1.0f);
    }

    // Build weighted gamemode pool
    int rawWeights[8] = {
        cfg.weightCube, cfg.weightShip, cfg.weightBall, cfg.weightUFO,
        cfg.weightWave, cfg.weightRobot, cfg.weightSpider, cfg.weightSwing
    };
    std::vector<int> modePool;
    for (int m = 0; m < 8; m++) {
        int w = std::max(0, rawWeights[m]);
        if (cfg.useGameplayAnalysis) {
            w = static_cast<int>(w * profile.modeComfort[m]);
        }
        for (int k = 0; k < std::max(1, w / 15); k++) {
            if (rawWeights[m] > 0) modePool.push_back(m);
        }
    }
    if (modePool.empty()) modePool.push_back(0); // Default Cube

    ObjEmitter out;
    out.hardCap = std::clamp(cfg.maxObjectCount, 50, 80000);
    out.enforceCap = cfg.enforceStrictObjCap;

    float totalX = computeTotalUnitsX(cfg);
    int curSpeed = std::clamp(cfg.baseSpeed, 0, 4);
    float bpm = std::clamp(cfg.songBPM, 60.0f, 260.0f);
    float secPerBeat = 60.0f / bpm;
    float unitsPerBeat = kSpeedUnitsPerSec[curSpeed] * secPerBeat;
    float snapStep = std::max(30.0f, unitsPerBeat / static_cast<float>(std::clamp(cfg.beatSubdivision, 1, 4)));

    int curMode = modePool[rng() % modePool.size()];
    float curX = 330.0f; // Safe start runway
    float floorY = 105.0f;
    int sectionIndex = 0;
    int coinsPlaced = 0;
    float coinInterval = (cfg.userCoinCount > 0) ? (totalX / (cfg.userCoinCount + 1)) : 999999.0f;

    // Initial speed & mode portals at start
    out.add(kSpeedPortalIDs[curSpeed], 180.0f, floorY + 45.0f);
    out.add(kModePortalIDs[curMode], 240.0f, floorY + 45.0f);

    if (cfg.autoColorTriggers) {
        int bgR, bgG, bgB, objR, objG, objB;
        getThemeColors(cfg.colorTheme, 0, bgR, bgG, bgB, objR, objG, objB);
        out.addColorTrigger(90.0f, 360.0f, 1000, bgR, bgG, bgB, 0.2f);
        out.addColorTrigger(90.0f, 390.0f, 1, objR, objG, objB, 0.2f);
    }

    float nextSectionX = curX + std::max(600.0f, unitsPerBeat * 16.0f);

    while (curX < totalX) {
        if (out.enforceCap && out.totalObjects >= out.hardCap - 12) break;

        // Section transition with sightread buffer
        if (curX >= nextSectionX) {
            sectionIndex++;
            float sightreadUnits = cfg.sightreadBeats * unitsPerBeat;
            for (float px = curX; px < curX + sightreadUnits; px += 30.0f) {
                out.add(1, px, floorY);
            }
            curX += sightreadUnits * 0.6f;

            if (cfg.speedCurve == 1) {
                curSpeed = std::min(4, cfg.baseSpeed + (sectionIndex / 2));
            } else if (cfg.speedCurve == 2) {
                curSpeed = (sectionIndex % 2 == 1) ? std::min(4, cfg.baseSpeed + 1) : cfg.baseSpeed;
            } else if (cfg.speedCurve == 3) {
                curSpeed = rng() % 5;
            }
            unitsPerBeat = kSpeedUnitsPerSec[curSpeed] * secPerBeat;
            snapStep = std::max(30.0f, unitsPerBeat / static_cast<float>(std::clamp(cfg.beatSubdivision, 1, 4)));

            curMode = modePool[rng() % modePool.size()];
            out.add(kSpeedPortalIDs[curSpeed], curX, floorY + 45.0f);
            out.add(kModePortalIDs[curMode], curX + 45.0f, floorY + 45.0f);

            if (cfg.miniPortalFreq > 0 && (rng() % 100) < cfg.miniPortalFreq) {
                out.add((rng() % 2 == 0) ? 101 : 99, curX + 90.0f, floorY + 45.0f);
            }
            if (cfg.allowDualMode && (rng() % 100) < cfg.dualFrequency) {
                out.add((sectionIndex % 2 == 1) ? 286 : 287, curX + 120.0f, floorY + 45.0f);
            }
            if (cfg.allowMirrorPortals && (rng() % 100) < 25) {
                out.add((sectionIndex % 2 == 1) ? 45 : 46, curX + 150.0f, floorY + 45.0f);
            }
            if (cfg.autoColorTriggers) {
                int bgR, bgG, bgB, objR, objG, objB;
                getThemeColors(cfg.colorTheme, sectionIndex, bgR, bgG, bgB, objR, objG, objB);
                out.addColorTrigger(curX, floorY + 270.0f, 1000, bgR, bgG, bgB, 0.45f);
                out.addColorTrigger(curX, floorY + 300.0f, 1, objR, objG, objB, 0.45f);
            }

            curX += sightreadUnits * 0.5f;
            nextSectionX = curX + std::max(720.0f, unitsPerBeat * 16.0f);
            continue;
        }

        // Physics-safe jump & obstacle spacing
        float speedRatio = kSpeedUnitsPerSec[curSpeed] / kSpeedUnitsPerSec[1];
        float safeStepX = std::max(120.0f, snapStep * (2.2f - diffFactor * 0.9f) * std::sqrt(speedRatio));
        safeStepX = std::round(safeStepX / 30.0f) * 30.0f;

        float deltaY = 0.0f;
        if (dist01(rng) < cfg.verticalVariance) {
            int stepBlocks = (rng() % 3) - 1;
            deltaY = stepBlocks * 30.0f;
        }
        floorY = std::clamp(floorY + deltaY, 75.0f, 345.0f);

        bool isFlightMode = (curMode == 1 || curMode == 3 || curMode == 4 || curMode == 7);

        if (isFlightMode) {
            float corridorHeight = std::lerp(240.0f, 150.0f, diffFactor * cfg.hitboxForgiveness);
            float ceilY = floorY + corridorHeight;
            for (float bx = curX; bx < curX + safeStepX; bx += 30.0f) {
                out.add(1, bx, floorY);
                out.add(1, bx, ceilY);
                if (cfg.decoStyle >= 1 && dist01(rng) < 0.45f * cfg.objectDensity) {
                    out.add(40, bx, floorY - 30.0f, 0.0f, 1.0f, 1);
                    out.add(40, bx, ceilY + 30.0f, 0.0f, 1.0f, 1);
                }
            }
            if (dist01(rng) < 0.35f + diffFactor * 0.4f) {
                out.add(8, curX + safeStepX * 0.5f, (rng() % 2 == 0) ? (floorY + 30.0f) : (ceilY - 30.0f),
                    (rng() % 2 == 0) ? 0.0f : 180.0f);
            }
        } else {
            int pattern = rng() % 4;
            if (pattern == 0) {
                int platBlocks = std::max(4, static_cast<int>(safeStepX / 30.0f));
                for (int b = 0; b < platBlocks; b++) {
                    float bx = curX + b * 30.0f;
                    out.add(1, bx, floorY);
                    if (cfg.decoStyle >= 2) {
                        out.add(211, bx, floorY - 30.0f, 0.0f, 1.0f, 1);
                    }
                }
                int maxSpikes = std::clamp(cfg.maxConsecutiveSpikes, 1, (diffFactor > 0.7f) ? 3 : 2);
                int spikeCount = 1 + (rng() % maxSpikes);
                float spikeStartX = curX + (platBlocks / 2) * 30.0f;
                for (int s = 0; s < spikeCount; s++) {
                    out.add(8, spikeStartX + s * 30.0f, floorY + 30.0f);
                }
            } else if (pattern == 1 && (rng() % 100) < cfg.orbFrequency) {
                out.add(1, curX, floorY);
                out.add(1, curX + 30.0f, floorY);
                int orbID = 36;
                if (cfg.allowAllOrbs) {
                    constexpr int kOrbs[6] = { 36, 84, 141, 1022, 1330, 1704 };
                    orbID = kOrbs[rng() % 6];
                }
                out.add(orbID, curX + safeStepX * 0.55f, floorY + 60.0f);
                out.add(1, curX + safeStepX, floorY + 30.0f);
                out.add(1, curX + safeStepX + 30.0f, floorY + 30.0f);
                floorY += 30.0f;
            } else if (pattern == 2 && (rng() % 100) < cfg.padFrequency) {
                out.add(1, curX, floorY);
                out.add(35, curX, floorY + 22.0f);
                float highY = std::min(360.0f, floorY + 90.0f);
                out.add(1, curX + safeStepX, highY);
                out.add(1, curX + safeStepX + 30.0f, highY);
                floorY = highY;
            } else {
                out.add(1, curX, floorY);
                out.add(1, curX + 30.0f, floorY);
                if ((rng() % 100) < cfg.gravityPortalFreq && curMode != 2 && curMode != 6) {
                    out.add(11, curX + safeStepX * 0.5f, floorY + 60.0f);
                    out.add(1, curX + safeStepX, floorY + 180.0f);
                }
            }
        }

        if (coinsPlaced < cfg.userCoinCount && curX >= (coinsPlaced + 1) * coinInterval) {
            out.add(1329, curX + 30.0f, floorY + 105.0f);
            coinsPlaced++;
        }

        if (cfg.decoStyle >= 1 && dist01(rng) < 0.4f * cfg.objectDensity) {
            float decoY = floorY + ((cfg.decoStyle == 4) ? 195.0f : 165.0f);
            out.add((cfg.decoStyle == 3) ? 1705 : 211, curX, decoY, 0.0f, 1.0f, 1);
            if (cfg.decoStyle >= 2) {
                out.add(1706, curX + 15.0f, decoY + 30.0f, 45.0f, 0.75f, 1);
            }
        }

        curX += safeStepX;
    }

    // Safe flat ending runway + End Trigger (ID 3600 in 2.2)
    for (int i = 0; i < 6; i++) {
        out.add(1, curX + i * 30.0f, floorY);
    }
    out.add(3600, curX + 150.0f, floorY + 45.0f);
    out.flush();

    for (const auto& chunk : out.chunks) {
        if (!chunk.empty()) {
            editor->createObjectsFromString(gd::string(chunk), false, false);
        }
    }

    editor->updateEditorMode();
    editorUI->updateButtons();
    return out.totalObjects;
}
