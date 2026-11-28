#include "app/Renderer.hpp"

#include "app/Config.hpp"

#include <algorithm>
#include <cstdint>

namespace {

sf::Color mix(sf::Color a, sf::Color b, float t) {
    auto ch = [t](std::uint8_t x, std::uint8_t y) {
        return static_cast<std::uint8_t>(static_cast<float>(x) + (static_cast<float>(y) - x) * t);
    };
    return {ch(a.r, b.r), ch(a.g, b.g), ch(a.b, b.b), ch(a.a, b.a)};
}

const sf::Color WaterSlow{25, 105, 220};
const sf::Color WaterFast{210, 240, 255};

} // namespace

void Renderer::draw(sf::RenderTarget& target, const Simulation& sim, const Ball& ball) {
    drawParticles(target, sim);
    drawTank(target, sim.tank());
    if (ball.active)
        drawBall(target, ball);
}

void Renderer::drawTank(sf::RenderTarget& target, const Tank& tank) {
    const float t = config::TankWallThickness;
    const sf::Color wallColor{150, 155, 165};
    const float top = 0.f; // Waende reichen bis zum Fensterrand (dort endet auch die Simulation)

    sf::RectangleShape left({t, tank.bottom - top + t});
    left.setPosition({tank.left - t, top});
    left.setFillColor(wallColor);

    sf::RectangleShape right({t, tank.bottom - top + t});
    right.setPosition({tank.right, top});
    right.setFillColor(wallColor);

    sf::RectangleShape bottom({tank.right - tank.left + 2.f * t, t});
    bottom.setPosition({tank.left - t, tank.bottom});
    bottom.setFillColor(wallColor);

    target.draw(left);
    target.draw(right);
    target.draw(bottom);
}

void Renderer::drawParticles(sf::RenderTarget& target, const Simulation& sim) {
    const auto& pos = sim.positions();
    const auto& vel = sim.velocities();
    const float half = config::ParticleSize * 0.5f;

    m_particles.resize(pos.size() * 6);
    for (std::size_t i = 0; i < pos.size(); ++i) {
        const float speed = length(vel[i]);
        const sf::Color c = mix(WaterSlow, WaterFast, std::min(speed / config::SpeedForFullColor, 1.f));

        const sf::Vector2f tl{pos[i].x - half, pos[i].y - half};
        const sf::Vector2f tr{pos[i].x + half, pos[i].y - half};
        const sf::Vector2f bl{pos[i].x - half, pos[i].y + half};
        const sf::Vector2f br{pos[i].x + half, pos[i].y + half};

        sf::Vertex* v = &m_particles[i * 6];
        v[0] = {tl, c};
        v[1] = {tr, c};
        v[2] = {br, c};
        v[3] = {tl, c};
        v[4] = {br, c};
        v[5] = {bl, c};
    }
    target.draw(m_particles);
}

void Renderer::drawBall(sf::RenderTarget& target, const Ball& ball) {
    sf::CircleShape circle(ball.radius, 48);
    circle.setOrigin({ball.radius, ball.radius});
    circle.setPosition({ball.position.x, ball.position.y});
    circle.setFillColor(sf::Color(240, 120, 60, 90));
    circle.setOutlineThickness(2.f);
    circle.setOutlineColor(sf::Color(255, 160, 90));
    target.draw(circle);
}
