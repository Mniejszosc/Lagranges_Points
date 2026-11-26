#pragma once
// Tematyczne tlo okna: kosmos z migoczacymi gwiazdami i mgławica.
// Wszystko rysowane w kodzie (QPainter), bez plikow graficznych.
// Uzycie: zamiast "new QWidget(this)" jako centralWidget wstaw "new SpaceBackground(this)".
#include <QTimer>
#include <QWidget>
#include <vector>
using namespace std;
class SpaceBackground : public QWidget {
    Q_OBJECT
public:
    explicit SpaceBackground(QWidget* parent = nullptr);
    void setAnimated(bool on);   // false = nieruchome tlo (mniej CPU)

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    struct Star {
        double x, y;     // polozenie jako ulamek rozmiaru okna (0..1), wiec skaluje sie z oknem
        double size;
        double phase;    // faza migotania
    };
    vector<Star> m_stars;
    QTimer m_timer;
    double m_time = 0.0;    // czas do migotania gwiazd
};