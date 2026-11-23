/*
 * 3D Solar System - an interactive, textured model of the Solar System.
 *
 * Rendering uses the fixed-function OpenGL pipeline with FreeGLUT (GLUT on macOS).
 * Planet reference data lives in planets.hpp, which has no OpenGL dependency.
 */

#ifdef __APPLE__
#include <GLUT/glut.h>
#include <OpenGL/gl.h>
#include <OpenGL/glu.h>
#else
#include <GL/freeglut.h>
#include <GL/gl.h>
#include <GL/glu.h>
#endif

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#define STB_IMAGE_IMPLEMENTATION
#include "../third_party/stb_image.h"

#include "planets.hpp"

namespace {

// ---------------------------------------------------------------------------
// Constants
// ---------------------------------------------------------------------------

constexpr float kPi = 3.14159265358979323846f;
constexpr float kTimeStep = 0.02f;       // simulation time per frame at 1x speed
constexpr int kFrameMs = 16;             // timer period (about 60 FPS)
constexpr float kDefaultDistance = 45.0f;
constexpr float kDefaultPitch = 25.0f;
constexpr float kMinDistance = 2.0f;
constexpr float kMaxDistance = 90.0f;
constexpr float kMinSpeed = 0.2f;
constexpr float kMaxSpeed = 4.0f;
constexpr unsigned kRandomSeed = 12345u; // fixed seed: the starfield and belt are reproducible
constexpr int kStarCount = 4500;
constexpr int kAsteroidCount = 1200;
constexpr float kBeltInner = 12.5f;      // between Mars (11) and Jupiter (14)
constexpr float kBeltOuter = 13.4f;
constexpr float kBeltSpeedConstant = 68.1f;  // Kepler-like: speed ~ r^-1.5
constexpr float kMoonOrbitRadius = 1.35f;

const GLfloat kLightPos[] = {0.0f, 0.0f, 0.0f, 1.0f};
const GLfloat kLightAmbient[] = {0.20f, 0.20f, 0.25f, 1.0f};
const GLfloat kLightDiffuse[] = {1.00f, 0.95f, 0.85f, 1.0f};
const GLfloat kLightSpecular[] = {1.00f, 1.00f, 1.00f, 1.0f};
const GLfloat kBackLightPos[] = {-20.0f, 10.0f, -20.0f, 1.0f};
const GLfloat kBackLightDiffuse[] = {0.30f, 0.30f, 0.50f, 1.0f};

// ---------------------------------------------------------------------------
// Application state
// ---------------------------------------------------------------------------

struct Star {
    float x, y, z;
    float brightness;
    int colorType;  // 0..99: mostly white, some blue-ish and some orange
};

struct Asteroid {
    float radius;
    float angle;
    float speed;
    float height;
    float brightness;
};

struct Planet {
    PlanetInfo info;
    GLuint textureId = 0;
};

struct Camera {
    float yaw = 0.0f;                 // degrees around the Y axis
    float pitch = kDefaultPitch;      // degrees above the orbital plane
    float distance = kDefaultDistance;
    float panX = 0.0f;                // pan offset relative to the focus target
    float panY = 0.0f;
    int focus = -1;                   // followed planet index, or -1 for the free view
};

struct AppState {
    Camera camera;
    std::vector<Star> stars;
    std::vector<Asteroid> asteroids;
    std::vector<Planet> planets;

    GLUquadric* quadric = nullptr;
    GLuint sunTexture = 0;
    GLuint moonTexture = 0;
    GLuint ringTexture = 0;

    float simTime = 0.0f;     // simulation clock; advances with the speed setting
    float visualTime = 0.0f;  // always advances; drives the star twinkle
    float speed = 1.0f;
    bool running = true;
    bool showLabels = true;
    bool showOrbits = true;
    bool showHelp = false;

