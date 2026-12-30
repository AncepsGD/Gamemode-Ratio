#include "gamemode_ratio.hpp"

#include <algorithm>
#include <cstdlib>
#include <string_view>
#include <unordered_set>
#include <utility>
#include <vector>

namespace gamemode_ratio
{
    namespace
    {
        int portalToMode(int id)
        {
            switch (id)
            {
            case 12:
                return 0;
            case 13:
                return 1;
            case 47:
                return 2;
            case 111:
                return 3;
            case 660:
                return 4;
            case 745:
                return 5;
            case 1331:
                return 6;
            case 1933:
                return 7;
            default:
                return -1;
            }
        }

        int portalToSpeed(int id)
        {
            switch (id)
            {
            case 200:
                return 0;
            case 201:
                return 1;
            case 202:
                return 2;
            case 203:
                return 3;
            case 1334:
                return 4;
            default:
                return -1;
            }
        }

        int portalToDualState(int id)
        {
            switch (id)
            {
            case 286:
                return 1;
            case 287:
                return 0;
            default:
                return -1;
            }
        }

        int portalToMirrorState(int id)
        {
            switch (id)
            {
            case 45:
                return 1;
            case 46:
                return 0;
            default:
                return -1;
            }
        }

        template <typename T>
        T parseNumber(std::string_view value, T fallback = T{})
        {
            if (auto parsed = geode::utils::numFromString<T>(value); parsed.isOk())
                return parsed.unwrap();
            return fallback;
        }

        int toInt(std::string_view value) { return parseNumber<int>(value, 0); }
        float toFloat(std::string_view value) { return parseNumber<float>(value, 0.f); }

        int startSpeedIndex(std::string_view value)
        {
            int encodedSpeed = toInt(value);
            if (encodedSpeed == 0)
                return 1;
            if (encodedSpeed == 1)
                return 0;
            return std::clamp(encodedSpeed, 0, kSpeedCount - 1);
        }

        bool nextToken(std::string_view source, size_t &pos, std::string_view &token)
        {
            if (pos > source.size())
                return false;
            size_t end = source.find(',', pos);
            if (end == std::string_view::npos)
                end = source.size();
            token = source.substr(pos, end - pos);
            pos = end + 1;
            return true;
        }

        struct Portal
        {
            float x = 0.f;
            int mode = -1;
            int speed = -1;
            int dualState = -1;
            int mirrorState = -1;
            int toggleGroup = -1;
            bool toggleEnable = true;
            std::vector<int> groups;
        };
    }

