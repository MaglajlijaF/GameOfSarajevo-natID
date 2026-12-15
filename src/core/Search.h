//
//  Search: A* (informed, Manhattan heuristic) and BFS (uninformed) on the tile grid.
//  Used by the hunter enemies and the boss; BFS is run on the same query for comparison.
//
#pragma once
#include <vector>
#include "Grid.h"

struct SearchStats
{
    int expanded = 0;       //number of tiles taken out of the frontier and expanded
    double micros = 0;      //time of the search in microseconds
    int pathLen = 0;        //number of steps on the found path
    bool found = false;
};

namespace search
{
    //returns the path start..goal (both included), empty if there is none
    std::vector<Pos> astar(const Grid& g, bool gateOpen, const Pos& start, const Pos& goal, SearchStats* pStats = nullptr);
    std::vector<Pos> bfs(const Grid& g, bool gateOpen, const Pos& start, const Pos& goal, SearchStats* pStats = nullptr);
}
