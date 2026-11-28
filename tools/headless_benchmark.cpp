// Laesst die Simulation ohne Fenster laufen und gibt Kennzahlen aus.
// Nuetzlich, um Parameter zu tunen und die Performance zu messen.
#include "sim/Simulation.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>

int main() {
    constexpr float width = 1280.f, height = 720.f;
    const Tank tank{60.f, width - 60.f, height - 40.f};
    SimParams params;
    Simulation sim(params, tank, width, height);

    constexpr float dt = 1.f / 120.f;
    constexpr int seconds = 8;
    Ball prev{{0.f, 0.f}, 40.f, false};

    std::printf("Partikel: %d, Ruhedichte: %.3f\n", params.particleCount, sim.restDensity());
    std::printf("%4s %10s %10s %10s %10s %8s\n", "t", "avgDens", "maxSpeed", "minY", "maxY", "ms/step");

    for (int sec = 0; sec < seconds; ++sec) {
        const auto t0 = std::chrono::steady_clock::now();
        for (int s = 0; s < 120; ++s) {
            // ab Sekunde 4: Kugel faehrt hin und her durchs Wasser
            Ball ball = prev;
            if (sec >= 4) {
                const float t = (sec - 4) + s / 120.f;
                ball.active = true;
                ball.position = {width * 0.5f + std::sin(t * 2.5f) * 400.f, height - 140.f};
                if (!prev.active)
                    prev = ball;
            }
            sim.step(dt, prev, ball);
            prev = ball;
        }
        const auto t1 = std::chrono::steady_clock::now();

        float maxSpeed = 0.f, minY = 1e9f, maxY = -1e9f;
        bool nan = false;
        for (size_t i = 0; i < sim.positions().size(); ++i) {
            const auto& p = sim.positions()[i];
            if (!std::isfinite(p.x) || !std::isfinite(p.y))
                nan = true;
            maxSpeed = std::max(maxSpeed, length(sim.velocities()[i]));
            minY = std::min(minY, p.y);
            maxY = std::max(maxY, p.y);
        }
        const double ms = std::chrono::duration<double, std::milli>(t1 - t0).count() / 120.0;
        std::printf("%4d %10.3f %10.1f %10.1f %10.1f %8.3f%s\n", sec + 1, sim.averageDensity(), maxSpeed,
                    minY, maxY, ms, nan ? "  NaN!" : "");
    }
    return 0;
}
