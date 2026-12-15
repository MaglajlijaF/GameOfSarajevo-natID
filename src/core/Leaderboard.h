//
//  Leaderboard: time per stage and total time, saved to a text file, sorted by total time
//
#pragma once
#include <string>
#include <vector>
#include "Levels.h"

struct ScoreEntry
{
    std::string name;
    double stageTimes[levels::cCount] = {};
    double total = 0;
};

class Leaderboard
{
protected:
    std::vector<ScoreEntry> _entries;
    std::string _fileName;

public:
    explicit Leaderboard(const std::string& fileName);
    void load();
    bool save() const;
    void add(const ScoreEntry& e);      //inserts and keeps the list sorted
    const std::vector<ScoreEntry>& entries() const { return _entries; }
};

namespace storage
{
    //folder for the leaderboard and the learned Q-tables: %USERPROFILE%/Documents/GameOfSarajevo
    std::string dataDir();
    std::string leaderboardFile();
    std::string qTableFile();
}
