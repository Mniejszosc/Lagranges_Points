#pragma once
// Model sceny: przechowuje ciała, ich ruch po orbitach i punkty Lagrange'a (liczone klasa LagrangeSystem).
//
// ZASADA UKLADU: srodkiem (0,0,0) jest ZAWSZE najciezsze cialo (m1).
// Kazde pozostale cialo krazy wokol niego po kole i tworzy z nim pare (m1, m2),
// dla ktorej LagrangeSystem liczy punkty L1..L5.
//
// Plaszczyzna orbit to XZ, os Y to "gora" (tak jest wygodnie dla kamery).
#include <array>
#include <string>
#include <vector>
#include <glm/glm.hpp>

struct BodyConfig {
    std::string name;
    double mass;         // [kg]
    double distanceKm;   // odleglosc od najciezszego ciala [km] (dla najciezszego ignorowane)
    glm::vec3 color;
};

struct Preset {
    std::string name;
    std::vector<BodyConfig> bodies;
};

// Cialo lezace za blisko srodka ukladu (ponizej granicy Roche'a)
struct RocheViolation {
    std::string body;
    double minDistanceKm;   // od tylu km odleglosc jest dozwolona
};

struct Body {
    BodyConfig cfg;
    double omega = 0;            // predkosc katowa [rad/s] z III prawa Keplera
    double angle0 = 0;           // kat poczatkowy [rad]
    float visRadius = 0.1f;      // promien rysowany (NIE w skali!)
    double mu = 0;               // m2 / (m1 + m2)
    bool stableL45 = false;      // L4/L5 sa stabilne gdy m1/m2 > 24.96
    bool hasLagrange = false;
    std::string note;            // komunikat bledu z LagrangeSystem (jesli jest)
    // Punkty L1..L5 w ukladzie z najciezszym cialem w (0,0), cialo na osi +x. Jednostki: km.
    std::array<glm::dvec2, 5> localPts{};
};

class SpaceModel {
public:
    static std::vector<Preset> presets();
    // Sprawdza, czy ktores cialo nie lezy za blisko najciezszego (granica Roche'a).
    // Pusta lista = uklad poprawny.
    static std::vector<RocheViolation> checkRoche(const std::vector<BodyConfig>& bodies);

    void load(const Preset& preset);
    void advance(double realDt);                 // przesuwa czas symulacji

    const std::vector<Body>& bodies() const { return m_bodies; }
    const std::string& name() const { return m_name; }

    // Pozycje w jednostkach sceny (juz przeskalowane do ~12 jednostek na najdalsza orbite)
    glm::vec3 bodyPosition(size_t i) const;
    glm::vec3 lagrangePosition(size_t i, int k) const;   // k = 0..4  -> L1..L5
    float orbitRadius(size_t i) const { return float(m_bodies[i].cfg.distanceKm * m_scale); }

    void togglePause() { m_paused = !m_paused; }
    void speedUp()   { m_timeScale *= 1.5; }
    void slowDown()  { m_timeScale /= 1.5; }
    void resetTime() { m_simTime = 0; }
    bool paused() const { return m_paused; }
    double simDays() const { return m_simTime / 86400.0; }
    double daysPerSecond() const { return m_timeScale / 86400.0; }

private:
    double angleOf(size_t i) const { return m_bodies[i].angle0 + m_bodies[i].omega * m_simTime; }

    std::vector<Body> m_bodies;   // [0] = najciezsze cialo (srodek)
    std::string m_name;
    double m_scale = 1.0;         // km -> jednostki sceny
    double m_simTime = 0;         // [s] czasu symulacji
    double m_timeScale = 1.0;     // ile sekund symulacji na 1 s rzeczywista
    bool m_paused = false;
};