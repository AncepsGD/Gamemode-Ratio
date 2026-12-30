#include "gamemode_ratio.hpp"

#include <algorithm>
#include <string>
#include <vector>

namespace gamemode_ratio
{
    namespace
    {
        struct StatEntry
        {
            int index;
            float percent;
            int count;
        };

        std::vector<StatEntry> sortedEntries(Ratio const &ratio)
        {
            std::vector<StatEntry> entries;
            for (int i = 0; i < kModeCount; i++)
            {
                if (ratio.percent[i] > 0.05f)
                    entries.push_back({i, ratio.percent[i], ratio.modeCounts[i]});
            }
            std::sort(entries.begin(), entries.end(), [](auto const &a, auto const &b)
                      {
                if (a.percent != b.percent) return a.percent > b.percent;
                return a.index < b.index; });
            return entries;
        }

        std::vector<StatEntry> sortedSpeedEntries(Ratio const &ratio)
        {
            std::vector<StatEntry> entries;
            for (int i = 0; i < kSpeedCount; i++)
            {
                if (ratio.speedPercent[i] > 0.05f)
                    entries.push_back({i, ratio.speedPercent[i], ratio.speedCounts[i]});
            }
            std::sort(entries.begin(), entries.end(), [](auto const &a, auto const &b)
                      {
                if (a.percent != b.percent) return a.percent > b.percent;
                return a.index < b.index; });
            return entries;
        }

        void colorizeLabel(CCLabelBMFont *label)
        {
            auto text = std::string(label->getString());
            auto colorizeRange = [&](size_t start, size_t end, ccColor3B color)
            {
                auto children = label->getChildren();
                for (size_t i = start; i < end && i < children->count(); i++)
                {
                    auto glyph = typeinfo_cast<CCSprite *>(children->objectAtIndex(i));
                    if (glyph)
                        glyph->setColor(color);
                }
            };
            auto colorizeToken = [&](std::string const &token, ccColor3B color)
            {
                size_t searchFrom = 0;
                while (true)
                {
                    auto start = text.find(token, searchFrom);
                    if (start == std::string::npos)
                        break;
                    auto end = start + token.size();
                    bool validStart = start == 0 || text[start - 1] == ' ';
                    bool validEnd = end == text.size() || text[end] == ' ';
                    if (validStart && validEnd)
                        colorizeRange(start, end, color);
                    searchFrom = end;
                }
            };

            for (int mode = 0; mode < kModeCount; mode++)
                colorizeToken(kModeNames[mode], kModeColors[mode]);
            for (int speed = 0; speed < kSpeedCount; speed++)
                colorizeToken(kSpeedNames[speed], kSpeedColors[speed]);
            colorizeToken("Dual", kDualColor);
            colorizeToken("Solo", kSoloColor);
            colorizeToken("Inverse", kInverseMirrorColor);
            colorizeToken("Normal", kNormalMirrorColor);

            size_t searchFrom = 0;
            while (true)
            {
                auto start = text.find('(', searchFrom);
                if (start == std::string::npos)
                    break;
                auto end = text.find(')', start);
                if (end == std::string::npos)
                    break;
                colorizeRange(start, end + 1, kCountColor);
                searchFrom = end + 1;
            }
        }
    }

    std::string describe(Ratio const &ratio)
    {
        auto entries = sortedEntries(ratio);
        auto speedEntries = sortedSpeedEntries(ratio);

        std::string text = fmt::format("Gamemodes ({})\n", ratio.changes);
        for (auto const &entry : entries)
        {
            if (text.back() != '\n')
                text += "  |  ";
            text += fmt::format("{} {:.1f}% ({})", kModeNames[entry.index], entry.percent, entry.count);
        }
        text += fmt::format("\n\nSpeed ({})\n", ratio.speedChanges);
        bool firstSpeed = true;
        for (auto const &entry : speedEntries)
        {
            if (!firstSpeed)
                text += "  |  ";
            text += fmt::format("{} {:.1f}% ({})", kSpeedNames[entry.index], entry.percent, entry.count);
            firstSpeed = false;
        }
        text += fmt::format(
            "\n\nDual/Solo ({})\nDual {:.1f}% ({})    Solo {:.1f}% ({})\n\nMirror ({})\nInverse {:.1f}% ({})    Normal {:.1f}% ({})",
            ratio.dualChanges,
            ratio.dualPercent,
            ratio.dualCount,
            ratio.soloPercent,
            ratio.soloCount,
            ratio.mirrorChanges,
            ratio.mirrorPercent[1],
            ratio.mirrorCounts[1],
            ratio.mirrorPercent[0],
            ratio.mirrorCounts[0]);
        return text;
    }

    std::string condensed(Ratio const &ratio)
    {
        auto entries = sortedEntries(ratio);
        auto speedEntries = sortedSpeedEntries(ratio);
        std::string text;
        for (auto const &entry : entries)
        {
            auto percent = fmt::format("{:.1f}", entry.percent);
            while (!percent.empty() && percent.back() == '0')
                percent.pop_back();
            if (!percent.empty() && percent.back() == '.')
                percent.pop_back();
            if (!text.empty())
                text += ' ';
            text += fmt::format("{}{}({})", kModeShortNames[entry.index], percent, entry.count);
        }
        text += fmt::format(
            " D{:.1f}({}) S{:.1f}({})",
            ratio.dualPercent,
            ratio.dualCount,
            ratio.soloPercent,
            ratio.soloCount);
        text += fmt::format(
            " IM{:.1f}({}) NM{:.1f}({})",
            ratio.mirrorPercent[1],
            ratio.mirrorCounts[1],
            ratio.mirrorPercent[0],
            ratio.mirrorCounts[0]);
        for (auto const &entry : speedEntries)
        {
            auto percent = fmt::format("{:.1f}", entry.percent);
            while (!percent.empty() && percent.back() == '0')
                percent.pop_back();
            if (!percent.empty() && percent.back() == '.')
                percent.pop_back();
            text += fmt::format(" {}X{}({})",
                                entry.index == 0 ? "0.5" : std::to_string(entry.index),
                                percent,
                                entry.count);
        }
        return text;
    }

    void colorizeLabels(CCNode *node)
    {
        if (auto label = typeinfo_cast<CCLabelBMFont *>(node))
            colorizeLabel(label);
        for (auto child : node->getChildrenExt())
            colorizeLabels(child);
    }
}