    bool dragLeft = false;
    bool dragRight = false;
    int lastX = 0;
    int lastY = 0;
};

AppState app;
std::mt19937 rng(kRandomSeed);

// ---------------------------------------------------------------------------
// Small helpers
// ---------------------------------------------------------------------------

float clampf(float v, float lo, float hi) {
    // Parenthesised so Windows' min/max macros (pulled in by freeglut) cannot expand here.
    return (std::max)(lo, (std::min)(v, hi));
}

float randomRange(float lo, float hi) {
    std::uniform_real_distribution<float> dist(lo, hi);
    return dist(rng);
}

void drawString(float x, float y, void* font, const std::string& text) {
    glRasterPos2f(x, y);
    for (char c : text) glutBitmapCharacter(font, c);
}

void drawString3D(float x, float y, float z, void* font, const std::string& text) {
    glRasterPos3f(x, y, z);
    for (char c : text) glutBitmapCharacter(font, c);
}

// "139820" -> "139,820"
std::string withThousands(long long value) {
    std::string s = std::to_string(value);
    for (int i = static_cast<int>(s.size()) - 3; i > 0; i -= 3) {
        s.insert(static_cast<std::size_t>(i), ",");
    }
    return s;
}

// Shows days for short periods and years for long ones.
std::string formatPeriod(double days) {
    char buf[64];
    if (days < 1000.0) {
        std::snprintf(buf, sizeof(buf), "%.2f days", days);
    } else {
        std::snprintf(buf, sizeof(buf), "%.2f years", days / 365.25);
    }
    return buf;
}

// ---------------------------------------------------------------------------
// Textures
// ---------------------------------------------------------------------------

GLuint makeTexture(int w, int h, GLenum format, const unsigned char* pixels) {
    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    // Image rows are tightly packed; OpenGL expects 4-byte row alignment by default.
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(format), w, h, 0, format,
                 GL_UNSIGNED_BYTE, pixels);
    glBindTexture(GL_TEXTURE_2D, 0);
    return tex;
}

unsigned char toByte(float v) {
    return static_cast<unsigned char>(clampf(v, 0.0f, 1.0f) * 255.0f);
}

// Procedural colour used when a texture file is missing.
void fallbackColour(const std::string& name, float u, float v, float dist,
                    float& r, float& g, float& b) {
    if (name == "Sun") {
        const float core = 1.0f - dist;
        const float wave = 0.5f + 0.5f * std::sin((u * 20.0f + v * 14.0f) * 2.0f * kPi);
        const float t = clampf(core * 0.75f + wave * 0.25f, 0.0f, 1.0f);
        r = 1.00f * t + 0.12f * (1.0f - t);
        g = 0.75f * t + 0.10f * (1.0f - t);
        b = 0.20f * t + 0.04f * (1.0f - t);
    } else if (name == "Earth") {
        const float mix = 0.5f + 0.5f * std::sin(u * 20.0f) * std::cos(v * 14.0f);
        const float rr = 0.15f * (1.0f - mix) + 0.12f * mix;
        const float gg = 0.30f * (1.0f - mix) + 0.55f * mix;
        const float bb = 0.55f * (1.0f - mix) + 0.95f * mix;
        r = rr * (1.0f - dist) + 0.10f * dist;
        g = gg * (1.0f - dist) + 0.10f * dist;
        b = bb * (1.0f - dist) + 0.12f * dist;
    } else if (name == "Moon") {
        const float c = 0.5f + 0.5f * std::sin(u * 24.0f + v * 19.0f);
        const float t = 0.8f * (1.0f - dist) + 0.2f * c;
        r = g = b = 0.75f * t + 0.18f * (1.0f - t);
    } else {
        r = g = b = 1.0f - dist;
    }
}

