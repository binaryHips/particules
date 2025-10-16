#ifndef SYSTEMWINDOW_H
#define SYSTEMWINDOW_H

#include "openglwindow.h"

#include <QOpenGLShaderProgram>
#include <QOpenGLBuffer>

#include "particle.h"

class ParticleSystemWindow : public OpenGLWindow {
public:
    using OpenGLWindow::OpenGLWindow;

    void initialize() override;
    void render() override;
    ~ParticleSystemWindow()
    {
        delete program;
        delete compute_program_;
    }


private:
    std::vector<Particle> particles;
    std::vector<GLfloat> particlePositions;

    QOpenGLBuffer vbo;

    QOpenGLShaderProgram* program = nullptr;

    GLint matrixUniform = -1;
    GLint texUniform = -1;

    QOpenGLShaderProgram* compute_program_;
    GLuint particles_buffer_;

    QElapsedTimer timer;
    const int numParticles = 6000;
    const bool USE_GPU = false;

};


#endif // SYSTEMWINDOW_H
