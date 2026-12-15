//
//  Game of Sarajevo - tile-based retro game with search, utility, stochastic and Q-learning agents (natID)
//  
#include "app/Application.h"
#include <gui/WinMain.h>

int main(int argc, const char * argv[])
{
    Application app(argc, argv);
    auto appProperties = app.getProperties();
    td::String trLang = appProperties->getValue("translation", "EN");
    app.init(trLang);
    return app.run();
}
