#include "sim/Simulation.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace {

// Kleiner deterministischer Zufallsgenerator fuer leichtes Rauschen im Startgitter.
struct Lcg {
    std::uint32_t state = 12345u;
    float next() { // [-0.5, 0.5)
        state = state * 1664525u + 1013904223u;
        return static_cast<float>(state >> 8) / static_cast<float>(1u << 24) - 0.5f;
    }
};

} // namespace

Simulation::Simulation(const SimParams& params, const Tank& tank, float worldWidth, float worldHeight)
    : m_params(params), m_tank(tank), m_worldWidth(worldWidth), m_worldHeight(worldHeight) {
    m_grid.configure(m_params.smoothingRadius, m_worldWidth, m_worldHeight);
    m_restDensity = computeLatticeDensity() * m_params.restDensityScale;
    reset();
}

float Simulation::computeLatticeDensity() const {
    // Dichte eines Partikels mitten in einem perfekten Gitter mit Abstand particleSpacing.
    const float h = m_params.smoothingRadius;
    const float s = m_params.particleSpacing;
    const int range = static_cast<int>(std::ceil(h / s));
    float density = 0.f;
    for (int y = -range; y <= range; ++y)
        for (int x = -range; x <= range; ++x) {
            if (x == 0 && y == 0)
                continue;
            const float r = std::sqrt(float(x * x + y * y)) * s;
            if (r < h) {
                const float q = 1.f - r / h;
                density += q * q;
            }
        }
    return density;
}

void Simulation::reset() {
    const int n = m_params.particleCount;
    const float s = m_params.particleSpacing;
    const float x0 = m_tank.left + m_params.wallMargin + s * 0.5f;
    const float x1 = m_tank.right - m_params.wallMargin - s * 0.5f;
    const int cols = std::max(1, static_cast<int>((x1 - x0) / s) + 1);

    m_pos.resize(static_cast<size_t>(n));
    m_prev.resize(static_cast<size_t>(n));
    m_vel.assign(static_cast<size_t>(n), Vec2{});

    Lcg rng;
    for (int i = 0; i < n; ++i) {
        const int cx = i % cols;
        const int cy = i / cols;
        const Vec2 p{x0 + cx * s + rng.next() * 0.2f * s,
                     m_tank.bottom - m_params.wallMargin - s * 0.5f - cy * s + rng.next() * 0.2f * s};
        m_pos[i] = p;
        m_prev[i] = p;
    }
    m_grid.build(m_pos);
}

void Simulation::step(float dt, const Ball& ballFrom, const Ball& ballTo) {
    applyGravity(dt);
    m_grid.build(m_pos);
    applyViscosity(dt);
    predictPositions(dt);
    m_grid.build(m_pos);
    relaxDensity(dt);
    if (ballTo.active) {
        // Kugel in zwei Teilschritten bewegen, damit sie bei schnellen Bewegungen
        // nicht durch duenne Wasserschichten "tunnelt".
        Ball mid = ballTo;
        mid.position = lerp(ballFrom.position, ballTo.position, 0.5f);
        mid.radius = 0.5f * (ballFrom.radius + ballTo.radius);
        collideBall(mid);
        collideBall(ballTo);
    }
    enforceBounds();
    updateVelocities(dt);
}

void Simulation::applyGravity(float dt) {
    const Vec2 g{0.f, m_params.gravity * dt};
    for (auto& v : m_vel)
        v += g;
}

void Simulation::applyViscosity(float dt) {
    const float h = m_params.smoothingRadius;
    const float h2 = h * h;
    const float sigma = m_params.viscositySigma;
    const float beta = m_params.viscosityBeta;
    if (sigma <= 0.f && beta <= 0.f)
        return;

    const int n = static_cast<int>(m_pos.size());
    for (int i = 0; i < n; ++i) {
        const Vec2 pi = m_pos[i];
        m_grid.forEachCandidate(pi, [&](int j) {
            if (j <= i)
                return; // jedes Paar nur einmal
            const Vec2 d = m_pos[j] - pi;
            const float r2 = lengthSq(d);
            if (r2 >= h2 || r2 < 1e-12f)
                return;
            const float r = std::sqrt(r2);
            const Vec2 dir = d / r;
            const float u = dot(m_vel[i] - m_vel[j], dir); // Annaeherungsgeschwindigkeit
            if (u <= 0.f)
                return;
            const float q = 1.f - r / h;
            const Vec2 impulse = dir * (dt * q * (sigma * u + beta * u * u) * 0.5f);
            m_vel[i] -= impulse;
            m_vel[j] += impulse;
        });
    }
}

