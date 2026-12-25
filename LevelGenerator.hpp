#pragma once
#include <Geode/Geode.hpp>
#include <string>
#include <vector>

struct GeneratorConfig {
    // 1-5: Ultra-Specific Length Controls
    int lengthMode = 0;             // 0=Seconds, 1=Blocks, 2=Beats, 3=GD Tier
    float targetSeconds = 45.0f;    // 3.0s to 600.0s (0.1s precision)
    int targetBlocks = 480;         // 60 to 25000 blocks
    int targetBeats = 96;           // 8 to 1024 beats
    int gdLengthTier = 2;           // 0=Tiny, 1=Short, 2=Medium, 3=Long, 4=XL, 5=Marathon

    // 6-10: Ultra-Specific Difficulty Controls
    int difficultyTier = 4;         // 0=Auto..10=Extreme Demon
    float exactDifficulty = 5.5f;   // 0.0 to 10.0 fine decimal difficulty
    bool useGameplayAnalysis = true;// Adapt to your recorded GameplayAnalyzer profile
    int maxConsecutiveSpikes = 2;   // 1 to 4 (physics clamped so never impossible)
    float hitboxForgiveness = 0.85f;// 0.50 (loose) to 1.00 (tight)

    // 11-13: Object Count & Density Controls
    int maxObjectCount = 6000;      // 50 to 80000 hard object cap
    float objectDensity = 1.0f;     // 0.25x to 2.50x
    bool enforceStrictObjCap = true;

    // 14-20: Song Changer & Audio Sync
    bool useCustomSong = false;
    int officialSongID = 0;         // 0..22
    int customSongID = 100000;      // Newgrounds ID
    float songStartOffset = 0.0f;   // 0.0s to 180.0s
    float songBPM = 130.0f;         // 60 to 260 BPM
    int beatSubdivision = 2;        // 1=1/1, 2=1/2, 3=1/3, 4=1/4 beat snap
    bool syncPortalsToBeats = true;

    // 21-28: Gamemode Weights (0 to 100)
    int weightCube = 100;
    int weightShip = 75;
    int weightBall = 70;
    int weightUFO = 65;
    int weightWave = 70;
    int weightRobot = 60;
    int weightSpider = 60;
    int weightSwing = 55;

    // 29-34: Mechanics & Speed
    bool allowDualMode = false;
    int dualFrequency = 20;         // 0 to 100%
    int miniPortalFreq = 25;        // 0 to 100%
    bool allowMirrorPortals = false;
    int speedCurve = 1;             // 0=Constant, 1=Escalating, 2=Drop-Synced, 3=Dynamic
    int baseSpeed = 1;              // 0=0.5x, 1=1x, 2=2x, 3=3x, 4=4x

    // 35-38: Gameplay Polish & Sightreadability
    bool allowAllOrbs = true;       // Includes Green, Black, Dash orbs
    int orbFrequency = 45;          // 0 to 100%
    int padFrequency = 30;          // 0 to 100%
    float sightreadBeats = 2.0f;    // 0.5 to 4.0 beats safe buffer before transitions
    int gravityPortalFreq = 25;     // 0 to 100%
    float verticalVariance = 0.6f;  // 0.1 (flat) to 1.0 (vertical climbs)

    // 39-42: Decoration, Triggers, Coins & Generation
    int decoStyle = 1;              // 0=Layout Only, 1=Modern Clean, 2=Neon Cyber, 3=Tech Core, 4=Minimalist
    int colorTheme = 0;             // 0=Auto Mood, 1=Synthwave, 2=Monochrome, 3=Solar, 4=Abyssal, 5=Pastel
    bool autoColorTriggers = true;
    int userCoinCount = 3;          // 0 to 3 verified coins
    bool clearExistingFirst = false;
    int randomSeed = 0;             // 0 = random
};

class LevelGenerator {
public:
    static int estimateObjectCount(const GeneratorConfig& cfg);
    static float computeTotalUnitsX(const GeneratorConfig& cfg);
    static void applySongSettings(LevelEditorLayer* editor, const GeneratorConfig& cfg);
    static int generateIntoEditor(EditorUI* editorUI, const GeneratorConfig& cfg);
};
