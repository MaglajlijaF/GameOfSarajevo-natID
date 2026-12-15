//
//  Levels: the three stages of the game as text maps
//
//  Tiles:   '.' street   ',' park   '#' building   'T' twin towers   '~' Miljacka   '=' bridge
//           'K' key      'G' gate   'E' exit
//  Spawns:  'P' player   'h' office clerk (reflex)   'd' delivery runner (stochastic)
//           'H' security guard (A*)   'B' Touchline Coach boss (A* + utility)
//
#pragma once
#include <string>
#include <vector>

struct LevelDef
{
    const char* name;
    const char* goal;
    const char* intro;              //one line shown when the stage starts
    int enemyTickFrames;           //enemies move once every N frames of 50 ms
    std::vector<std::string> map;
};

namespace levels
{
    constexpr int cCount = 3;
    const LevelDef& get(int idx);
}
