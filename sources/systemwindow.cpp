#include "systemwindow.h"
#include <QMatrix4x4>
#include <QOpenGLShader>
#include <QScreen>
#include <QtMath>
#include <QDebug>
#include <QMouseEvent>
#include <QOpenGLFunctions>
#include <QOpenGLFunctions_4_3_Core>
#include <QDateTime>
#include <QOpenGLTexture>
#include <iostream>

void ParticleSystemWindow::initialize() {
    m_context = new QOpenGLContext(this);
    m_context->create();

    //Switch to OpenGL context
    m_context->makeCurrent(this);
    gl43 = QOpenGLContext::currentContext()->versionFunctions<QOpenGLFunctions_4_3_Core>();
    if (!gl43) {
        qFatal("Impossible to initialize OpenGLFunction 4.3 Core.");
    }
    gl43->initializeOpenGLFunctions();
    srand(static_cast<unsigned int>(QDateTime::currentMSecsSinceEpoch() & 0xFFFFFFFF));

    particles.resize(numParticles);
    for (auto& p : particles) p.init();

    vbo.create();
    /*vbo.bind();
    vbo.allocate(numParticles * 3 * sizeof(GLfloat));
*/
    m_camera.setAspectRatio(width() / float(height()));

    program = new QOpenGLShaderProgram(this);
    program->addShaderFromSourceFile(QOpenGLShader::Vertex, "../shaders/particle.vert");
    program->addShaderFromSourceFile(QOpenGLShader::Geometry, "../shaders/particle.geom");
    program->addShaderFromSourceFile(QOpenGLShader::Fragment, "../shaders/particle.frag");
    program->link();
    program->bind();

    matrixUniform = program->uniformLocation("mvp");

    // Texture

    texUniform = program->uniformLocation("tex");
    
    QString filename = "../data/smoke.png";

    QOpenGLTexture *texture = new QOpenGLTexture(QImage(filename));
    texture->setMinificationFilter(QOpenGLTexture::LinearMipMapLinear);
    texture->setMagnificationFilter(QOpenGLTexture::Linear);

    texture->bind(0);
    program->setUniformValue(texUniform, 0);

    glEnable(GL_PROGRAM_POINT_SIZE);
    glPointSize(5.0f);

    // Compute
    QString computeFilename = "../shaders/particle.comp";

    compute_program_ = new QOpenGLShaderProgram(this);
    compute_program_->addShaderFromSourceFile(QOpenGLShader::Compute, computeFilename);
    compute_program_->link();
    compute_program_->bind();

    gl43->glGenBuffers(1, &particles_buffer_);

    gl43->glBindBuffer(GL_SHADER_STORAGE_BUFFER, particles_buffer_);
    gl43->glBufferData(GL_SHADER_STORAGE_BUFFER, sizeof(Particle) * numParticles, &particles[0], GL_STATIC_DRAW);
    gl43->glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, particles_buffer_);

    timer.start();
}

void ParticleSystemWindow::render() {
    static unsigned int lastFrameMs = 0;
    unsigned int currentFrameMs = timer.elapsed();
    float delta = (currentFrameMs - lastFrameMs) * 0.001f;
    lastFrameMs = currentFrameMs;

    particlePositions.clear();

    const qreal retinaScale = devicePixelRatio();
    glViewport(0, 0, width() * retinaScale, height() * retinaScale);
    glEnable(GL_DEPTH_TEST);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glClearColor(1.f, 1.0f, 1.0f, 1.0f);

    if (USE_GPU){

        // Compute
        compute_program_->bind();

        compute_program_->setUniformValue("delta", delta);

        gl43->glBindBuffer(GL_SHADER_STORAGE_BUFFER, particles_buffer_);

        gl43->glDispatchCompute(particles.size() / 32, 1, 1);
        gl43->glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);

        gl43->glBindBuffer(GL_ARRAY_BUFFER, particles_buffer_);

        gl43->glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Particle), nullptr);
        gl43->glEnableVertexAttribArray(0);
    } else{

        particlePositions.reserve(numParticles * 3);
        for (auto& p : particles) {
            p.animate(delta);
            particlePositions.push_back(p.pos.x());
            particlePositions.push_back(p.pos.y());
            particlePositions.push_back(p.pos.z());
        }
        vbo.bind();
        vbo.allocate(particlePositions.data(), particlePositions.size() * sizeof(GLfloat) * 3);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, nullptr);
        glEnableVertexAttribArray(0);
    }

    program->bind();
    
    QMatrix4x4 mvp = m_camera.projectionMatrix() * m_camera.viewMatrix();
    program->setUniformValue(matrixUniform, mvp);

    glDrawArrays(GL_POINTS, 0, numParticles);

    program->release();
}


