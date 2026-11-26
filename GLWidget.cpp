#include "GLWidget.h"

#include <QDebug>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QWheelEvent>
#include <cmath>
#include <exception>
#include <glm/gtc/matrix_transform.hpp>
#include <random>

#include "Mesh.h"
#include "Shader.h"
#include "Translations.h"
using namespace std;
namespace {
// Kolory punktow L1..L5
const glm::vec3 kLagrangeColors[5] = {
    {1.0f, 0.25f, 0.25f},   // L1 czerwony
    {1.0f, 0.60f, 0.15f},   // L2 pomaranczowy
    {1.0f, 0.95f, 0.30f},   // L3 zolty
    {0.30f, 1.00f, 0.40f},  // L4 zielony
    {0.25f, 0.90f, 1.00f},  // L5 cyjan
};
}

GLWidget::GLWidget(QWidget* parent) : QOpenGLWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);   // zeby widget dostawal klawisze
    m_presets = SpaceModel::presets();
    m_builtinCount = int(m_presets.size());
    m_model.load(m_presets[0]);

    // zmiana jezyka -> odswiez opis ukladu (status odswieza sie sam co 0.25 s)
    connect(&Tr::Manager::instance(), &Tr::Manager::languageChanged, this, [this] { emit infoChanged(buildInfo()); });

    connect(&m_timer, &QTimer::timeout, this, [this] { update(); });
    m_timer.start(16);   // ~60 klatek/s
}

GLWidget::~GLWidget() {
    // Obiekty OpenGL musza byc zniszczone przy aktywnym kontekscie
    makeCurrent();
    m_shader.reset();
    m_sphere.reset();
    m_lines.reset();
    doneCurrent();
}

QStringList GLWidget::presetNames() const {
    QStringList names;
    for (int i = 0; i < int(m_presets.size()); ++i) names << presetDisplayName(i);
    return names;
}

QString GLWidget::presetDisplayName(int index) const {
    if (index >= 0 && index < m_builtinCount)
        return Tr::text(Tr::Key(int(Tr::Key::PresetSunEarth) + index));
    return Tr::text(Tr::Key::CustomPreset);   // uklad ustawiony przez uzytkownika
}

int GLWidget::addPreset(const Preset& preset) {
    m_presets.push_back(preset);
    return int(m_presets.size()) - 1;
}

void GLWidget::loadPreset(int index) {
    if (index < 0 || index >= int(m_presets.size())) return;
    m_current = index;
    m_model.load(m_presets[size_t(index)]);
    emit presetChanged(index);
    emit infoChanged(buildInfo());
}

QString GLWidget::buildInfo() const {
    QString out = "=== " + presetDisplayName(m_current) + " ===\n";
    const auto& bodies = m_model.bodies();
    out += Tr::text(Tr::Key::InfoCenter) + QString::fromStdString(bodies[0].cfg.name) + "\n";
    for (size_t i = 1; i < bodies.size(); ++i) {
        const Body& b = bodies[i];
        out += QString::fromStdString(b.cfg.name) + QString::asprintf(": mu = %.3e, L4/L5 ", b.mu)
               + Tr::text(b.stableL45 ? Tr::Key::InfoStable : Tr::Key::InfoUnstable) + "\n";
        if (!b.hasLagrange) continue;
        for (int k = 0; k < 5; ++k)
            out += QString::asprintf("   L%d: x = %14.1f km, y = %14.1f km\n", k + 1,
                                     b.localPts[size_t(k)].x, b.localPts[size_t(k)].y);
    }
    return out;
}

