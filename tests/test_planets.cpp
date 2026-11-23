// Unit tests for the planet catalogue. No OpenGL is needed to run them.

#include "../src/planets.hpp"

#include <cstdio>
#include <set>
#include <string>

namespace {

int failures = 0;

void check(bool condition, const char* expression, int line) {
    if (!condition) {
        std::fprintf(stderr, "FAILED (line %d): %s\n", line, expression);
        ++failures;
    }
}

#define CHECK(cond) check((cond), #cond, __LINE__)

// Index of a planet by name, or -1 if it is not in the catalogue.
int indexOf(const std::vector<PlanetInfo>& catalog, const std::string& name) {
    for (std::size_t i = 0; i < catalog.size(); ++i) {
        if (name == catalog[i].name) return static_cast<int>(i);
    }
    return -1;
}

}  // namespace

int main() {
    const std::vector<PlanetInfo>& catalog = planetCatalog();

    CHECK(catalog.size() == 8);

    std::set<std::string> names;
    for (std::size_t i = 0; i < catalog.size(); ++i) {
        const PlanetInfo& p = catalog[i];
        CHECK(names.insert(p.name).second);            // names are unique
        CHECK(p.radius > 0.0f);
        CHECK(p.distance > 0.0f);
        CHECK(p.speed > 0.0f);
        CHECK(p.diameterKm > 0.0);
        CHECK(p.orbitalPeriodDays > 0.0);
        CHECK(p.description != nullptr && p.description[0] != '\0');
        CHECK(p.atmosphereDensity >= 0.0f && p.atmosphereDensity <= 1.0f);

        if (i > 0) {
            const PlanetInfo& inner = catalog[i - 1];
            // Ordered by distance from the Sun.
            CHECK(p.distance > inner.distance);
            // Farther planets move more slowly, in both the visual model and real data.
            CHECK(p.speed < inner.speed);
            CHECK(p.orbitalPeriodDays > inner.orbitalPeriodDays);
        }
    }

    const int earth = indexOf(catalog, "Earth");
    const int saturn = indexOf(catalog, "Saturn");
    CHECK(earth >= 0);
    CHECK(saturn >= 0);
    if (earth >= 0) CHECK(catalog[earth].hasMoon);
    if (saturn >= 0) CHECK(catalog[saturn].hasRings);

    // Spot-check a few reference values against the published figures.
    if (earth >= 0) {
        CHECK(catalog[earth].diameterKm > 12700.0 && catalog[earth].diameterKm < 12800.0);
        CHECK(catalog[earth].orbitalPeriodDays > 365.0 && catalog[earth].orbitalPeriodDays < 366.0);
    }

    if (failures == 0) {
        std::printf("All planet catalogue checks passed (%zu planets).\n", catalog.size());
        return 0;
    }
    std::fprintf(stderr, "%d check(s) failed.\n", failures);
    return 1;
}
