#include "Search.h"
#include <queue>
#include <chrono>
#include <algorithm>

namespace
{
    using Clock = std::chrono::steady_clock;

    std::vector<Pos> buildPath(const Grid& g, const std::vector<int>& parent, int startIdx, int goalIdx)
    {
        std::vector<Pos> path;
        for (int i = goalIdx; i != -1; i = parent[i])
        {
            path.push_back(g.pos(i));
            if (i == startIdx)
                break;
        }
        std::reverse(path.begin(), path.end());
        return path;
    }

    void finish(SearchStats* pStats, Clock::time_point t0, int expanded, const std::vector<Pos>& path)
    {
        if (!pStats)
            return;
        pStats->expanded = expanded;
        pStats->micros = std::chrono::duration<double, std::micro>(Clock::now() - t0).count();
        pStats->found = !path.empty();
        pStats->pathLen = path.empty() ? 0 : (int) path.size() - 1;
    }
}

namespace search
{

std::vector<Pos> astar(const Grid& g, bool gateOpen, const Pos& start, const Pos& goal, SearchStats* pStats)
{
    auto t0 = Clock::now();
    const int n = g.size();
    const int startIdx = g.index(start);
    const int goalIdx = g.index(goal);

    std::vector<int> gCost(n, -1);
    std::vector<int> parent(n, -1);
    std::vector<char> closed(n, 0);

    //(f, -g, index): smallest f first; on equal f prefer the node with larger g (closer to the goal)
    using Item = std::tuple<int, int, int>;
    std::priority_queue<Item, std::vector<Item>, std::greater<Item>> open;

    gCost[startIdx] = 0;
    open.emplace(manhattan(start, goal), 0, startIdx);
    int expanded = 0;
    std::vector<Pos> path;

    while (!open.empty())
    {
        auto [f, negG, idx] = open.top();
        open.pop();
        if (closed[idx])
            continue;
        closed[idx] = 1;
        ++expanded;

        if (idx == goalIdx)
        {
            path = buildPath(g, parent, startIdx, goalIdx);
            break;
        }

        Pos p = g.pos(idx);
        for (int d = 0; d < cNumMoves; ++d)
        {
            Pos q = moved(p, d);
            if (!g.inside(q))
                continue;
            int qi = g.index(q);
            //the goal tile is always allowed (the player stands there)
            if (qi != goalIdx && !g.walkable(q, gateOpen))
                continue;
            if (closed[qi])
                continue;
            int newG = gCost[idx] + 1;
            if (gCost[qi] < 0 || newG < gCost[qi])
            {
                gCost[qi] = newG;
                parent[qi] = idx;
                open.emplace(newG + manhattan(q, goal), -newG, qi);
            }
        }
    }
    finish(pStats, t0, expanded, path);
    return path;
}

std::vector<Pos> bfs(const Grid& g, bool gateOpen, const Pos& start, const Pos& goal, SearchStats* pStats)
{
    auto t0 = Clock::now();
    const int n = g.size();
    const int startIdx = g.index(start);
    const int goalIdx = g.index(goal);

    std::vector<int> parent(n, -1);
    std::vector<char> seen(n, 0);
    std::queue<int> q;
    q.push(startIdx);
    seen[startIdx] = 1;
    int expanded = 0;
    std::vector<Pos> path;

    while (!q.empty())
    {
        int idx = q.front();
        q.pop();
        ++expanded;
        if (idx == goalIdx)
        {
            path = buildPath(g, parent, startIdx, goalIdx);
            break;
        }
        Pos p = g.pos(idx);
        for (int d = 0; d < cNumMoves; ++d)
        {
            Pos nb = moved(p, d);
            if (!g.inside(nb))
                continue;
            int ni = g.index(nb);
            if (seen[ni])
                continue;
            if (ni != goalIdx && !g.walkable(nb, gateOpen))
                continue;
            seen[ni] = 1;
            parent[ni] = idx;
            q.push(ni);
        }
    }
    finish(pStats, t0, expanded, path);
    return path;
}

} //namespace search
