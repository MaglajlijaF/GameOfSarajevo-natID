#pragma once
#include <gui/Application.h>

class Application : public gui::Application
{
protected:
    gui::Window* createInitialWindow() override;
public:
    Application(int argc, const char** argv);
};
