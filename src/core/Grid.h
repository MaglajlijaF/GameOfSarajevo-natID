//
//  Grid: the tile map of one stage (state-space representation of the world)
//
#pragma once
#include <string>
#include <vector>
#include "Types.h"

namespace tile
{
    constexpr char Street   = '.';
    constexpr char Park     = ',';
    constexpr char Building = '#';
    constexpr char Tower    = 'T';   //twin towers on Marijin Dvor
    constexpr char River    = '~';   //Miljacka
    constexpr char Bridge   = '=';
    constexpr char Key      = 'K';
    constexpr char Gate     = 'G';
    constexpr char Exit     = 'E';
}

class Grid
{
protected:
    int _rows = 0;
    int _cols = 0;
    std::vector<char> _tiles;

public:
    void init(const std::vector<std::string>& rows); //entity letters must already be replaced by tiles

    int rows() const { return _rows; }
    int cols() const { return _cols; }
    int size() const { return _rows * _cols; }
    int index(const Pos& p) const { return p.r * _cols + p.c; }
    Pos pos(int idx) const { return Pos(idx / _cols, idx % _cols); }

    bool inside(const Pos& p) const { return p.r >= 0 && p.c >= 0 && p.r < _rows && p.c < _cols; }
    char at(const Pos& p) const { return inside(p) ? _tiles[index(p)] : tile::Building; }
    void set(const Pos& p, char t) { if (inside(p)) _tiles[index(p)] = t; }

    //can somebody stand on this tile? (gate is passable only when it is open)
    bool walkable(const Pos& p, bool gateOpen) const
    {
        char t = at(p);
        if (t == tile::Building || t == tile::Tower || t == tile::River)
            return false;
        if (t == tile::Gate)
            return gateOpen;
        return true;
    }
};
