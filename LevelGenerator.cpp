#include "LevelGenerator.hpp"
#include <algorithm>
#include <cmath>
#include <fmt/format.h>

using namespace geode::prelude;

std::string LevelGenerator::makeObj(int id, float x, float y, float rot, float scale, bool flipY) {
    std::string out = fmt::format("1,{},2,{:.2f},3,{:.2f}", id, x, y);
    if (std::abs(rot) > 0.01f) {
        out += fmt::format(",6,{:.1f}", rot);
    }
    if (flipY) {
        out += ",5,1";
    }
    if (std::abs(scale - 1.f) > 0.01f) {
        out += fmt::format(",32,{:.2f}", scale);
    }
    out += ";";
    return out;
}

float LevelGenerator::speedUnitsPerSecond(int speedIdx) {
    switch (speedIdx) {
        case 0: return 251.16f; // 0.5x
        case 2: return 387.42f; // 2x
        case 3: return 468.00f; // 3x
        case 4: return 576.00f; // 4x
        case 1:
        default: return 311.58f; // 1x
    }
}

int LevelGenerator::portalIDForGamemode(int gm) {
    switch (gm) {
        case 2: return 13;   // Ship
        case 3: return 47;   // Ball
        case 4: return 111;  // UFO
        case 5: return 660;  // Wave
        case 6: return 745;  // Robot
        case 7: return 1331; // Spider
        case 8: return 1933; // Swing
        case 1:
        default: return 12;  // Cube
    }
}

int LevelGenerator::portalIDForSpeed(int spd) {
    switch (spd) {
        case 0: return 200;
        case 2: return 202;
        case 3: return 203;
        case 4: return 1334;
        case 1:
        default: return 201;
    }
}

int LevelGenerator::pickNextGamemode(const GeneratorConfig& cfg, int currentGm, std::mt19937& rng) {
    if (cfg.primaryGamemode >= 1 && cfg.primaryGamemode <= 8) {
        return cfg.primaryGamemode;
    }

    std::vector<int> pool;
    if (cfg.allowCube) pool.push_back(1);
    if (cfg.allowShip) pool.push_back(2);
    if (cfg.allowBall) pool.push_back(3);
    if (cfg.allowUFO) pool.push_back(4);
    if (cfg.allowWave) pool.push_back(5);
    if (cfg.allowRobot) pool.push_back(6);
    if (cfg.allowSpider) pool.push_back(7);
    if (cfg.allowSwing) pool.push_back(8);

    if (pool.empty()) return 1;
    if (pool.size() == 1) return pool[0];

    std::uniform_int_distribution<size_t> dist(0, pool.size() - 1);
    int chosen = pool[dist(rng)];
    if (chosen == currentGm && pool.size() > 1) {
        chosen = pool[(dist(rng) + 1) % pool.size()];
    }
    return chosen;
}

bool LevelGenerator::isJumpReachable(float dx, float dy, int gamemode, int speedIdx, bool isMini) {
    float spdFactor = 1.f + (speedIdx - 1) * 0.18f;
    float maxJumpY = isMini ? 52.f : 68.f;
    float maxGapX = (isMini ? 115.f : 145.f) * std::max(0.75f, spdFactor);

    // Free-flight / vertical modes have higher vertical reach
    if (gamemode == 2 || gamemode == 4 || gamemode == 5 || gamemode == 8) {
        return dx <= maxGapX * 1.4f && std::abs(dy) <= 150.f;
    }
    if (gamemode == 7) { // Spider teleports vertically
        return dx <= maxGapX * 1.2f && std::abs(dy) <= 180.f;
    }
    if (gamemode == 3) { // Ball flips gravity across gap
        return dx <= maxGapX * 1.15f && std::abs(dy) <= 135.f;
    }

    // Cube & Robot ground jump physics check
    if (dy > maxJumpY) return false;
    if (dx > maxGapX && dy >= 0.f) return false;
    return true;
}

