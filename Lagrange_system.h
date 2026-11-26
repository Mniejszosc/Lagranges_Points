//
// Lagrange_System.h - obliczanie punktow Lagrange'a L1..L5 dla pary ciał.
// Wejscie: masy obu ciał [kg] i odleglosc miedzy nimi [km].
// Wyjscie: wspolrzedne (x, y) punktow w km, w ukladzie ze srodkiem w barycentrum
// (wspolnym srodku masy), gdzie wieksze cialo lezy na osi x po stronie ujemnej.
//
#ifndef LAGRANGE_SYSTEM_H
#define LAGRANGE_SYSTEM_H

#include <vector>

struct Point2D {
    double x;
    double y;
};

class LagrangeSystem {
private:
    double m_m1 = 0;   // Masa pierwszego ciała (większego lub równego m2)
    double m_m2 = 0;   // Masa drugiego ciała
    double m_R = 0;    // Odległość między ciałami [km]
    double m_mu = 0;   // mu = m2 / (m1 + m2)
    double m_x1 = 0;   // Pozycje ciał w układzie ze środkiem w barycentrum
    double m_x2 = 0;

    static constexpr double MIN_MASS = 1.0e20;
    double calculateMinSafeDistance(double mass1, double mass2) const;
    void validateAndCalculate();

    double solveL1(double initial_guess, int max_iter = 100, double tol = 1e-12) const;
    double solveL2(double initial_guess, int max_iter = 100, double tol = 1e-12) const;
    double solveL3(double initial_guess, int max_iter = 100, double tol = 1e-12) const;

public:
    // Minimalna bezpieczna odleglosc ciał [km] (granica Roche'a) - uzywana tez do walidacji w GUI
    static double minSafeDistance(double mass1, double mass2);

    LagrangeSystem(double mass1, double mass2, double distance);

    double getMass1() const { return m_m1; }
    double getMass2() const { return m_m2; }
    double getDistance() const { return m_R; }

    void setMasses(double mass1, double mass2);
    void setDistance(double distance);

    Point2D calculateL1() const;
    Point2D calculateL2() const;
    Point2D calculateL3() const;
    Point2D calculateL4() const;
    Point2D calculateL5() const;

    std::vector<Point2D> calculateAllPoints() const;
};

#endif // LAGRANGE_SYSTEM_H