#pragma once

#include "sim/SpatialGrid.hpp"
#include "sim/Vec2.hpp"

#include <vector>

// Rechteckiges Becken (Pixelkoordinaten, y zeigt nach unten).
// Links, rechts und unten sind Waende; oben ist offen (begrenzt nur durch den Fensterrand).
struct Tank {
    float left = 0.f;
    float right = 0.f;
    float bottom = 0.f;
};

// Alle Einheiten in Pixel und Sekunden.
struct SimParams {
    int particleCount = 6000;
    float smoothingRadius = 16.f;    // h: Reichweite der Wechselwirkung
    float particleSpacing = 6.f;     // Abstand im Startgitter
    float gravity = 1200.f;          // px/s^2
    float stiffness = 20000.f;       // k: Druck bei Dichteabweichung
    float nearStiffness = 30000.f;   // k_near: verhindert Verklumpen
    float restDensityScale = 1.0f;   // Ruhedichte relativ zur Dichte des Startgitters
    float viscositySigma = 8.f;      // lineare Viskositaet (1/s)
    float viscosityBeta = 0.05f;     // quadratische Viskositaet (1/px)
    float wallMargin = 2.f;          // Abstand der Partikel zu den Waenden
    float maxSpeed = 4000.f;         // Sicherheitsbegrenzung
};

// Kugel, die vom Mauszeiger gesteuert wird.
struct Ball {
    Vec2 position;
    float radius = 40.f;
    bool active = true;
};

// Partikelbasierte Fluessigkeit nach "Particle-based Viscoelastic Fluid Simulation"
// (Clavet et al. 2005): Double Density Relaxation + Viskositaetsimpulse.
// Stabil, einfach und gut fuer Echtzeit geeignet. Kann spaeter durch PBF/SPH ersetzt werden,
// ohne dass sich die Schnittstelle zur App aendert.
class Simulation {
public:
    Simulation(const SimParams& params, const Tank& tank, float worldWidth, float worldHeight);

    void reset();

    // Ein Zeitschritt. Die Kugel bewegt sich dabei von ballFrom nach ballTo.
    void step(float dt, const Ball& ballFrom, const Ball& ballTo);

    const std::vector<Vec2>& positions() const { return m_pos; }
    const std::vector<Vec2>& velocities() const { return m_vel; }
    const SimParams& params() const { return m_params; }
    const Tank& tank() const { return m_tank; }
    float restDensity() const { return m_restDensity; }

    // Diagnose (wird beim letzten step() berechnet)
    float averageDensity() const { return m_avgDensity; }

private:
    void applyGravity(float dt);
    void applyViscosity(float dt);
    void predictPositions(float dt);
    void relaxDensity(float dt);
    void collideBall(const Ball& ball);
    void enforceBounds();
    void updateVelocities(float dt);
    float computeLatticeDensity() const;

    SimParams m_params;
    Tank m_tank;
    float m_worldWidth;
    float m_worldHeight;
    float m_restDensity = 0.f;
    float m_avgDensity = 0.f;

    std::vector<Vec2> m_pos;
    std::vector<Vec2> m_prev;
    std::vector<Vec2> m_vel;
    SpatialGrid m_grid;
};
