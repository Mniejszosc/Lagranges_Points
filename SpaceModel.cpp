#include "SpaceModel.h"
#include "Lagrange_system.h"
#include <algorithm>
#include <cmath>
#include <exception>
#include <iostream>

namespace {
constexpr double kG  = 6.674e-20;   // stala grawitacji [km^3 / (kg * s^2)]
constexpr double kPi = 3.14159265358979323846;
}

std::vector<Preset> SpaceModel::presets() {
    const glm::vec3 sun{1.0f, 0.85f, 0.35f}, earth{0.25f, 0.55f, 1.0f},
        moon{0.75f, 0.75f, 0.78f}, jup{0.9f, 0.6f, 0.35f}, big{0.85f, 0.3f, 0.6f};
    return {
             {"Slonce - Ziemia", {{"Slonce", 1.989e30, 0, sun}, {"Ziemia", 5.972e24, 1.496e8, earth}}},
             {"Ziemia - Ksiezyc", {{"Ziemia", 5.972e24, 0, earth}, {"Ksiezyc", 7.342e22, 3.844e5, moon}}},
             {"Slonce - Jowisz (trojanczycy)", {{"Slonce", 1.989e30, 0, sun}, {"Jowisz", 1.898e27, 7.786e8, jup}}},
             {"Slonce - Ziemia - Jowisz", {{"Slonce", 1.989e30, 0, sun}, {"Ziemia", 5.972e24, 1.496e8, earth},
                                           {"Jowisz", 1.898e27, 7.786e8, jup}}},
             {"Demo: duza planeta (mu~0.02)", {{"Gwiazda", 2.0e30, 0, sun}, {"Planeta", 4.0e28, 1.0e8, big}}},
             };
}

std::vector<RocheViolation> SpaceModel::checkRoche(const std::vector<BodyConfig>& bodies) {
    std::vector<RocheViolation> result;
    if (bodies.size() < 2) return result;
    size_t center = 0;   // najciezsze cialo = srodek ukladu
    for (size_t i = 1; i < bodies.size(); ++i)
        if (bodies[i].mass > bodies[center].mass) center = i;
    for (size_t i = 0; i < bodies.size(); ++i) {
        if (i == center) continue;
        const double minDist = LagrangeSystem::minSafeDistance(bodies[center].mass, bodies[i].mass);
        if (bodies[i].distanceKm < minDist) result.push_back({bodies[i].name, minDist});
    }
    return result;
}

void SpaceModel::load(const Preset& p) {
    m_name = p.name;
    m_bodies.clear();
    m_simTime = 0;
    m_paused = false;

    // 1. Sortujemy malejaco po masie: [0] = najciezsze = srodek ukladu.
    std::vector<BodyConfig> cfg = p.bodies;
    std::sort(cfg.begin(), cfg.end(), [](const BodyConfig& a, const BodyConfig& b) { return a.mass > b.mass; });
    const double M = cfg[0].mass;

    double maxR = 0, minPeriod = 1e300, maxSecondary = 0;
    for (size_t i = 0; i < cfg.size(); ++i) {
        Body b;
        b.cfg = cfg[i];
        if (i > 0) {
            const double m = cfg[i].mass, R = cfg[i].distanceKm;
            maxR = std::max(maxR, R);
            maxSecondary = std::max(maxSecondary, m);
            // III prawo Keplera dla orbity kolowej: omega = sqrt(G (M+m) / R^3)
            b.omega = std::sqrt(kG * (M + m) / (R * R * R));
            minPeriod = std::min(minPeriod, 2.0 * kPi / b.omega);
            b.angle0 = 2.1 * double(i - 1);          // rozne katy startowe, zeby cialo nie nachodzily
            b.mu = m / (M + m);
            b.stableL45 = (M / m) > 24.96;

            // 2. Punkty Lagrange'a liczy LagrangeSystem. Wyjatek oznacza, ze cialo jest za male
            //    albo lezy za blisko (granica Roche'a) - wtedy ciała nie dostaje punktow.
            try {
                LagrangeSystem sys(M, m, R);
                auto pts = sys.calculateAllPoints();
                for (int k = 0; k < 5; ++k)
                    // LagrangeSystem podaje punkty w ukladzie ze srodkiem w barycentrum
                    // (wieksze cialo lezy w x = -mu*R). Na scenie wieksze cialo ma byc
                    // w (0,0), wiec przesuwamy x o +mu*R.
                    b.localPts[k] = { pts[k].x + b.mu * R, pts[k].y };
                b.hasLagrange = true;
            } catch (const std::exception& e) {
                b.note = e.what();
                std::cout << "[" << b.cfg.name << "] brak punktow Lagrange'a: " << b.note << "\n";
            }
        }
        m_bodies.push_back(b);
    }

    // 3. Skala: najdalsza orbita = 12 jednostek sceny.
    m_scale = (maxR > 0) ? 12.0 / maxR : 1.0;
    // Najkrotsza orbita trwa ~15 s rzeczywistych (mozna zmieniac klawiszami +/-).
    m_timeScale = (minPeriod < 1e299) ? minPeriod / 15.0 : 1.0;

    // 4. Rozmiary rysowanych kul (tylko wizualne - realne promienie bylyby niewidoczne).
    for (size_t i = 0; i < m_bodies.size(); ++i) {
        Body& b = m_bodies[i];
        if (i == 0) { b.visRadius = 0.7f; continue; }
        float base = 0.10f + 0.22f * float(std::cbrt(b.cfg.mass / maxSecondary));
        float hill = float(b.cfg.distanceKm * m_scale * std::cbrt(b.mu / 3.0));   // odleglosc L1 od cialka
        b.visRadius = std::clamp(0.6f * hill, 0.07f, base);   // nie zaslaniaj punktu L1
    }
}

void SpaceModel::advance(double realDt) {
    if (!m_paused) m_simTime += realDt * m_timeScale;
}

glm::vec3 SpaceModel::bodyPosition(size_t i) const {
    if (i == 0) return glm::vec3(0.0f);
    double a = angleOf(i), R = m_bodies[i].cfg.distanceKm * m_scale;
    return glm::vec3(float(R * std::cos(a)), 0.0f, float(R * std::sin(a)));
}

glm::vec3 SpaceModel::lagrangePosition(size_t i, int k) const {
    // Punkty L1..L5 obracaja sie razem z cialem (to wlasnie jest "uklad obracajacy sie").
    // Wystarczy obrocic wspolrzedne lokalne o kat orbity.
    const glm::dvec2 p = m_bodies[i].localPts[k] * m_scale;
    double a = angleOf(i), c = std::cos(a), s = std::sin(a);
    return glm::vec3(float(p.x * c - p.y * s), 0.0f, float(p.x * s + p.y * c));
}