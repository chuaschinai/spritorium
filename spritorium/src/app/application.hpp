#pragma once

#include <chrono>

constexpr double FPS_GOAL { 1000.0 / 60.0 };

struct Application {
    Application();
    ~Application();

    void run();

private:
    void begin();
    void end();

    std::chrono::duration<double, std::milli> fps_target { FPS_GOAL };
    std::chrono::time_point<std::chrono::high_resolution_clock> fps_start;
};