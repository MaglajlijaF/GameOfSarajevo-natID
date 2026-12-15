#include "Leaderboard.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <filesystem>
#include <cstdlib>

Leaderboard::Leaderboard(const std::string& fileName)
: _fileName(fileName)
{
}

void Leaderboard::load()
{
    _entries.clear();
    std::ifstream f(_fileName);
    std::string line;
    while (std::getline(f, line))
    {
        //name;t1;t2;t3;total
        std::stringstream ss(line);
        std::string part;
        std::vector<std::string> parts;
        while (std::getline(ss, part, ';'))
            parts.push_back(part);
        if ((int) parts.size() != levels::cCount + 2)
            continue;
        ScoreEntry e;
        e.name = parts[0];
        try
        {
            for (int i = 0; i < levels::cCount; ++i)
                e.stageTimes[i] = std::stod(parts[i + 1]);
            e.total = std::stod(parts.back());
        }
        catch (...)
        {
            continue;
        }
        _entries.push_back(e);
    }
    std::sort(_entries.begin(), _entries.end(), [](const ScoreEntry& a, const ScoreEntry& b) { return a.total < b.total; });
}

bool Leaderboard::save() const
{
    std::ofstream f(_fileName);
    if (!f)
        return false;
    for (const auto& e : _entries)
    {
        f << e.name;
        for (int i = 0; i < levels::cCount; ++i)
            f << ';' << e.stageTimes[i];
        f << ';' << e.total << '\n';
    }
    return (bool) f;
}

void Leaderboard::add(const ScoreEntry& entry)
{
    ScoreEntry e = entry;
    std::replace(e.name.begin(), e.name.end(), ';', ',');
    if (e.name.empty())
        e.name = "Player";
    auto it = std::upper_bound(_entries.begin(), _entries.end(), e,
                               [](const ScoreEntry& a, const ScoreEntry& b) { return a.total < b.total; });
    _entries.insert(it, e);
}

namespace storage
{
    std::string dataDir()
    {
        const char* home = std::getenv("USERPROFILE");
        if (!home)
            home = std::getenv("HOME");
        std::filesystem::path p = home ? std::filesystem::path(home) / "Documents" / "GameOfSarajevo"
                                       : std::filesystem::path("GameOfSarajevo");
        std::error_code ec;
        std::filesystem::create_directories(p, ec);
        return p.string();
    }

    std::string leaderboardFile()
    {
        return (std::filesystem::path(dataDir()) / "leaderboard.txt").string();
    }

    std::string qTableFile()
    {
        return (std::filesystem::path(dataDir()) / "qtable.bin").string();
    }
}