GLuint createFallbackTexture(const std::string& name, bool alpha) {
    constexpr int w = 512;
    constexpr int h = 512;

    if (!alpha) {
        std::vector<unsigned char> data(static_cast<std::size_t>(w) * h * 3);
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                const float u = x / float(w - 1);
                const float v = y / float(h - 1);
                const float dx = u - 0.5f;
                const float dy = v - 0.5f;
                const float dist = clampf(std::sqrt(dx * dx + dy * dy) / 0.7071f, 0.0f, 1.0f);
                float r = 0.0f, g = 0.0f, b = 0.0f;
                fallbackColour(name, u, v, dist, r, g, b);
                const std::size_t i = (static_cast<std::size_t>(y) * w + x) * 3;
                data[i + 0] = toByte(r);
                data[i + 1] = toByte(g);
                data[i + 2] = toByte(b);
            }
        }
        return makeTexture(w, h, GL_RGB, data.data());
    }

    // Alpha texture: a banded ring pattern (used for Saturn's rings).
    std::vector<unsigned char> data(static_cast<std::size_t>(w) * h * 4, 0);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const float u = x / float(w - 1);
            const float v = y / float(h - 1);
            const float dist = std::sqrt((u - 0.5f) * (u - 0.5f) + (v - 0.5f) * (v - 0.5f));
            if (name == "SaturnRings" && dist > 0.22f && dist < 0.48f) {
                const float band = 0.5f + 0.5f * std::sin(dist * 140.0f + u * 12.0f);
                const std::size_t i = (static_cast<std::size_t>(y) * w + x) * 4;
                data[i + 0] = toByte(0.82f * band);
                data[i + 1] = toByte(0.74f * band);
                data[i + 2] = toByte(0.62f * band);
                data[i + 3] = toByte(0.8f * band);
            }
        }
    }
    return makeTexture(w, h, GL_RGBA, data.data());
}

GLuint loadTextureOrFallback(const std::string& path, const std::string& fallbackName,
                             bool alpha = false) {
    int w = 0, h = 0, channels = 0;
    stbi_set_flip_vertically_on_load(1);
    unsigned char* pixels =
        stbi_load(path.c_str(), &w, &h, &channels, alpha ? STBI_rgb_alpha : STBI_rgb);
    if (!pixels) {
        std::cerr << "Warning: missing texture " << path << " (using a generated "
                  << fallbackName << " texture)\n";
        return createFallbackTexture(fallbackName, alpha);
    }
    const GLuint tex = makeTexture(w, h, alpha ? GL_RGBA : GL_RGB, pixels);
    stbi_image_free(pixels);
    return tex;
}

void deleteTexture(GLuint& tex) {
    if (tex) {
        glDeleteTextures(1, &tex);
        tex = 0;
    }
}

// ---------------------------------------------------------------------------
// Scene setup
// ---------------------------------------------------------------------------

void initStars() {
    app.stars.clear();
    app.stars.reserve(kStarCount);
    for (int i = 0; i < kStarCount; ++i) {
        const float radius = randomRange(100.0f, 180.0f);
        const float theta = randomRange(0.0f, 2.0f * kPi);
        const float phi = randomRange(0.0f, 2.0f * kPi);
        Star s;
        s.x = radius * std::sin(theta) * std::cos(phi);
        s.y = radius * std::sin(theta) * std::sin(phi) * 0.5f;
        s.z = radius * std::cos(theta);
        s.brightness = randomRange(0.4f, 1.0f);
        s.colorType = static_cast<int>(randomRange(0.0f, 100.0f));
        app.stars.push_back(s);
    }
}

void initAsteroids() {
    app.asteroids.clear();
    app.asteroids.reserve(kAsteroidCount);
    for (int i = 0; i < kAsteroidCount; ++i) {
        Asteroid a;
        a.radius = randomRange(kBeltInner, kBeltOuter);
        a.angle = randomRange(0.0f, 2.0f * kPi);
        a.speed = kBeltSpeedConstant * std::pow(a.radius, -1.5f);
        a.height = randomRange(-0.08f, 0.08f);
        a.brightness = randomRange(0.4f, 1.0f);
        app.asteroids.push_back(a);
    }
}