void Simulation::predictPositions(float dt) {
    const int n = static_cast<int>(m_pos.size());
    for (int i = 0; i < n; ++i) {
        m_prev[i] = m_pos[i];
        m_pos[i] += m_vel[i] * dt;
    }
}

void Simulation::relaxDensity(float dt) {
    const float h = m_params.smoothingRadius;
    const float h2 = h * h;
    const float k = m_params.stiffness;
    const float kNear = m_params.nearStiffness;
    const float dt2 = dt * dt;

    // Nachbarn eines Partikels zwischenspeichern (Index + q = 1 - r/h)
    struct Neighbor {
        int index;
        float q;
    };
    std::vector<Neighbor> neighbors;
    neighbors.reserve(64);

    double densitySum = 0.0;
    const int n = static_cast<int>(m_pos.size());
    for (int i = 0; i < n; ++i) {
        const Vec2 pi = m_pos[i];
        neighbors.clear();
        float density = 0.f;
        float nearDensity = 0.f;

        m_grid.forEachCandidate(pi, [&](int j) {
            if (j == i)
                return;
            const float r2 = lengthSq(m_pos[j] - pi);
            if (r2 >= h2)
                return;
            const float q = 1.f - std::sqrt(r2) / h;
            density += q * q;
            nearDensity += q * q * q;
            neighbors.push_back({j, q});
        });
        densitySum += density;

        const float pressure = k * (density - m_restDensity);
        const float nearPressure = kNear * nearDensity;

        Vec2 displacementI{};
        for (const auto& nb : neighbors) {
            Vec2 d = m_pos[nb.index] - pi;
            float r = length(d);
            Vec2 dir = r > 1e-6f ? d / r : Vec2{0.f, -1.f};
            const float mag = dt2 * (pressure * nb.q + nearPressure * nb.q * nb.q);
            const Vec2 D = dir * (0.5f * mag);
            m_pos[nb.index] += D;
            displacementI -= D;
        }
        m_pos[i] += displacementI;
    }
    m_avgDensity = n > 0 ? static_cast<float>(densitySum / n) : 0.f;
}

void Simulation::collideBall(const Ball& ball) {
    const float r = ball.radius;
    const float r2 = r * r;
    for (auto& p : m_pos) {
        const Vec2 d = p - ball.position;
        const float dist2 = lengthSq(d);
        if (dist2 >= r2)
            continue;
        if (dist2 < 1e-8f) {
            p = ball.position + Vec2{0.f, -r};
            continue;
        }
        p = ball.position + d * (r / std::sqrt(dist2));
    }
}

void Simulation::enforceBounds() {
    const float m = m_params.wallMargin;
    const float minX = m_tank.left + m;
    const float maxX = m_tank.right - m;
    const float minY = m;
    const float maxY = m_tank.bottom - m;
    for (auto& p : m_pos) {
        p.x = std::clamp(p.x, minX, maxX);
        p.y = std::clamp(p.y, minY, maxY);
    }
}

void Simulation::updateVelocities(float dt) {
    const float invDt = 1.f / dt;
    const float maxSpeed2 = m_params.maxSpeed * m_params.maxSpeed;
    const int n = static_cast<int>(m_pos.size());
    for (int i = 0; i < n; ++i) {
        Vec2 v = (m_pos[i] - m_prev[i]) * invDt;
        const float s2 = lengthSq(v);
        if (s2 > maxSpeed2)
            v *= m_params.maxSpeed / std::sqrt(s2);
        m_vel[i] = v;
    }
}
