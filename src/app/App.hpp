#pragma once

#include "app/Renderer.hpp"
#include "sim/Simulation.hpp"

#include <SFML/Graphics.hpp>

// Hauptanwendung: Fenster, Eingabe, Spielschleife mit festem Zeitschritt.
class App {
public:
    App();
    int run();

private:
    void handleEvents();
    void update(float frameTime);
    void render();
    void updateTitle(float frameTime);

    sf::RenderWindow m_window;
    Simulation m_sim;
    Renderer m_renderer;

    Ball m_ball;         // aktuelle Position (Maus)
    Ball m_ballPrevious; // Position beim letzten Simulationsschritt
    bool m_paused = false;
    float m_accumulator = 0.f;

    // FPS-Anzeige
    float m_titleTimer = 0.f;
    int m_frameCount = 0;
};