void initPlanets() {
    app.planets.clear();
    for (const PlanetInfo& info : planetCatalog()) {
        Planet p;
        p.info = info;
        app.planets.push_back(p);
    }
}

void initOpenGL() {
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);
    glEnable(GL_NORMALIZE);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);
    glShadeModel(GL_SMOOTH);
    glClearColor(0.0f, 0.0f, 0.05f, 1.0f);

    // Light positions are transformed by the current model-view matrix, so set them
    // before any camera transform is applied: this places the Sun's light at the origin.
    glLightfv(GL_LIGHT0, GL_POSITION, kLightPos);
    glLightfv(GL_LIGHT0, GL_AMBIENT, kLightAmbient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, kLightDiffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, kLightSpecular);
    glLightfv(GL_LIGHT1, GL_POSITION, kBackLightPos);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, kBackLightDiffuse);

    app.quadric = gluNewQuadric();
    gluQuadricNormals(app.quadric, GLU_SMOOTH);
    gluQuadricTexture(app.quadric, GL_TRUE);

    initStars();
    initAsteroids();
}

void loadAllTextures() {
    app.sunTexture = loadTextureOrFallback("textures/sun.jpg", "Sun");
    app.moonTexture = loadTextureOrFallback("textures/moon.jpg", "Moon");
    app.ringTexture = loadTextureOrFallback("textures/saturn_rings.png", "SaturnRings", true);

    for (Planet& p : app.planets) {
        std::string file = p.info.name;
        std::transform(file.begin(), file.end(), file.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        p.textureId = loadTextureOrFallback("textures/" + file + ".jpg", p.info.name);
    }
}

void cleanup() {
    if (app.quadric) {
        gluDeleteQuadric(app.quadric);
        app.quadric = nullptr;
    }
    deleteTexture(app.sunTexture);
    deleteTexture(app.moonTexture);
    deleteTexture(app.ringTexture);
    for (Planet& p : app.planets) deleteTexture(p.textureId);
}

// ---------------------------------------------------------------------------
// Drawing: scene
// ---------------------------------------------------------------------------

// Position of a planet on its orbit (the orbits lie in the XZ plane).
void planetPosition(const Planet& p, float& x, float& z) {
    const float angle = app.simTime * p.info.speed;
    x = p.info.distance * std::cos(angle);
    z = p.info.distance * std::sin(angle);
}

void drawStars() {
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glPointSize(2.0f);
    glBegin(GL_POINTS);
    for (const Star& s : app.stars) {
        const float twinkle = 0.7f + 0.3f * std::sin(app.visualTime * s.brightness * 3.0f + s.x);
        const float b = s.brightness * twinkle;
        if (s.colorType > 97) {
            glColor3f(b, b * 0.6f, b * 0.4f);
        } else if (s.colorType > 94) {
            glColor3f(b * 0.5f, b * 0.7f, b);
        } else {
            glColor3f(b, b, b);
        }
        glVertex3f(s.x, s.y, s.z);
    }
    glEnd();
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}

void drawAsteroids() {
    glDisable(GL_LIGHTING);
    glPointSize(2.0f);
    glBegin(GL_POINTS);
    for (const Asteroid& a : app.asteroids) {
        const float angle = a.angle + app.simTime * a.speed;
        glColor3f(0.55f * a.brightness, 0.50f * a.brightness, 0.45f * a.brightness);
        glVertex3f(a.radius * std::cos(angle), a.height, a.radius * std::sin(angle));
    }
    glEnd();
    glEnable(GL_LIGHTING);
}

// Textured sphere. gluSphere puts its poles on the Z axis, so it is rotated so the poles
// point along +Y: the same axis the planets tilt and spin around.
void drawTexturedSphere(GLUquadric* q, float radius, GLuint tex, bool emissive = false) {
    glPushMatrix();
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    // With GL_COLOR_MATERIAL enabled the current colour acts as the material colour, so
    // use white to let the texture show its real colours.
    glColor3f(1.0f, 1.0f, 1.0f);
    glScalef(radius, radius, radius);

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    if (emissive) {
        const GLfloat emission[] = {1.0f, 0.8f, 0.3f, 1.0f};
        glMaterialfv(GL_FRONT, GL_EMISSION, emission);
    }
    gluSphere(q, 1.0, 96, 96);
    if (emissive) {
        const GLfloat none[] = {0.0f, 0.0f, 0.0f, 1.0f};
        glMaterialfv(GL_FRONT, GL_EMISSION, none);
    }

    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
    glPopMatrix();
}

void drawOrbit(float radius) {
    glDisable(GL_LIGHTING);
    glColor4f(0.55f, 0.55f, 0.75f, 0.35f);
    glLineWidth(1.0f);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 360; i += 2) {
        const float a = i * kPi / 180.0f;
        glVertex3f(radius * std::cos(a), 0.0f, radius * std::sin(a));
    }
    glEnd();
    glEnable(GL_LIGHTING);
}

