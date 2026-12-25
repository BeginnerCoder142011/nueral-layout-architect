#pragma once

#include <Geode/Geode.hpp>
#include "GameplayAnalyzer.hpp"
#include <random>
#include <string>
#include <vector>

struct GeneratorConfig {
    // 1-4: Core & Pacing
    int lengthSeconds = 45;
    int difficulty = 4;          // 1=Auto .. 11=Extreme Demon
    int startSpeed = 1;          // 0=0.5x, 1=1x, 2=2x, 3=3x, 4=4x
    int speedChangeFreq = 35;    // 0-100%

    // 5-18: Gamemodes & Portals
    int primaryGamemode = 0;     // 0=Mixed, 1=Cube .. 8=Swing
    bool allowCube = true;
    bool allowShip = true;
    bool allowBall = true;
    bool allowUFO = true;
    bool allowWave = true;
    bool allowRobot = true;
    bool allowSpider = true;
    bool allowSwing = true;
    int gamemodeSwitchRate = 45; // 0-100%
    int dualFreq = 15;           // 0-100%
    int miniFreq = 25;           // 0-100%
    int mirrorFreq = 10;         // 0-100%
    int gravityFlipFreq = 35;    // 0-100%

    // 19-23: Orbs & Pads
    int orbDensity = 45;         // 0-100%
    bool useBasicOrbs = true;    // Yellow & Pink
    bool useGravityOrbs = true;  // Blue & Green
    bool useSpecialOrbs = true;  // Red, Black, Dash
    int padDensity = 30;         // 0-100%

    // 24-32: Hazards, Physics & Coins
    int spikeDensity = 50;       // 0-100%
    int sawDensity = 35;         // 0-100%
    int slopeFreq = 30;          // 0-100%
    int movingPlatFreq = 25;     // 0-100%
    int verticality = 55;        // 0-100%
    bool fairLeadIn = true;
    bool verifyPhysics = true;
    bool continueFromEnd = true;
    int coinCount = 3;           // 0-3

    // 33-38: Decoration & Triggers
    int decoTheme = 1;           // 0=Layout, 1=Neon, 2=Modern, 3=Tech, 4=Sunset, 5=Core
    int blockDecoDensity = 60;   // 0-100%
    int airDecoDensity = 45;     // 0-100%
    bool bordersEnabled = true;
    bool pulseTriggers = true;
    bool cameraTriggers = false;

    // 39-42: Audio & Sync
    int bpm = 128;               // 60-240
    bool beatSync = true;
    bool useCustomSong = false;
    int officialSongID = 0;      // 0-21
    int customSongID = 0;        // Newgrounds ID
};

class LevelGenerator {
public:
    static int generateIntoEditor(EditorUI* editorUI, const GeneratorConfig& cfg);
    static void applySongSettings(LevelEditorLayer* editor, const GeneratorConfig& cfg);

private:
    static std::string makeObj(int id, float x, float y, float rot = 0.f, float scale = 1.f, bool flipY = false);
    static float speedUnitsPerSecond(int speedIdx);
    static int portalIDForGamemode(int gm);
    static int portalIDForSpeed(int spd);
    static int pickNextGamemode(const GeneratorConfig& cfg, int currentGm, std::mt19937& rng);
    static bool isJumpReachable(float dx, float dy, int gamemode, int speedIdx, bool isMini);
};
