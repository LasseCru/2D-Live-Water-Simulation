#pragma once

#include "sim/Simulation.hpp"

#include <SFML/Graphics.hpp>

// Zeichnet Becken, Partikel (als kleine Punkte) und die Maus-Kugel.
class Renderer {
public:
    void draw(sf::RenderTarget& target, const Simulation& sim, const Ball& ball);

private:
    void drawTank(sf::RenderTarget& target, const Tank& tank);
    void drawParticles(sf::RenderTarget& target, const Simulation& sim);
    void drawBall(sf::RenderTarget& target, const Ball& ball);

    // Jeder Partikel = kleines Quadrat aus 2 Dreiecken. sf::PrimitiveType::Points waere
    // auf vielen Treibern nur 1 Pixel gross und damit kaum sichtbar.
    sf::VertexArray m_particles{sf::PrimitiveType::Triangles};
};