void drawPlanetLabel(const char* name, float x, float y, float z) {
    if (!app.showLabels) return;
    const std::string text(name);
    glDisable(GL_LIGHTING);
    // Labels are drawn without the depth test so the translucent Sun glow never hides them.
    glDisable(GL_DEPTH_TEST);
    glColor3f(0.95f, 0.95f, 0.70f);
    drawString3D(x - static_cast<float>(text.size()) * 0.12f, y + 0.8f, z,
                 GLUT_BITMAP_HELVETICA_12, text);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}

void drawMoon(float earthX, float earthZ, float angle) {
    const float moonX = earthX + kMoonOrbitRadius * std::cos(angle);
    const float moonZ = earthZ + kMoonOrbitRadius * std::sin(angle);

    if (app.showOrbits) {
        glDisable(GL_LIGHTING);
        glColor4f(0.5f, 0.5f, 0.6f, 0.25f);
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 360; i += 10) {
            const float a = i * kPi / 180.0f;
            glVertex3f(earthX + kMoonOrbitRadius * std::cos(a), 0.0f,
                       earthZ + kMoonOrbitRadius * std::sin(a));
        }
        glEnd();
        glEnable(GL_LIGHTING);
    }

    glPushMatrix();
    glTranslatef(moonX, 0.12f, moonZ);
    drawTexturedSphere(app.quadric, 0.18f, app.moonTexture);
    glPopMatrix();
}

void drawSaturnRings(float planetRadius) {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // The ring vertices lie in the planet's equatorial (XZ) plane. The planet's tilt is
    // applied by the caller, so the rings need no extra rotation.
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, app.ringTexture);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    const float innerR = planetRadius * 1.18f;
    const float outerR = planetRadius * 2.05f;
    glColor4f(1.0f, 1.0f, 1.0f, 0.95f);
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= 360; i += 4) {
        const float a = i * kPi / 180.0f;
        const float ca = std::cos(a);
        const float sa = std::sin(a);
        const float u = i / 360.0f;
        glTexCoord2f(u, 0.0f);
        glVertex3f(innerR * ca, 0.0f, innerR * sa);
        glTexCoord2f(u, 1.0f);
        glVertex3f(outerR * ca, 0.0f, outerR * sa);
    }
    glEnd();

    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

void drawAtmosphere(const PlanetInfo& p) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_LIGHTING);
    glColor4f(p.atmosphere.r, p.atmosphere.g, p.atmosphere.b, p.atmosphereDensity * 0.18f);
    glPushMatrix();
    glScalef(p.radius * 1.07f, p.radius * 1.07f, p.radius * 1.07f);
    gluSphere(app.quadric, 1.0, 48, 48);
    glPopMatrix();
    glEnable(GL_LIGHTING);
    glDisable(GL_BLEND);
}

