#include "Application.h"
#include "MainWindow.h"

Application::Application(int argc, const char** argv)
: gui::Application(argc, argv)
{
}

gui::Window* Application::createInitialWindow()
{
    return new MainWindow();
}
