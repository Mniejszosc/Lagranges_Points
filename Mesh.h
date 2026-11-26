#pragma once
// Siatki: kula (UV sphere) oraz bufor linii/punktow rysowany dynamicznie.
// UWAGA: obiekty tworzymy i niszczymy tylko przy aktywnym kontekscie OpenGL.
#include <QOpenGLFunctions_3_3_Core>
#include <glm/glm.hpp>
#include <cmath>
#include <vector>
using namespace std;
// Kula o promieniu 1 w punkcie (0,0,0). Rozmiar i pozycje nadajemy macierza modelu.
// Algorytm: siatka "szerokosc x dlugosc" geograficzna -> wierzcholki -> trojkaty.
class SphereMesh : protected QOpenGLFunctions_3_3_Core {
public:
    SphereMesh(int stacks = 32, int slices = 48) {
        initializeOpenGLFunctions();
        const float pi = 3.14159265358979f;
        vector<float> v;
        for (int i = 0; i <= stacks; ++i) {
            float phi = pi * i / stacks;                 // 0..pi   (od bieguna do bieguna)
            for (int j = 0; j <= slices; ++j) {
                float th = 2.0f * pi * j / slices;       // 0..2pi  (dookola)
                v.push_back(sin(phi) * cos(th));
                v.push_back(cos(phi));
                v.push_back(sin(phi) * sin(th));
            }
        }
        vector<unsigned> idx;
        for (int i = 0; i < stacks; ++i)
            for (int j = 0; j < slices; ++j) {
                unsigned a = i * (slices + 1) + j, b = a + slices + 1;
                idx.insert(idx.end(), { a, b, a + 1, a + 1, b, b + 1 });
            }
        m_count = (GLsizei)idx.size();

        glGenVertexArrays(1, &m_vao);
        glGenBuffers(1, &m_vbo);
        glGenBuffers(1, &m_ebo);
        glBindVertexArray(m_vao);
        glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
        glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(float), v.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx.size() * sizeof(unsigned), idx.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
        glEnableVertexAttribArray(0);
        glBindVertexArray(0);
    }
    ~SphereMesh() {
        glDeleteBuffers(1, &m_vbo);
        glDeleteBuffers(1, &m_ebo);
        glDeleteVertexArrays(1, &m_vao);
    }
    SphereMesh(const SphereMesh&) = delete;
    SphereMesh& operator=(const SphereMesh&) = delete;

    void draw() {
        glBindVertexArray(m_vao);
        glDrawElements(GL_TRIANGLES, m_count, GL_UNSIGNED_INT, nullptr);
    }
private:
    GLuint m_vao = 0, m_vbo = 0, m_ebo = 0;
    GLsizei m_count = 0;
};

// Rysuje dowolna liste punktow 3D jako GL_LINES / GL_LINE_LOOP / GL_POINTS.
// Dane wysylamy do GPU przy kazdym wywolaniu (lista jest krotka, wiec to tanie).
class LineBatch : protected QOpenGLFunctions_3_3_Core {
public:
    LineBatch() {
        initializeOpenGLFunctions();
        glGenVertexArrays(1, &m_vao);
        glGenBuffers(1, &m_vbo);
        glBindVertexArray(m_vao);
        glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
        glEnableVertexAttribArray(0);
        glBindVertexArray(0);
    }
    ~LineBatch() {
        glDeleteBuffers(1, &m_vbo);
        glDeleteVertexArrays(1, &m_vao);
    }
    LineBatch(const LineBatch&) = delete;
    LineBatch& operator=(const LineBatch&) = delete;

    void draw(const vector<glm::vec3>& pts, GLenum mode) {
        if (pts.empty()) return;
        glBindVertexArray(m_vao);
        glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
        glBufferData(GL_ARRAY_BUFFER, pts.size() * sizeof(glm::vec3), pts.data(), GL_STREAM_DRAW);
        glDrawArrays(mode, 0, (GLsizei)pts.size());
    }
private:
    GLuint m_vao = 0, m_vbo = 0;
};