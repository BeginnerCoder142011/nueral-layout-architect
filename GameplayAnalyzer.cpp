#include "GameplayAnalyzer.hpp"
#include <algorithm>
#include <cmath>
#include <fmt/format.h>

using namespace geode::prelude;

bool GameplayAnalyzer::isSolidBlockID(int objID) {
    return (objID >= 1 && objID <= 7) ||
           (objID >= 83 && objID <= 84) ||
           (objID >= 211 && objID <= 215) ||
           (objID >= 467 && objID <= 472);
}

bool GameplayAnalyzer::isHazardID(int objID) {
    return objID == 8 || objID == 9 || objID == 39 ||
           objID == 103 || objID == 144 || objID == 145 ||
           (objID >= 88 && objID <= 98) ||
           (objID >= 675 && objID <= 678);
}

int GameplayAnalyzer::gamemodeFromPortalID(int objID) {
    switch (objID) {
        case 12: return 1;   // Cube
        case 13: return 2;   // Ship
        case 47: return 3;   // Ball
        case 111: return 4;  // UFO
        case 660: return 5;  // Wave
        case 745: return 6;  // Robot
        case 1331: return 7; // Spider
        case 1933: return 8; // Swing
        default: return 0;
    }
}

int GameplayAnalyzer::speedFromPortalID(int objID) {
    switch (objID) {
        case 200: return 0;  // 0.5x
        case 201: return 1;  // 1x
        case 202: return 2;  // 2x
        case 203: return 3;  // 3x
        case 1334: return 4; // 4x
        default: return -1;
    }
}

LevelAnalysisResult GameplayAnalyzer::analyzeEditor(LevelEditorLayer* editor) {
    LevelAnalysisResult result;
    if (!editor || !editor->m_objects) {
        return result;
    }

    int count = 0;
    float minX = 1e9f;
    float maxX = 300.f;
    float maxY = 105.f;
    double sumFloorY = 0.0;
    int floorSamples = 0;

    float latestModeX = -1.f;
    float latestSpeedX = -1.f;

    for (auto* obj : CCArrayExt<GameObject*>(editor->m_objects)) {
        if (!obj) continue;
        count++;

        float x = obj->getPositionX();
        float y = obj->getPositionY();
        int id = obj->m_objectID;

        if (x < minX) minX = x;
        if (x > maxX) maxX = x;
        if (y > maxY) maxY = y;

        if (isSolidBlockID(id) && y >= 75.f && y <= 450.f) {
            sumFloorY += static_cast<double>(y);
            floorSamples++;
        }

        int gm = gamemodeFromPortalID(id);
        if (gm > 0 && x >= latestModeX) {
            latestModeX = x;
            result.detectedGamemode = gm;
        }

        int spd = speedFromPortalID(id);
        if (spd >= 0 && x >= latestSpeedX) {
            latestSpeedX = x;
            result.detectedSpeed = spd;
        }
    }

    result.totalObjects = count;
    if (count > 0) {
        result.startX = std::max(300.f, minX);
        result.endX = std::max(300.f, maxX + 120.f);
        result.peakY = maxY;
        if (floorSamples > 0) {
            float rawAvg = static_cast<float>(sumFloorY / floorSamples);
            result.averageFloorY = std::round(rawAvg / 30.f) * 30.f + 15.f;
            result.averageFloorY = std::clamp(result.averageFloorY, 105.f, 345.f);
        }
        float spanBlocks = std::max(1.f, (maxX - result.startX) / 30.f);
        result.objectDensityPerBlock = static_cast<float>(count) / spanBlocks;
        result.summaryText = fmt::format(
            "{} objs | End X: {:.0f} | Floor Y: {:.0f} | Density: {:.1f}/blk",
            result.totalObjects, result.endX, result.averageFloorY, result.objectDensityPerBlock
        );
    }

    return result;
}
