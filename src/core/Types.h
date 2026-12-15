//
//  Game of Sarajevo - basic types shared by the whole game (no natID dependency)
//
#pragma once
#include <cstdlib>

struct Pos
{
    int r = -1;
    int c = -1;

    Pos() = default;
    Pos(int row, int col) : r(row), c(col) {}

    bool operator==(const Pos& o) const { return r == o.r && c == o.c; }
    bool operator!=(const Pos& o) const { return !(*this == o); }
    bool isValid() const { return r >= 0 && c >= 0; }
};

//actions of the player (also the action set of the Q-learning agent)
enum class Action : int { Up = 0, Down, Left, Right, Attack, Count };
constexpr int cNumActions = (int) Action::Count;
constexpr int cNumMoves = 4;

//direction vectors for Up, Down, Left, Right (same order as Action)
constexpr int cDR[4] = { -1, 1, 0, 0 };
constexpr int cDC[4] = { 0, 0, -1, 1 };

inline int manhattan(const Pos& a, const Pos& b)
{
    return std::abs(a.r - b.r) + std::abs(a.c - b.c);
}

inline int chebyshev(const Pos& a, const Pos& b)
{
    int dr = std::abs(a.r - b.r);
    int dc = std::abs(a.c - b.c);
    return dr > dc ? dr : dc;
}

inline Pos moved(const Pos& p, int dir)
{
    return Pos(p.r + cDR[dir], p.c + cDC[dir]);
}

inline const char* actionName(Action a)
{
    static const char* names[] = { "Up", "Down", "Left", "Right", "Attack" };
    int i = (int) a;
    return (i >= 0 && i < cNumActions) ? names[i] : "?";
}
