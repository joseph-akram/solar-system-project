// planets.hpp - catalogue of the planets shown in the simulation.
//
// Two kinds of values live here:
//   * Visual parameters (radius, distance, speed, ...) are stylised so the whole
//     system fits on screen. They are not to scale.
//   * Reference data (diameter, orbital period, description) are standard
//     published figures, rounded for display.
//
// This header has no OpenGL dependency, so it can be unit-tested on its own.

#pragma once

#include <vector>

struct Rgb {
    float r, g, b;
};

struct PlanetInfo {
    const char* name;

    // Visual parameters (scene units)
    float radius;
    float distance;            // orbital radius around the Sun
    float speed;               // orbital speed multiplier (higher = faster)
    float tilt;                // axial tilt in degrees
    float spinSpeed;           // self-rotation speed multiplier
    bool hasRings;
    bool hasMoon;
    Rgb atmosphere;            // colour of the atmospheric halo
    Rgb specular;
    float shininess;
    float atmosphereDensity;   // 0 = no halo

    // Reference data (real-world values)
    double diameterKm;
    double orbitalPeriodDays;  // sidereal period
    const char* description;
};

// Planets ordered by distance from the Sun.
inline const std::vector<PlanetInfo>& planetCatalog() {
    static const std::vector<PlanetInfo> catalog = {
        {"Mercury", 0.42f, 5.0f, 4.50f, 0.0f, 8.0f, false, false,
         {0.65f, 0.55f, 0.48f}, {0.30f, 0.30f, 0.30f}, 30.0f, 0.0f,
         4879.0, 87.97,
         "Smallest planet and the closest one to the Sun."},

        {"Venus", 0.52f, 7.0f, 3.20f, 3.0f, 6.5f, false, false,
         {0.85f, 0.70f, 0.50f}, {0.60f, 0.50f, 0.30f}, 40.0f, 0.4f,
         12104.0, 224.70,
         "The hottest planet, under a thick CO2 atmosphere."},

        {"Earth", 0.56f, 9.0f, 2.80f, 23.5f, 8.0f, false, true,
         {0.20f, 0.50f, 0.90f}, {0.30f, 0.50f, 0.80f}, 60.0f, 0.3f,
         12742.0, 365.26,
         "The only world known to harbour life."},

        {"Mars", 0.51f, 11.0f, 2.20f, 25.0f, 7.0f, false, false,
         {0.80f, 0.40f, 0.25f}, {0.50f, 0.30f, 0.20f}, 35.0f, 0.1f,
         6779.0, 686.98,
         "Red desert world with the tallest known volcano."},

        {"Jupiter", 1.15f, 14.0f, 1.30f, 3.0f, 5.5f, false, false,
         {0.70f, 0.60f, 0.45f}, {0.80f, 0.70f, 0.50f}, 70.0f, 0.0f,
         139820.0, 4332.59,
         "Largest planet; its Great Red Spot is wider than Earth."},

        {"Saturn", 0.98f, 17.0f, 1.00f, 27.0f, 5.0f, true, false,
         {0.78f, 0.72f, 0.55f}, {0.70f, 0.60f, 0.50f}, 65.0f, 0.0f,
         116460.0, 10759.22,
         "Famous for its bright ring system; less dense than water."},

        {"Uranus", 0.82f, 20.0f, 0.70f, 98.0f, 4.5f, false, false,
         {0.55f, 0.80f, 0.85f}, {0.50f, 0.70f, 0.80f}, 50.0f, 0.2f,
         50724.0, 30688.5,
         "An ice giant that rotates on its side."},

        {"Neptune", 0.81f, 23.0f, 0.50f, 28.0f, 4.0f, false, false,
         {0.25f, 0.45f, 0.85f}, {0.30f, 0.50f, 0.80f}, 55.0f, 0.15f,
         49244.0, 60182.0,
         "The windiest planet, with winds above 2,000 km/h."},
    };
    return catalog;
}
