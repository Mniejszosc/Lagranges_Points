#pragma once
// Wrapper na program shaderow (vertex + fragment) oparty o Qt.
// UWAGA: obiekt tworzymy tylko przy aktywnym kontekscie OpenGL (np. w initializeGL()).
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLShaderProgram>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <stdexcept>
#include <string>
using namespace std;
class Shader : protected QOpenGLFunctions_3_3_Core {
public:
    Shader(const char* vertexSrc, const char* fragmentSrc) {
        initializeOpenGLFunctions();
        if (!m_prog.addShaderFromSourceCode(QOpenGLShader::Vertex, vertexSrc))
            throw runtime_error("Blad kompilacji vertex shadera: " + m_prog.log().toStdString());
        if (!m_prog.addShaderFromSourceCode(QOpenGLShader::Fragment, fragmentSrc))
            throw runtime_error("Blad kompilacji fragment shadera: " + m_prog.log().toStdString());
        if (!m_prog.link())
            throw runtime_error("Blad linkowania shadera: " + m_prog.log().toStdString());
    }
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    void use()     { m_prog.bind(); }
    void release() { m_prog.release(); }
    void set(const char* n, const glm::mat4& v) { glUniformMatrix4fv(loc(n), 1, GL_FALSE, glm::value_ptr(v)); }
    void set(const char* n, const glm::vec3& v) { glUniform3fv(loc(n), 1, glm::value_ptr(v)); }
    void set(const char* n, float v)            { glUniform1f(loc(n), v); }
    void set(const char* n, int v)              { glUniform1i(loc(n), v); }

private:
    GLint loc(const char* n) const { return m_prog.uniformLocation(n); }
    QOpenGLShaderProgram m_prog;
};

// ---- Kod shaderow ----
// Vertex shader: przesuwa wierzcholek z lokalnej przestrzeni obiektu na ekran
// (model -> swiat -> kamera -> rzutowanie perspektywiczne).
inline const char* kVertexSrc = R"(#version 330 core
    layout(location = 0) in vec3 aPos;
    uniform mat4 uModel;
    uniform mat4 uView;
    uniform mat4 uProj;
    void main() {
        gl_Position = uProj * uView * uModel * vec4(aPos, 1.0);
    }
)";

// Fragment shader: nadaje kolor pikselowi. Kazdy obiekt ma jeden jednolity kolor
// (uColor) i przezroczystosc (uAlpha), bez cieniowania.
inline const char* kFragmentSrc = R"(#version 330 core
    uniform vec3 uColor;
    uniform float uAlpha;
    out vec4 FragColor;
    void main() {
        FragColor = vec4(uColor, uAlpha);
    }
)";