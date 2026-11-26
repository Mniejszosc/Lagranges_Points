#include "SpaceBackground.h"

#include <QLinearGradient>
#include <QPainter>
#include <QRadialGradient>
#include <QRandomGenerator>
#include <algorithm>
#include <cmath>
using namespace std;
SpaceBackground::SpaceBackground(QWidget* parent) : QWidget(parent) {
    QRandomGenerator rng(12345);   // stala wartosc = te same gwiazdy przy kazdym uruchomieniu
    for (int i = 0; i < 220; ++i) {
        m_stars.push_back({rng.generateDouble(), rng.generateDouble(),
                           0.6 + rng.generateDouble() * 1.4, rng.generateDouble() * 6.283});
    }
    connect(&m_timer, &QTimer::timeout, this, [this] {
        m_time += 0.05;     // predkosc migotania
        update();
    });
    m_timer.start(33);      // ~30 klatek/s
}

void SpaceBackground::setAnimated(bool on) {
    if (on) m_timer.start(33);
    else m_timer.stop();
}

void SpaceBackground::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const double w = width(), h = height();

    // 1) tlo: ciemny gradient + fioletowa mgławica w rogu
    QLinearGradient bg(0, 0, 0, h);
    bg.setColorAt(0.0, QColor(4, 4, 14));
    bg.setColorAt(1.0, QColor(12, 16, 42));
    p.fillRect(rect(), bg);

    QRadialGradient nebula(w * 0.82, h * 0.22, w * 0.5);
    nebula.setColorAt(0.0, QColor(100, 60, 180, 60));
    nebula.setColorAt(1.0, QColor(100, 60, 180, 0));
    p.fillRect(rect(), nebula);

    // 2) gwiazdy (migocza)
    p.setPen(Qt::NoPen);
    for (const Star& s : m_stars) {
        const int alpha = int(150 + 90 * sin(m_time + s.phase));
        p.setBrush(QColor(210, 225, 255, clamp(alpha, 0, 255)));
        p.drawEllipse(QPointF(s.x * w, s.y * h), s.size, s.size);
    }
}