#pragma once
// Widget Qt z calym viewerem 3D (zastepuje okno GLFW z main.cpp oraz BGFXWidget).
// Sterowanie:
//   mysz (LPM + ruch) - obrot kamery      kolko myszy - zoom
//   SPACJA - pauza    +/- - szybkosc czasu   R - czas od zera
//   1..9   - wybor ukladu (presety)
//   L - znaczniki L1..L5    O - orbity    T - trojkaty rownoboczne i os L3-L2
#include <QElapsedTimer>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLWidget>
#include <QPointF>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <glm/glm.hpp>
#include <memory>
#include <vector>

#include "Camera.h"
#include "SpaceModel.h"

using namespace std;

class Shader;
class SphereMesh;
class LineBatch;

class GLWidget : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core {
    Q_OBJECT
public:
    explicit GLWidget(QWidget* parent = nullptr);
    ~GLWidget() override;

    QStringList presetNames() const;
    void loadPreset(int index);
    int addPreset(const Preset& preset);   // dopisuje uklad do listy, zwraca jego numer
    int currentPreset() const { return m_current; }
    QString presetDisplayName(int index) const;   // nazwa w biezacym jezyku

signals:
    // Zmieniono uklad (takze klawiszami 1..9) - do synchronizacji z QComboBox
    void presetChanged(int index);
    // Tekst do paska tytulu / etykiety: czas symulacji, szybkosc, pauza
    void statusChanged(const QString& text);
    // Opis ukladu (mu, stabilnosc L4/L5, wspolrzedne L1..L5) po zaladowaniu presetu
    void infoChanged(const QString& text);

protected:
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;

    void mousePressEvent(QMouseEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void mouseMoveEvent(QMouseEvent* e) override;
    void wheelEvent(QWheelEvent* e) override;
    void keyPressEvent(QKeyEvent* e) override;

private:
    QString buildInfo() const;
    int m_current = 0;        // numer zaladowanego ukladu
    int m_builtinCount = 0;   // ile jest ukladow wbudowanych (reszta = uklad uzytkownika)

    SpaceModel m_model;
    OrbitCamera m_camera;
    vector<Preset> m_presets;
    bool m_showMarkers = true, m_showOrbits = true, m_showTriangles = true;
    bool m_dragging = false;
    QPointF m_last;

    unique_ptr<Shader> m_shader;
    unique_ptr<SphereMesh> m_sphere;
    unique_ptr<LineBatch> m_lines;
    vector<glm::vec3> m_stars;

    QTimer m_timer;
    QElapsedTimer m_clock;
    double m_hudTimer = 0;
};