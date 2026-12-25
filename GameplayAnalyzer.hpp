#pragma once

#include <Geode/Geode.hpp>
#include <string>
#include <vector>

struct LevelAnalysisResult {
    int totalObjects = 0;
    float startX = 300.f;
    float endX = 300.f;
    float averageFloorY = 105.f;
    float peakY = 105.f;
    float objectDensityPerBlock = 0.f;
    int detectedGamemode = 1; // 1=Cube, 2=Ship, 3=Ball, 4=UFO, 5=Wave, 6=Robot, 7=Spider, 8=Swing
    int detectedSpeed = 1;    // 0=0.5x, 1=1x, 2=2x, 3=3x, 4=4x
    std::string summaryText = "Empty canvas detected (starts at X=300).";
};

class GameplayAnalyzer {
public:
    static LevelAnalysisResult analyzeEditor(LevelEditorLayer* editor);
    static bool isSolidBlockID(int objID);
    static bool isHazardID(int objID);
    static int gamemodeFromPortalID(int objID);
    static int speedFromPortalID(int objID);
};
