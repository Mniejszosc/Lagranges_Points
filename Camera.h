#pragma once
// Kamera "orbitalna": krazy wokol srodka sceny (0,0,0), czyli wokol najciezszego ciala.
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
using namespace std;

class OrbitCamera {
public:
    void rotate(float dx, float dy) {                // przeciaganie myszka
        m_yaw   += dx * 0.005f;
        m_pitch  = clamp(m_pitch + dy * 0.005f, -1.5f, 1.5f);
    }
    void zoom(float scroll) {                        // kolko myszy
        m_dist = clamp(m_dist * (1.0f - 0.1f * scroll), 1.5f, 120.0f);
    }
    glm::vec3 position() const {
        return m_dist * glm::vec3(cos(m_pitch) * cos(m_yaw),
                                  sin(m_pitch),
                                  cos(m_pitch) * sin(m_yaw));
    }
    glm::mat4 view() const { return glm::lookAt(position(), glm::vec3(0), glm::vec3(0, 1, 0)); }
    glm::mat4 projection(float aspect) const { return glm::perspective(glm::radians(45.0f), aspect, 0.05f, 500.0f); }
private:
    float m_yaw = 0.8f, m_pitch = 0.55f, m_dist = 26.0f;
};
