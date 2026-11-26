//
// Lagrange_System.cpp - implementacja obliczen punktow Lagrange'a.
//
// L1, L2, L3 leza na prostej laczacej ciala. Nie ma dla nich prostego wzoru, wiec
// rozwiazujemy rownanie rownowagi sil metoda Newtona (kolejne przyblizenia).
// L4 i L5 tworza z ciałami trojkat rownoboczny - tu wystarczy geometria.
// Obliczenia robimy w jednostkach bezwymiarowych (R = 1, G(m1+m2) = 1),
// wiec wynik nie zalezy od tego, w jakich jednostkach podano odleglosc.
//
#include "Lagrange_system.h"
#include <cmath>
#include <stdexcept>
#include <string>
#include <algorithm>
using namespace std;

LagrangeSystem::LagrangeSystem(double mass1, double mass2, double distance) {
    if (mass1 <= 0 || mass2 <= 0 || distance <= 0) {
        throw invalid_argument("Masy oraz odleglosci musza byc wieksze od zera.");
    }
    // Dla spojnosci standaryzujemy: m1 >= m2
    if (mass1 >= mass2) { m_m1 = mass1; m_m2 = mass2; }
    else                { m_m1 = mass2; m_m2 = mass1; }
    m_R = distance;
    validateAndCalculate();   // liczy mu, x1, x2 i sprawdza poprawnosc danych
}

double LagrangeSystem::minSafeDistance(double mass1, double mass2) {
    double r1_approx = 0.0001 * cbrt(mass1);
    double r2_approx = 0.0001 * cbrt(mass2);
    return (r1_approx + r2_approx) * 2.4;
}

double LagrangeSystem::calculateMinSafeDistance(double mass1, double mass2) const {
    return minSafeDistance(mass1, mass2);
}

void LagrangeSystem::validateAndCalculate() {
    if (m_m1 < MIN_MASS || m_m2 < MIN_MASS) {
        throw invalid_argument("Blad fizyczny: Masa ciala jest mniejsza niz "
                               + to_string(MIN_MASS) + " kg. Obiekt nie jest w rownowadze hydrostatycznej.");
    }
    double min_distance = calculateMinSafeDistance(m_m1, m_m2);
    if (m_R < min_distance) {
        throw invalid_argument("Blad fizyczny: Odleglosc cial (" + to_string(m_R)
                               + " km) jest mniejsza niz bezpieczna granica Roche'a ("
                               + to_string(min_distance) + " km). Uklad ulegnie kolizji lub zniszczeniu.");
    }
    m_mu = m_m2 / (m_m1 + m_m2);
    m_x1 = -m_mu * m_R;
    m_x2 = (1.0 - m_mu) * m_R;
}

void LagrangeSystem::setMasses(double mass1, double mass2) {
    if (mass1 <= 0 || mass2 <= 0) throw invalid_argument("Masy musza byc dodatnie.");
    if (mass1 >= mass2) { m_m1 = mass1; m_m2 = mass2; }
    else                { m_m1 = mass2; m_m2 = mass1; }
    validateAndCalculate();
}

void LagrangeSystem::setDistance(double distance) {
    if (distance <= 0) throw invalid_argument("Odleglosc musi byc dodatnia.");
    m_R = distance;
    validateAndCalculate();
}

// Wszystkie solveLx pracuja na rho = r / R (R = 1, G(m1+m2) = 1).
// Warunek: sila grawitacji od m1 i m2 = sila odsrodkowa w ukladzie obracajacym sie.
// Metoda Newtona: rho_nowe = rho - f(rho)/f'(rho).

// L1: miedzy cialami. rho = odleglosc od m2 w strone m1.
double LagrangeSystem::solveL1(double initial_guess, int max_iter, double tol) const {
    double rho = initial_guess / m_R;
    for (int i = 0; i < max_iter; ++i) {
        rho = clamp(rho, 1e-6, 1.0 - 1e-6);   // L1 zawsze lezy miedzy cialami
        double a = 1.0 - rho;
        double f  = (1.0 - m_mu) / (a * a) - m_mu / (rho * rho) - (1.0 - m_mu - rho);
        double df = 2.0 * (1.0 - m_mu) / (a * a * a) + 2.0 * m_mu / (rho * rho * rho) + 1.0;
        double diff = f / df;
        rho -= diff;
        if (abs(diff) < tol) break;
    }
    return m_x2 - rho * m_R;
}

// L2: za mniejszym cialem (m2). rho = odleglosc od m2 na zewnatrz.
double LagrangeSystem::solveL2(double initial_guess, int max_iter, double tol) const {
    double rho = initial_guess / m_R;
    for (int i = 0; i < max_iter; ++i) {
        rho = max(rho, 1e-6);
        double a = 1.0 + rho;
        double f  = (1.0 - m_mu) / (a * a) + m_mu / (rho * rho) - (1.0 - m_mu + rho);
        double df = -2.0 * (1.0 - m_mu) / (a * a * a) - 2.0 * m_mu / (rho * rho * rho) - 1.0;
        double diff = f / df;
        rho -= diff;
        if (abs(diff) < tol) break;
    }
    return m_x2 + rho * m_R;
}

// L3: za wiekszym cialem (m1). rho = odleglosc od m1 na zewnatrz.
double LagrangeSystem::solveL3(double initial_guess, int max_iter, double tol) const {
    double rho = initial_guess / m_R;
    for (int i = 0; i < max_iter; ++i) {
        rho = max(rho, 1e-6);
        double a = 1.0 + rho;
        double f  = (1.0 - m_mu) / (rho * rho) + m_mu / (a * a) - (m_mu + rho);
        double df = -2.0 * (1.0 - m_mu) / (rho * rho * rho) - 2.0 * m_mu / (a * a * a) - 1.0;
        double diff = f / df;
        rho -= diff;
        if (abs(diff) < tol) break;
    }
    return m_x1 - rho * m_R;
}

Point2D LagrangeSystem::calculateL1() const {
    double initial_r = m_R * cbrt(m_mu / 3.0);       // promien Hilla
    return { solveL1(initial_r), 0.0 };
}
Point2D LagrangeSystem::calculateL2() const {
    double initial_r = m_R * cbrt(m_mu / 3.0);
    return { solveL2(initial_r), 0.0 };
}
Point2D LagrangeSystem::calculateL3() const {
    double initial_r = m_R * (1.0 - 7.0 * m_mu / 12.0);   // dla malego mu L3 lezy prawie R od m1
    return { solveL3(initial_r), 0.0 };
}
Point2D LagrangeSystem::calculateL4() const {
    return { m_R * (0.5 - m_mu),  m_R * (sqrt(3.0) / 2.0) };
}
Point2D LagrangeSystem::calculateL5() const {
    return { m_R * (0.5 - m_mu), -m_R * (sqrt(3.0) / 2.0) };
}
vector<Point2D> LagrangeSystem::calculateAllPoints() const {
    return { calculateL1(), calculateL2(), calculateL3(), calculateL4(), calculateL5() };
}