void GLWidget::initializeGL() {
    initializeOpenGLFunctions();
    try {
        m_shader = make_unique<Shader>(kVertexSrc, kFragmentSrc);
        m_sphere = make_unique<SphereMesh>();
        m_lines  = make_unique<LineBatch>();
    } catch (const exception& e) {
        qCritical() << "Blad inicjalizacji OpenGL:" << e.what();
        return;
    }

    // Tlo: losowe gwiazdy na duzej sferze
    mt19937 rng(42);
    uniform_real_distribution<float> uni(-1.0f, 1.0f);
    while (m_stars.size() < 1500) {
        glm::vec3 v(uni(rng), uni(rng), uni(rng));
        float len = glm::length(v);
        if (len > 0.001f && len <= 1.0f) m_stars.push_back(v / len * 200.0f);
    }

    m_clock.start();
    emit infoChanged(buildInfo());
}

void GLWidget::resizeGL(int, int) {
    // Viewport ustawiamy w paintGL (uwzglednia ekrany Retina)
}

void GLWidget::paintGL() {
    if (!m_shader) return;

    double dt = double(m_clock.restart()) / 1000.0;
    if (dt > 0.1) dt = 0.1;   // po przeciagnieciu okna itp. nie skaczemy w czasie
    m_model.advance(dt);

    const qreal dpr = devicePixelRatioF();
    const int w = int(width() * dpr), h = int(height() * dpr);
    if (w == 0 || h == 0) return;

    glViewport(0, 0, w, h);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_TRUE);
    glClearColor(0.01f, 0.01f, 0.03f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    m_shader->use();
    m_shader->set("uView", m_camera.view());
    m_shader->set("uProj", m_camera.projection(float(w) / float(h)));

    // Pomocnik: rysuje kule o danym promieniu w danym miejscu
    auto drawSphere = [&](glm::vec3 pos, float radius, glm::vec3 color, float alpha = 1.0f) {
        glm::mat4 model = glm::scale(glm::translate(glm::mat4(1.0f), pos), glm::vec3(radius));
        m_shader->set("uModel", model);
        m_shader->set("uColor", color);
        m_shader->set("uAlpha", alpha);
        m_sphere->draw();
    };
    // Pomocnik: rysuje linie/punkty podane we wspolrzednych swiata
    auto drawLines = [&](const vector<glm::vec3>& pts, GLenum mode, glm::vec3 color, float alpha) {
        m_shader->set("uModel", glm::mat4(1.0f));
        m_shader->set("uColor", color);
        m_shader->set("uAlpha", alpha);
        m_lines->draw(pts, mode);
    };

    // 1) tlo - gwiazdy (bez zapisu glebokosci)
    glDepthMask(GL_FALSE);
    glPointSize(1.6f);
    drawLines(m_stars, GL_POINTS, glm::vec3(0.8f, 0.85f, 1.0f), 0.8f);
    glDepthMask(GL_TRUE);

    const auto& bodies = m_model.bodies();

    // 2) orbity (okregi)
    if (m_showOrbits) {
        for (size_t i = 1; i < bodies.size(); ++i) {
            vector<glm::vec3> circle;
            float R = m_model.orbitRadius(i);
            for (int s = 0; s < 180; ++s) {
                float a = 6.2831853f * s / 180.0f;
                circle.push_back({R * cos(a), 0.0f, R * sin(a)});
            }
            drawLines(circle, GL_LINE_LOOP, bodies[i].cfg.color, 0.35f);
        }
    }

    // 3) geometria punktow Lagrange'a: trojkaty rownoboczne L4/L5 i os L3-L2
    if (m_showTriangles) {
        for (size_t i = 1; i < bodies.size(); ++i) {
            if (!bodies[i].hasLagrange) continue;
            glm::vec3 star = m_model.bodyPosition(0), planet = m_model.bodyPosition(i);
            glm::vec3 L2 = m_model.lagrangePosition(i, 1), L3 = m_model.lagrangePosition(i, 2),
                L4 = m_model.lagrangePosition(i, 3), L5 = m_model.lagrangePosition(i, 4);
            drawLines({star, planet, star, L4, planet, L4, star, L5, planet, L5, L3, L2},
                      GL_LINES, glm::vec3(0.7f, 0.8f, 1.0f), 0.22f);
        }
    }

    // 4) ciala niebieskie (kazde to kula jednego koloru). Najciezsze stoi w srodku.
    for (size_t i = 0; i < bodies.size(); ++i) {
        const Body& b = bodies[i];
        drawSphere(i == 0 ? glm::vec3(0.0f) : m_model.bodyPosition(i), b.visRadius, b.cfg.color);
    }

    // 5) znaczniki L1..L5
    if (m_showMarkers) {
        for (size_t i = 1; i < bodies.size(); ++i) {
            if (!bodies[i].hasLagrange) continue;
            for (int k = 0; k < 5; ++k) {
                glm::vec3 p = m_model.lagrangePosition(i, k);
                drawSphere(p, 0.045f, kLagrangeColors[k]);
                // L4/L5 niestabilne -> czerwona poswiata zamiast samego koloru
                if (k >= 3 && !bodies[i].stableL45) drawSphere(p, 0.08f, glm::vec3(1, 0, 0), 0.25f);
            }
        }
    }

    // 6) poswiata gwiazdy (przezroczyste powloki, rysowane na koncu)
    glDepthMask(GL_FALSE);
    drawSphere(glm::vec3(0.0f), bodies[0].visRadius * 1.25f, bodies[0].cfg.color, 0.12f);
    drawSphere(glm::vec3(0.0f), bodies[0].visRadius * 1.7f,  bodies[0].cfg.color, 0.05f);
    glDepthMask(GL_TRUE);

    // Sprzatanie stanu, zeby nie psuc kompozycji widgetow Qt
    glBindVertexArray(0);
    m_shader->release();

    // Prosty HUD: czas symulacji, szybkosc, pauza (co 0.25 s)
    m_hudTimer += dt;
    if (m_hudTimer > 0.25) {
        m_hudTimer = 0;
        emit statusChanged(Tr::text(Tr::Key::StatusFormat)
                               .arg(presetDisplayName(m_current))
                               .arg(m_model.simDays(), 0, 'f', 1)
                               .arg(m_model.daysPerSecond(), 0, 'f', 1)
                               .arg(m_model.paused() ? Tr::text(Tr::Key::StatusPaused) : QString()));
    }
}

