#pragma once

// Einstellungen der Anwendung (Fenster, Darstellung, Zeitschritt).
// Physikalische Parameter liegen in sim/Simulation.hpp (SimParams).
namespace config {

inline constexpr unsigned WindowWidth = 1280;
inline constexpr unsigned WindowHeight = 720;
inline constexpr const char* WindowTitle = "2D Wassersimulation";

// Becken (Pixel)
inline constexpr float TankMarginSide = 60.f;
inline constexpr float TankMarginBottom = 40.f;
inline constexpr float TankWallThickness = 6.f;

// Fester Simulationszeitschritt und Obergrenze an Schritten pro Frame
inline constexpr float FixedDt = 1.f / 120.f;
inline constexpr int MaxStepsPerFrame = 4;

// Darstellung
inline constexpr float ParticleSize = 3.f;        // Kantenlaenge eines Partikel-Punktes
inline constexpr float SpeedForFullColor = 700.f; // ab dieser Geschwindigkeit ganz hell

// Maus-Kugel
inline constexpr float BallRadiusDefault = 40.f;
inline constexpr float BallRadiusMin = 10.f;
inline constexpr float BallRadiusMax = 150.f;

} // namespace config