void drawSun() {
    glPushMatrix();
    drawTexturedSphere(app.quadric, 3.2f, app.sunTexture, true);
    glPopMatrix();

    // The glow is additive and must not write to the depth buffer, so planets behind it
    // stay visible.
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    for (int i = 0; i < 5; ++i) {
        const float scale = 3.4f + i * 0.35f;
        const float alpha = 0.12f - i * 0.015f;
        glColor4f(1.0f, 0.55f, 0.15f, alpha);
        glPushMatrix();
        glScalef(scale, scale, scale);
        gluSphere(app.quadric, 1.0, 28, 28);
        glPopMatrix();
    }
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

void drawPlanet(const Planet& p) {
    float x = 0.0f, z = 0.0f;
    planetPosition(p, x, z);
    if (app.showOrbits) drawOrbit(p.info.distance);

    glPushMatrix();
    glTranslatef(x, 0.0f, z);
    glRotatef(p.info.tilt, 1.0f, 0.0f, 0.0f);
    glRotatef(app.simTime * p.info.spinSpeed * 15.0f, 0.0f, 1.0f, 0.0f);

    // Diffuse and ambient come from glColor (GL_COLOR_MATERIAL); only specular is set here.
    const GLfloat specular[] = {p.info.specular.r, p.info.specular.g, p.info.specular.b, 1.0f};
    const GLfloat shininess[] = {p.info.shininess};
    glMaterialfv(GL_FRONT, GL_SPECULAR, specular);
    glMaterialfv(GL_FRONT, GL_SHININESS, shininess);

    drawTexturedSphere(app.quadric, p.info.radius, p.textureId);
    if (p.info.atmosphereDensity > 0.0f) drawAtmosphere(p.info);
    if (p.info.hasRings) drawSaturnRings(p.info.radius);
    glPopMatrix();

    drawPlanetLabel(p.info.name, x, p.info.radius, z);
    if (p.info.hasMoon) drawMoon(x, z, app.simTime * 8.0f);
}

// ---------------------------------------------------------------------------
// Drawing: overlay (HUD)
// ---------------------------------------------------------------------------

void beginOverlay(int& w, int& h) {
    w = glutGet(GLUT_WINDOW_WIDTH);
    h = glutGet(GLUT_WINDOW_HEIGHT);
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, w, 0, h);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
}

void endOverlay() {
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}

void fillRect(float x, float y, float w, float h) {
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}

void drawHelp(int h) {
    static const char* const lines[] = {
        "Mouse : left drag rotate  |  right drag pan  |  wheel zoom",
        "Keys  : arrows pan  |  W/S or PgUp/PgDn zoom  |  Home reset view",
        "        1-8 follow a planet  |  0 free view  |  Esc quit",
        "        Space pause  |  +/- speed  |  R reset  |  L labels  |  O orbits  |  H help",
    };
    float y = static_cast<float>(h - 62);
    for (const char* line : lines) {
        drawString(10.0f, y, GLUT_BITMAP_HELVETICA_10, line);
        y -= 15.0f;
    }
}

void drawInfoPanel(const PlanetInfo& p) {
    const float x = 10.0f, y = 10.0f, width = 430.0f, height = 118.0f;
    glColor4f(0.0f, 0.0f, 0.06f, 0.78f);
    fillRect(x, y, width, height);

    glColor3f(0.95f, 0.95f, 0.70f);
    drawString(x + 12.0f, y + height - 26.0f, GLUT_BITMAP_HELVETICA_18, p.name);
    glColor3f(0.90f, 0.90f, 0.90f);
    drawString(x + 12.0f, y + height - 48.0f, GLUT_BITMAP_HELVETICA_10, p.description);
    drawString(x + 12.0f, y + height - 68.0f, GLUT_BITMAP_HELVETICA_12,
               "Diameter: " + withThousands(std::llround(p.diameterKm)) + " km");
    drawString(x + 12.0f, y + height - 88.0f, GLUT_BITMAP_HELVETICA_12,
               "Orbital period: " + formatPeriod(p.orbitalPeriodDays));
    glColor3f(0.55f, 0.55f, 0.65f);
    drawString(x + 12.0f, y + 10.0f, GLUT_BITMAP_HELVETICA_10,
               "Sizes and distances are not to scale.");
}