void GLWidget::mousePressEvent(QMouseEvent* e) {
    if (e->button() == Qt::LeftButton) {
        m_dragging = true;
        m_last = e->position();
    }
}

void GLWidget::mouseReleaseEvent(QMouseEvent* e) {
    if (e->button() == Qt::LeftButton) m_dragging = false;
}

void GLWidget::mouseMoveEvent(QMouseEvent* e) {
    if (m_dragging) {
        const QPointF d = e->position() - m_last;
        m_camera.rotate(float(d.x()), float(d.y()));
    }
    m_last = e->position();
}

void GLWidget::wheelEvent(QWheelEvent* e) {
    m_camera.zoom(float(e->angleDelta().y()) / 120.0f);
}

void GLWidget::keyPressEvent(QKeyEvent* e) {
    if (e->isAutoRepeat()) return;
    switch (e->key()) {
    case Qt::Key_Space: m_model.togglePause(); break;
    case Qt::Key_Plus: case Qt::Key_Equal: m_model.speedUp(); break;
    case Qt::Key_Minus: m_model.slowDown(); break;
    case Qt::Key_R: m_model.resetTime(); break;
    case Qt::Key_L: m_showMarkers   = !m_showMarkers; break;
    case Qt::Key_O: m_showOrbits    = !m_showOrbits; break;
    case Qt::Key_T: m_showTriangles = !m_showTriangles; break;
    default:
        if (e->key() >= Qt::Key_1 && e->key() <= Qt::Key_9)
            loadPreset(e->key() - Qt::Key_1);
        else
            QOpenGLWidget::keyPressEvent(e);
    }
}