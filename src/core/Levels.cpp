#include "Levels.h"

//
//  The maps are seen from the side: every row is one lane of the street (row 0 is the
//  back pavement, row 8 the front kerb, both closed), columns go from west to east.
//  Up/Down change the lane, Left/Right walk along the street.
//
namespace
{
    const LevelDef cLevels[levels::cCount] =
    {
        {   "Marijin Dvor", "Walk east along the street to the EXIT",
            "Office clerks and delivery runners block the way!", 6,
            {
                "########################################",
                "#......,,,,.....##.........d.....##....#",
                "#P.....,,,,.....##....h..........##....#",
                "#..........##..........###.............#",
                "#..........##.....d....###......h......E",
                "#....h.........,,,,..........##........#",
                "#..............,,,,....h.....##....,,,,#",
                "#.....###..........................,,,,#",
                "########################################"
            }
        },
        {   "Bistrik - the crossing", "Take the KEY, cross the bridge, open the GATE",
            "Security guards hunt you with A* search!", 6,
            {
                "########################################",
                "#.......##........~~.........H.....#...#",
                "#..##...##........~~...............#...#",
                "#..##.......d.....~~.....###.......#...#",
                "#P................==.....###...d...G...E",
                "#.......###.......~~.........##....#...#",
                "#K.......h........~~....H....##....#...#",
                "#.......###.......~~...............#...#",
                "########################################"
            }
        },
        {   "Grbavica", "Defeat the Touchline Coach",
            "Touchline Coach: \"Press! Everyone attack!\"", 6,
            {
                "############################",
                "#,,,,,,,,,,,,,,,,,,,,,,,,,,#",
                "#,,,,##,,,,,,,,,,,,,,,##,,,#",
                "#,,,,,,,,,,,,d,,,,,,,,,,,,,#",
                "#,,P,,,,,,,,,,,,,,,,,,B,,,,#",
                "#,,,,,,,,,,,,,,,,d,,,,,,,,,#",
                "#,,,,##,,,,,,,,,,,,,,,##,,,#",
                "#,,,,,,,,,,,,,,,,,,,,,,,,,,#",
                "############################"
            }
        }
    };
}

namespace levels
{
    const LevelDef& get(int idx)
    {
        if (idx < 0 || idx >= cCount)
            idx = 0;
        return cLevels[idx];
    }
}
