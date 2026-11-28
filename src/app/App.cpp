#include "app/App.hpp"

#include "app/Config.hpp"

#include <algorithm>
#include <cstdio>
#include <string>

namespace {

Tank makeTank() {
    return Tank{config::TankMarginSide, static_cast<float>(config::WindowWidth) - config::TankMarginSide,
                static_cast<float>(config::WindowHeight) - config::TankMarginBottom};
}

} // namespace

App::App()
    : m_window(sf::VideoMode({config::WindowWidth, config::WindowHeight}), config::WindowTitle,
               sf::Style::Titlebar | sf::Style::Close),
      m_sim(SimParams{}, makeTank(), static_cast<float>(config::WindowWidth),
            static_cast<float>(config::WindowHeight)) {
    m_window.setVerticalSyncEnabled(true);
    m_window.setMouseCursorVisible(false);

    m_ball.radius = config::BallRadiusDefault;
    m_ball.active = false;
    m_ballPrevious = m_ball;
}

int App::run() {
    sf::Clock clock;
    while (m_window.isOpen()) {
        // Lange Haenger (z. B. Fenster verschieben) nicht nachsimulieren
        const float frameTime = std::min(clock.restart().asSeconds(), 0.1f);
        handleEvents();
        update(frameTime);
        render();
        updateTitle(frameTime);
    }
    return 0;
}

void App::handleEvents() {
    while (const std::optional event = m_window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            m_window.close();
        } else if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
            switch (key->code) {
            case sf::Keyboard::Key::Escape:
                m_window.close();
                break;
            case sf::Keyboard::Key::Space:
                m_paused = !m_paused;
                break;
            case sf::Keyboard::Key::R:
                m_sim.reset();
                break;
            default:
                break;
            }
        } else if (const auto* wheel = event->getIf<sf::Event::MouseWheelScrolled>()) {
            m_ball.radius = std::clamp(m_ball.radius + wheel->delta * 5.f, config::BallRadiusMin,
                                       config::BallRadiusMax);
        } else if (event->is<sf::Event::MouseLeft>()) {
            m_ball.active = false;
        } else if (event->is<sf::Event::MouseEntered>()) {
            m_ball.active = true;
        }
    }
}

void App::update(float frameTime) {
    // Kugel folgt der Maus
    const sf::Vector2i mouse = sf::Mouse::getPosition(m_window);
    const bool wasActive = m_ballPrevious.active;
    m_ball.position = {static_cast<float>(mouse.x), static_cast<float>(mouse.y)};
    if (mouse.x >= 0 && mouse.y >= 0 && mouse.x < static_cast<int>(config::WindowWidth) &&
        mouse.y < static_cast<int>(config::WindowHeight) && m_window.hasFocus())
        m_ball.active = true;
    if (!wasActive)
        m_ballPrevious = m_ball; // kein "Sprung" beim Wiedereintreten

    if (m_paused) {
        m_accumulator = 0.f;
        m_ballPrevious = m_ball;
        return;
    }

    // Fester Zeitschritt: Die Simulation laeuft unabhaengig von der Bildrate immer gleich.
    m_accumulator += frameTime;
    int steps = 0;
    while (m_accumulator >= config::FixedDt && steps < config::MaxStepsPerFrame) {
        ++steps;
        m_accumulator -= config::FixedDt;
    }
    if (steps == config::MaxStepsPerFrame)
        m_accumulator = 0.f; // Rechner zu langsam -> lieber langsamer laufen als einfrieren

    // Kugelbewegung des Frames gleichmaessig auf die Teilschritte verteilen
    const Ball start = m_ballPrevious;
    Ball from = start;
    for (int i = 1; i <= steps; ++i) {
        Ball to = m_ball;
        const float t = static_cast<float>(i) / static_cast<float>(steps);
        to.position = lerp(start.position, m_ball.position, t);
        to.radius = start.radius + (m_ball.radius - start.radius) * t;
        m_sim.step(config::FixedDt, from, to);
        from = to;
    }
    if (steps > 0)
        m_ballPrevious = m_ball;
}

void App::render() {
    m_window.clear(sf::Color(12, 14, 22));
    m_renderer.draw(m_window, m_sim, m_ball);
    m_window.display();
}

void App::updateTitle(float frameTime) {
    m_titleTimer += frameTime;
    ++m_frameCount;
    if (m_titleTimer < 0.5f)
        return;

    char buffer[160];
    std::snprintf(buffer, sizeof(buffer), "%s  |  %d Partikel  |  %.0f FPS%s", config::WindowTitle,
                  static_cast<int>(m_sim.positions().size()), m_frameCount / m_titleTimer,
                  m_paused ? "  |  PAUSE" : "");
    m_window.setTitle(std::string(buffer));
    m_titleTimer = 0.f;
    m_frameCount = 0;
}
