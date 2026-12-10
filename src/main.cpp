#include "../include/engine_sim_application.h"

#include <iostream>

int main(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    EngineSimApplication application;
    application.initialize(nullptr, ysContextObject::DeviceAPI::Raylib);
    application.run();
    application.destroy();

    return 0;
}
