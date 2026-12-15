#include "Grid.h"

void Grid::init(const std::vector<std::string>& rows)
{
    _rows = (int) rows.size();
    _cols = 0;
    for (const auto& row : rows)
        if ((int) row.size() > _cols)
            _cols = (int) row.size();

    _tiles.assign(_rows * _cols, tile::Building); //missing cells count as buildings
    for (int r = 0; r < _rows; ++r)
        for (int c = 0; c < (int) rows[r].size(); ++c)
            _tiles[r * _cols + c] = rows[r][c];
}