void LevelGenerator::applySongSettings(LevelEditorLayer* editor, const GeneratorConfig& cfg) {
    if (!editor || !editor->m_level) return;

    if (cfg.useCustomSong && cfg.customSongID > 0) {
        editor->m_level->m_songID = cfg.customSongID;
    } else {
        int safeSong = std::clamp(cfg.officialSongID, 0, 21);
        editor->m_level->m_songID = 0;
        editor->m_level->m_audioTrack = safeSong;
    }
}

int LevelGenerator::generateIntoEditor(EditorUI* editorUI, const GeneratorConfig& cfg) {
    if (!editorUI || !editorUI->m_editorLayer) return 0;
    auto* editor = editorUI->m_editorLayer;

    applySongSettings(editor, cfg);
    LevelAnalysisResult analysis = GameplayAnalyzer::analyzeEditor(editor);

    std::random_device rd;
    std::mt19937 rng(rd());
    std::uniform_int_distribution<int> pct(0, 99);

    int currentSpeed = std::clamp(cfg.startSpeed, 0, 4);
    int currentGm = (cfg.primaryGamemode >= 1 && cfg.primaryGamemode <= 8)
        ? cfg.primaryGamemode
        : (analysis.totalObjects > 0 ? analysis.detectedGamemode : 1);

    float startX = (cfg.continueFromEnd && analysis.totalObjects > 0) ? analysis.endX : 300.f;
    float baseFloorY = (cfg.continueFromEnd && analysis.totalObjects > 0) ? analysis.averageFloorY : 105.f;
    float curX = std::round(startX / 30.f) * 30.f;
    float curY = baseFloorY;

    float targetDuration = static_cast<float>(std::clamp(cfg.lengthSeconds, 10, 240));
    float totalWidth = targetDuration * speedUnitsPerSecond(currentSpeed);
    float endX = curX + totalWidth;

    float beatWidth = (60.f / std::max(60, cfg.bpm)) * speedUnitsPerSecond(currentSpeed);
    if (beatWidth < 60.f) beatWidth = 60.f;

    std::vector<std::string> objects;
    objects.reserve(2500);

    // Initial portals
    objects.push_back(makeObj(portalIDForGamemode(currentGm), curX, curY + 45.f));
    objects.push_back(makeObj(portalIDForSpeed(currentSpeed), curX + 30.f, curY + 45.f));

    // Fair lead-in runway
    int leadBlocks = cfg.fairLeadIn ? 8 : 3;
    for (int i = 0; i < leadBlocks; ++i) {
        objects.push_back(makeObj(1, curX + i * 30.f, curY));
        if (cfg.bordersEnabled && cfg.decoTheme > 0) {
            objects.push_back(makeObj(83, curX + i * 30.f, curY - 30.f));
        }
    }
    curX += leadBlocks * 30.f;

    bool isMini = false;
    bool isDual = false;
    bool isFlipped = false;
    int coinsPlaced = 0;
    int targetCoins = std::clamp(cfg.coinCount, 0, 3);
    int stepIndex = 0;

    float diffScale = std::clamp(cfg.difficulty / 11.f, 0.1f, 1.0f);

    while (curX < endX) {
        stepIndex++;
        float progress = (curX - startX) / std::max(1.f, totalWidth);

        // Beat-sync step sizing
        float stepBlocks = cfg.beatSync
            ? std::max(2.f, std::round(beatWidth / 30.f))
            : static_cast<float>(3 + (pct(rng) % 4));
        float stepX = stepBlocks * 30.f;

        // Gamemode transitions every ~12 steps
        if (stepIndex % 12 == 0 && cfg.primaryGamemode == 0 && pct(rng) < cfg.gamemodeSwitchRate) {
            currentGm = pickNextGamemode(cfg, currentGm, rng);
            objects.push_back(makeObj(portalIDForGamemode(currentGm), curX, curY + 60.f));
        }

        // Speed transitions every ~16 steps
        if (stepIndex % 16 == 0 && pct(rng) < cfg.speedChangeFreq) {
            currentSpeed = pct(rng) % 5;
            objects.push_back(makeObj(portalIDForSpeed(currentSpeed), curX + 15.f, curY + 60.f));
            beatWidth = (60.f / std::max(60, cfg.bpm)) * speedUnitsPerSecond(currentSpeed);
        }

        // Size & Dual portals
        if (stepIndex % 14 == 0 && pct(rng) < cfg.miniFreq) {
            isMini = !isMini;
            objects.push_back(makeObj(isMini ? 101 : 99, curX, curY + 75.f));
        }
        if (stepIndex % 20 == 0 && pct(rng) < cfg.dualFreq) {
            isDual = !isDual;
            objects.push_back(makeObj(isDual ? 286 : 287, curX, curY + 90.f));
        }

        // Vertical step calculation with physics verification
        float maxDeltaY = 30.f * (1 + (cfg.verticality / 35));
        float rawDy = ((pct(rng) % 3) - 1) * 30.f;
        if (std::abs(rawDy) > maxDeltaY) rawDy = 0.f;

        float nextY = std::clamp(curY + rawDy, 75.f, 435.f);
        float gapX = (pct(rng) < static_cast<int>(35 + diffScale * 40)) ? 60.f : 0.f;

        if (cfg.verifyPhysics && !isJumpReachable(gapX + 30.f, nextY - curY, currentGm, currentSpeed, isMini)) {
            nextY = curY;
            gapX = 30.f;
        }

        // Build section based on gamemode
        if (currentGm == 2 || currentGm == 4 || currentGm == 5 || currentGm == 8) {
            // Corridor / aerial modes (Ship, UFO, Wave, Swing)
            float floorY = std::clamp(nextY - 30.f, 45.f, 255.f);
            float ceilingGap = isMini ? 150.f : 180.f;
            if (currentGm == 5) ceilingGap += 30.f; // Extra wave breathing room
            float ceilY = floorY + ceilingGap;

            int cols = static_cast<int>(stepX / 30.f);
            for (int c = 0; c < cols; ++c) {
                float bx = curX + c * 30.f;
                objects.push_back(makeObj(1, bx, floorY));
                objects.push_back(makeObj(1, bx, ceilY));

                if (cfg.bordersEnabled && cfg.decoTheme > 0) {
                    objects.push_back(makeObj(83, bx, floorY - 30.f));
                    objects.push_back(makeObj(83, bx, ceilY + 30.f, 0.f, 1.f, true));
                }

                // Interior structures / saws
                if (c == cols / 2 && pct(rng) < static_cast<int>(cfg.sawDensity * diffScale)) {
                    float midY = floorY + ceilingGap * 0.5f;
                    objects.push_back(makeObj(88, bx, midY, 0.f, 0.85f));
                } else if (c == cols / 2 && pct(rng) < static_cast<int>(cfg.spikeDensity * diffScale * 0.7f)) {
                    bool onCeil = (pct(rng) % 2 == 0);
                    objects.push_back(makeObj(8, bx, onCeil ? (ceilY - 30.f) : (floorY + 30.f), onCeil ? 180.f : 0.f));
                }
            }
            curY = floorY + 30.f;
        } else {
            // Platforming modes (Cube, Ball, Robot, Spider)
            float platStart = curX + gapX;
            float platWidth = std::max(60.f, stepX - gapX);
            int cols = static_cast<int>(platWidth / 30.f);

            // Place jump pad or orb across gap if needed
            if (gapX >= 60.f) {
                if (pct(rng) < cfg.orbDensity) {
                    int orbID = 36; // Yellow orb
                    if (cfg.useGravityOrbs && pct(rng) < 35) orbID = 84; // Blue orb
                    else if (cfg.useBasicOrbs && pct(rng) < 40) orbID = 141; // Pink orb
                    else if (cfg.useSpecialOrbs && pct(rng) < 25) orbID = 1333; // Red orb
                    objects.push_back(makeObj(orbID, curX + gapX * 0.5f, std::max(curY, nextY) + 30.f));
                } else if (pct(rng) < cfg.padDensity) {
                    objects.push_back(makeObj(35, curX - 15.f, curY + 15.f)); // Yellow pad
                }
            }

            for (int c = 0; c < cols; ++c) {
                float bx = platStart + c * 30.f;
                int blockID = (cfg.decoTheme == 2) ? 211 : ((cfg.decoTheme == 3) ? 467 : 1);
                objects.push_back(makeObj(blockID, bx, nextY));

                // Slope / ramp on leading edge
                if (c == 0 && nextY > curY && pct(rng) < cfg.slopeFreq) {
                    objects.push_back(makeObj(318, bx - 30.f, nextY));
                }

                // Decoration detail inside/under blocks
                if (cfg.decoTheme > 0 && pct(rng) < cfg.blockDecoDensity) {
                    int decoID = (cfg.decoTheme == 1) ? 915 : ((cfg.decoTheme == 4) ? 503 : 214);
                    objects.push_back(makeObj(decoID, bx, nextY));
                }

                // Ceiling track for Ball & Spider modes
                if (currentGm == 3 || currentGm == 7) {
                    float roofY = nextY + 150.f;
                    objects.push_back(makeObj(blockID, bx, roofY));
                    if (c == cols / 2 && pct(rng) < cfg.gravityFlipFreq) {
                        objects.push_back(makeObj(11, bx, nextY + 75.f)); // Gravity portal
                        isFlipped = !isFlipped;
                    }
                }

                // Ground spikes on safe middle tiles
                if (c > 0 && c < cols - 1 && pct(rng) < static_cast<int>(cfg.spikeDensity * diffScale * 0.55f)) {
                    objects.push_back(makeObj(8, bx, nextY + 30.f));
                }
            }

            // Air / background decoration
            if (cfg.decoTheme > 0 && pct(rng) < cfg.airDecoDensity) {
                int airID = (cfg.decoTheme == 1) ? 1054 : ((cfg.decoTheme == 5) ? 1888 : 505);
                objects.push_back(makeObj(airID, platStart + platWidth * 0.5f, nextY + 105.f, 0.f, 1.2f));
            }

            // User Coins placement at 25%, 55%, 85% progress
            if (coinsPlaced < targetCoins) {
                float coinThreshold = (coinsPlaced + 1) * (0.85f / std::max(1, targetCoins));
                if (progress >= coinThreshold) {
                    objects.push_back(makeObj(1329, platStart + platWidth * 0.5f, nextY + 75.f));
                    coinsPlaced++;
                }
            }

            curY = nextY;
        }

        // Optional color pulse / camera triggers
        if (cfg.pulseTriggers && stepIndex % 16 == 0) {
            objects.push_back(makeObj(1006, curX, 30.f)); // Pulse trigger
        }
        if (cfg.cameraTriggers && stepIndex % 24 == 0) {
            objects.push_back(makeObj(1913, curX, 60.f)); // Zoom trigger
        }

        curX += stepX;
    }

    // Spawn objects in safe 250-object chunks
    int totalCreated = 0;
    std::string chunk;
    int inChunk = 0;

    for (const auto& objStr : objects) {
        chunk += objStr;
        inChunk++;
        totalCreated++;

        if (inChunk >= 250) {
            editor->createObjectsFromString(chunk, false, false);
            chunk.clear();
            inChunk = 0;
        }
    }
    if (!chunk.empty()) {
        editor->createObjectsFromString(chunk, false, false);
    }

    editorUI->updateButtons();
    return totalCreated;
}