void drawHUD() {
    int w = 0, h = 0;
    beginOverlay(w, h);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Translucent backdrop so the text stays readable over bright planets.
    const float panelHeight = app.showHelp ? 124.0f : 72.0f;
    glColor4f(0.0f, 0.0f, 0.06f, 0.6f);
    fillRect(4.0f, h - panelHeight, 590.0f, panelHeight);

    glColor3f(1.0f, 1.0f, 1.0f);
    drawString(10.0f, h - 25.0f, GLUT_BITMAP_HELVETICA_12, "3D SOLAR SYSTEM");

    char status[160];
    std::snprintf(status, sizeof(status), "Speed x%.1f   Status: %s   Labels: %s   Orbits: %s",
                  app.speed, app.running ? "running" : "paused",
                  app.showLabels ? "on" : "off", app.showOrbits ? "on" : "off");
    drawString(10.0f, h - 45.0f, GLUT_BITMAP_HELVETICA_10, status);

    if (app.showHelp) {
        drawHelp(h);
    } else {
        drawString(10.0f, h - 62.0f, GLUT_BITMAP_HELVETICA_10, "Press H for controls");
    }

    if (app.camera.focus >= 0) {
        drawInfoPanel(app.planets[static_cast<std::size_t>(app.camera.focus)].info);
    }

    glDisable(GL_BLEND);
    endOverlay();
}

// ---------------------------------------------------------------------------
// Camera
// ---------------------------------------------------------------------------

// Point the camera looks at: the followed planet (if any) plus the pan offset.
void cameraTarget(float& tx, float& ty, float& tz) {
    tx = 0.0f;
    ty = 0.0f;
    tz = 0.0f;
    if (app.camera.focus >= 0) {
        float x = 0.0f, z = 0.0f;
        planetPosition(app.planets[static_cast<std::size_t>(app.camera.focus)], x, z);
        tx = x;
        tz = z;
    }
    tx += app.camera.panX;
    ty += app.camera.panY;
}

void applyCamera() {
    const float yawRad = app.camera.yaw * kPi / 180.0f;
    const float pitchRad = app.camera.pitch * kPi / 180.0f;
    float tx = 0.0f, ty = 0.0f, tz = 0.0f;
    cameraTarget(tx, ty, tz);

    const float d = app.camera.distance;
    const float ex = tx + d * std::sin(yawRad) * std::cos(pitchRad);
    const float ey = ty + d * std::sin(pitchRad);
    const float ez = tz + d * std::cos(yawRad) * std::cos(pitchRad);
    gluLookAt(ex, ey, ez, tx, ty, tz, 0.0f, 1.0f, 0.0f);
}

void zoomBy(float delta) {
    app.camera.distance = clampf(app.camera.distance + delta, kMinDistance, kMaxDistance);
}

void focusPlanet(int index) {
    if (index < 0 || index >= static_cast<int>(app.planets.size())) return;
    // Frame the planet relative to its size, so small and large planets both fit.
    app.camera.focus = index;
    app.camera.panX = 0.0f;
    app.camera.panY = 0.0f;
    app.camera.distance = app.planets[static_cast<std::size_t>(index)].info.radius * 6.0f + 1.5f;
}

void resetCamera() {
    app.camera = Camera{};
}

// ---------------------------------------------------------------------------
// GLUT callbacks
// ---------------------------------------------------------------------------

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();
    applyCamera();

    drawStars();
    drawSun();
    drawAsteroids();
    for (const Planet& p : app.planets) drawPlanet(p);

    drawHUD();
    glutSwapBuffers();
}

