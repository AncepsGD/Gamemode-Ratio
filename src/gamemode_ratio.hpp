#pragma once

#include <Geode/Geode.hpp>
#include <array>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace gamemode_ratio
{
    inline constexpr int kModeCount = 8;
    inline constexpr int kSpeedCount = 5;
    inline constexpr int kToggleTrigger = 1049;
    inline constexpr int kTargetGroupKey = 51;
    inline constexpr int kActivateGroupKey = 56;
    inline constexpr int kFirstGroupKey = 57;
    inline constexpr int kLastGroupKey = 64;

    inline constexpr std::array<char const *, kModeCount> kModeNames = {
        "Cube", "Ship", "Ball", "UFO", "Wave", "Robot", "Spider", "Swing"};

    inline constexpr std::array<char const *, kModeCount> kModeShortNames = {
        "C", "SH", "B", "U", "W", "R", "SP", "SW"};

    inline constexpr std::array<char const *, kSpeedCount> kSpeedNames = {
        "0.5x", "1x", "2x", "3x", "4x"};

    inline constexpr std::array<float, kSpeedCount> kSpeedMultipliers = {
        0.5f, 1.f, 2.f, 3.f, 4.f};

    inline constexpr std::array<ccColor3B, kModeCount> kModeColors = {
        ccColor3B{74, 255, 89},
        ccColor3B{255, 152, 255},
        ccColor3B{255, 95, 54},
        ccColor3B{255, 156, 0},
        ccColor3B{37, 218, 255},
        ccColor3B{224, 224, 223},
        ccColor3B{79, 10, 255},
        ccColor3B{255, 255, 124}};

    inline constexpr std::array<ccColor3B, kSpeedCount> kSpeedColors = {
        ccColor3B{255, 230, 0},
        ccColor3B{19, 249, 255},
        ccColor3B{63, 251, 31},
        ccColor3B{255, 147, 220},
        ccColor3B{255, 35, 35}};

    inline constexpr ccColor3B kDualColor{255, 198, 0};
    inline constexpr ccColor3B kSoloColor{91, 218, 255};
    inline constexpr ccColor3B kInverseMirrorColor{250, 163, 0};
    inline constexpr ccColor3B kNormalMirrorColor{77, 210, 255};
    inline constexpr ccColor3B kCountColor{170, 170, 170};

    struct Ratio
    {
        bool valid = false;
        char const *failureReason = "unknown error";
        int changes = 0;
        int speedChanges = 0;
        int dualChanges = 0;
        int mirrorChanges = 0;
        std::array<float, kModeCount> percent{};
        std::array<float, kSpeedCount> speedPercent{};
        std::array<int, kModeCount> modeCounts{};
        std::array<int, kSpeedCount> speedCounts{};
        float dualPercent = 0.f;
        float soloPercent = 0.f;
        int dualCount = 0;
        int soloCount = 0;
        std::array<float, 2> mirrorPercent{};
        std::array<int, 2> mirrorCounts{};
    };

    Ratio analyse(std::string const &source);
    std::string describe(Ratio const &ratio);
    std::string condensed(Ratio const &ratio);
    void colorizeLabels(CCNode *node);
}