    Ratio analyse(std::string const &source)
    {
        Ratio result;
        if (source.empty())
        {
            result.failureReason = "level string is empty";
            return result;
        }

        std::string data = source;
        if (data.find(';') == std::string::npos)
            data = ZipUtils::decompressString(source, false, 11);
        if (data.empty())
        {
            result.failureReason = "level string could not be decompressed";
            return result;
        }

        std::string_view view = data;
        size_t headerEnd = view.find(';');
        if (headerEnd == std::string_view::npos)
        {
            result.failureReason = "level data has no header";
            return result;
        }

        int startMode = 0;
        int startSpeed = 1;
        bool startDual = false;
        {
            std::string_view header = view.substr(0, headerEnd);
            size_t p = 0;
            std::string_view key, value;
            while (nextToken(header, p, key) && nextToken(header, p, value))
            {
                if (key == "kA2")
                    startMode = toInt(value);
                else if (key == "kA4")
                    startSpeed = startSpeedIndex(value);
            }
        }
        if (startMode < 0 || startMode >= kModeCount)
            startMode = 0;
        if (startSpeed < 0 || startSpeed >= kSpeedCount)
            startSpeed = 1;

        std::vector<Portal> portals;
        float length = 0.f;
        size_t pos = headerEnd + 1;
        while (pos < view.size())
        {
            size_t end = view.find(';', pos);
            if (end == std::string_view::npos)
                end = view.size();
            std::string_view object = view.substr(pos, end - pos);
            pos = end + 1;
            if (object.empty())
                continue;

            int id = 0;
            float x = 0.f;
            int targetGroup = -1;
            bool activateGroup = true;
            std::vector<int> groups;
            size_t p = 0;
            std::string_view key, value;
            while (nextToken(object, p, key) && nextToken(object, p, value))
            {
                if (key == "1")
                    id = toInt(value);
                else if (key == "2")
                    x = toFloat(value);
                else if (toInt(key) == kTargetGroupKey)
                    targetGroup = toInt(value);
                else if (toInt(key) == kActivateGroupKey)
                    activateGroup = toInt(value) != 0;
                else
                {
                    int objectKey = toInt(key);
                    if (objectKey >= kFirstGroupKey && objectKey <= kLastGroupKey)
                        groups.push_back(toInt(value));
                }
            }

            length = std::max(length, x);
            int mode = portalToMode(id);
            int speed = portalToSpeed(id);
            int dualState = portalToDualState(id);
            int mirrorState = portalToMirrorState(id);
            if (id == kToggleTrigger && targetGroup >= 0)
                portals.push_back({x, -1, -1, -1, -1, targetGroup, activateGroup, {}});
            else if (mode >= 0 || speed >= 0 || dualState >= 0 || mirrorState >= 0)
                portals.push_back({x, mode, speed, dualState, mirrorState, -1, true, std::move(groups)});
        }

        if (length <= 0.f)
        {
            result.failureReason = "level contains no measurable length";
            return result;
        }

        std::stable_sort(portals.begin(), portals.end(), [](auto const &a, auto const &b)
                         { return a.x < b.x; });

        std::array<float, kModeCount> distance{};
        std::array<float, kSpeedCount> speedDistance{};
        float totalTime = 0.f;
        float cursor = 0.f;
        int mode = startMode;
        int speed = startSpeed;
        bool dual = startDual;
        int mirror = 0;
        std::unordered_set<int> disabledGroups;
        result.speedCounts[startSpeed]++;

        for (auto const &portal : portals)
        {
            float clamped = std::clamp(portal.x, 0.f, length);
            if (clamped > cursor)
            {
                float distanceTravelled = clamped - cursor;
                float elapsed = distanceTravelled / kSpeedMultipliers[speed];
                distance[mode] += elapsed;
                speedDistance[speed] += elapsed;
                if (dual)
                    result.dualPercent += distanceTravelled;
                else
                    result.soloPercent += distanceTravelled;
                result.mirrorPercent[mirror] += elapsed;
                totalTime += elapsed;
                cursor = clamped;
            }
            if (portal.toggleGroup >= 0)
            {
                if (portal.toggleEnable)
                    disabledGroups.erase(portal.toggleGroup);
                else
                    disabledGroups.insert(portal.toggleGroup);
                continue;
            }

            bool enabled = true;
            for (int group : portal.groups)
            {
                if (disabledGroups.contains(group))
                {
                    enabled = false;
                    break;
                }
            }
            if (!enabled)
                continue;

            if (portal.mode >= 0 && portal.mode != mode)
            {
                mode = portal.mode;
                result.changes++;
                result.modeCounts[mode]++;
            }
            if (portal.speed >= 0 && portal.speed != speed)
            {
                speed = portal.speed;
                result.speedChanges++;
                result.speedCounts[speed]++;
            }
            if (portal.dualState >= 0 && portal.dualState != static_cast<int>(dual))
            {
                dual = portal.dualState != 0;
                result.dualChanges++;
                if (dual)
                    result.dualCount++;
                else
                    result.soloCount++;
            }
            if (portal.mirrorState >= 0 && portal.mirrorState != mirror)
            {
                mirror = portal.mirrorState;
                result.mirrorChanges++;
                result.mirrorCounts[mirror]++;
            }
        }
        if (length > cursor)
        {
            float distanceTravelled = length - cursor;
            float elapsed = distanceTravelled / kSpeedMultipliers[speed];
            distance[mode] += elapsed;
            speedDistance[speed] += elapsed;
            if (dual)
                result.dualPercent += distanceTravelled;
            else
                result.soloPercent += distanceTravelled;
            result.mirrorPercent[mirror] += elapsed;
            totalTime += elapsed;
        }

        if (totalTime <= 0.f)
        {
            result.failureReason = "level has no measurable play time";
            return result;
        }

        for (int i = 0; i < kModeCount; i++)
            result.percent[i] = distance[i] / totalTime * 100.f;
        for (int i = 0; i < kSpeedCount; i++)
            result.speedPercent[i] = speedDistance[i] / totalTime * 100.f;
        result.dualPercent = result.dualPercent / length * 100.f;
        result.soloPercent = result.soloPercent / length * 100.f;
        for (auto &percent : result.mirrorPercent)
            percent = percent / totalTime * 100.f;
        result.valid = true;
        return result;
    }
}