void update(int) {
    if (app.running) app.simTime += kTimeStep * app.speed;
    app.visualTime += kTimeStep;
    glutPostRedisplay();
    glutTimerFunc(kFrameMs, update, 0);
}

void reshape(int w, int h) {
    if (h == 0) h = 1;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, static_cast<double>(w) / static_cast<double>(h), 1.0, 250.0);
    glMatrixMode(GL_MODELVIEW);
}

void keyboard(unsigned char key, int, int) {
    switch (key) {
    case 27:  // Esc
        cleanup();
        std::exit(0);
    case ' ': app.running = !app.running; break;
    case 'l': case 'L': app.showLabels = !app.showLabels; break;
    case 'o': case 'O': app.showOrbits = !app.showOrbits; break;
    case 'h': case 'H': app.showHelp = !app.showHelp; break;
    case 'w': case 'W': zoomBy(-2.0f); break;
    case 's': case 'S': zoomBy(2.0f); break;
    case 'r': case 'R':
        resetCamera();
        app.speed = 1.0f;
        break;
    case '+': case '=':
        app.speed = clampf(app.speed + 0.2f, kMinSpeed, kMaxSpeed);
        break;
    case '-': case '_':
        app.speed = clampf(app.speed - 0.2f, kMinSpeed, kMaxSpeed);
        break;
    case '0':
        app.camera.focus = -1;
        app.camera.panX = 0.0f;
        app.camera.panY = 0.0f;
        break;
    case '1': case '2': case '3': case '4':
    case '5': case '6': case '7': case '8':
        focusPlanet(key - '1');
        break;
    default:
        break;
    }
    glutPostRedisplay();
}

void specialKeys(int key, int, int) {
    const float step = app.camera.distance * 0.04f;
    switch (key) {
    case GLUT_KEY_LEFT:      app.camera.panX -= step; break;
    case GLUT_KEY_RIGHT:     app.camera.panX += step; break;
    case GLUT_KEY_UP:        app.camera.panY += step; break;
    case GLUT_KEY_DOWN:      app.camera.panY -= step; break;
    case GLUT_KEY_PAGE_UP:   zoomBy(-2.0f); break;
    case GLUT_KEY_PAGE_DOWN: zoomBy(2.0f); break;
    case GLUT_KEY_HOME:      resetCamera(); break;
    default:                 break;
    }
    glutPostRedisplay();
}

void mouse(int button, int state, int x, int y) {
    const bool down = (state == GLUT_DOWN);
    if (button == GLUT_LEFT_BUTTON) app.dragLeft = down;
    if (button == GLUT_RIGHT_BUTTON) app.dragRight = down;
    app.lastX = x;
    app.lastY = y;
}

#if !defined(__APPLE__)
// GLUT on macOS does not provide a wheel callback, so the wheel is FreeGLUT-only.
void mouseWheel(int /*wheel*/, int direction, int /*x*/, int /*y*/) {
    zoomBy(direction > 0 ? -2.5f : 2.5f);
    glutPostRedisplay();
}
#endif

void mouseMotion(int x, int y) {
    const int dx = x - app.lastX;
    const int dy = y - app.lastY;
    app.lastX = x;
    app.lastY = y;

    if (app.dragLeft) {
        app.camera.yaw += dx * 0.5f;
        app.camera.pitch = clampf(app.camera.pitch + dy * 0.3f, -80.0f, 80.0f);
    }
    if (app.dragRight) {
        const float s = app.camera.distance * 0.0015f;
        app.camera.panX += dx * s;
        app.camera.panY -= dy * s;
    }
    glutPostRedisplay();
}

}  // namespace

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(1280, 800);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("3D Solar System");

    initPlanets();
    initOpenGL();
    loadAllTextures();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);
    glutMouseFunc(mouse);
    glutMotionFunc(mouseMotion);
#if !defined(__APPLE__)
    glutMouseWheelFunc(mouseWheel);
#endif
    glutTimerFunc(kFrameMs, update, 0);

    glutMainLoop();
    return 0;
}
