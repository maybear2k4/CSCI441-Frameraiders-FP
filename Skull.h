#ifndef A4_SKULL_H
#define A4_SKULL_H

#include <vector>
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include "Hero.h"
#include "Particle.h"
#include <CSCI441/OpenGLEngine.hpp>
#include <CSCI441/ShaderProgram.hpp>

// #define WORLD_SIZE = 100.f

class Skull {

public:

    Skull( GLuint shaderProgramHandle, GLint mvpMtxUniformLocation, GLint normalMtxUniformLocation, GLint materialColorUniformLocation, GLint cameraPosUniformLocation, GLint alphaValueUniformLocation, GLint highlightColorUniformLocation, glm::vec3 pos, glm::vec3 head );

    void drawSkull(glm::mat4 modelMtx, const glm::mat4 &viewMtx, const glm::mat4 &projMtx) const;
    void update();
    void move(glm::vec3 point);
    void die();

    glm::vec3 getPosition() const;
    glm::vec3 getHeading() const;
    bool dying() const;
    bool dead() const;

    void setPosition(glm::vec3 pos);
    void setHeading(glm::vec3 heading);

    void setProgramUniformLocations( GLuint shaderProgramHandle, GLint mvpMtxUniformLocation, GLint normalMtxUniformLocation, GLint materialColorUniformLocation, GLint cameraPosUniformLocation, GLint alphaValueUniformLocation, GLint highlightColorUniformLocation );
    void computeParticleInfo(GLuint &vao, GLuint &vbo, GLuint &ibo, GLint &vPos, GLushort* indices);

private:

    std::vector<Particle> _particles;
    glm::vec3 _position;
    glm::vec3 _heading;
    GLfloat _lookAngle;
    GLfloat _hoverValue;
    GLfloat _angelFlight;
    bool _isDying;
    bool _isDead;
    bool _isFalling;

    GLuint _shaderProgramHandle;
    struct ShaderProgramUniformLocations {
        GLint mvpMtx;
        GLint normalMtx;
        GLint materialColor;
        GLint cameraPos;
        GLint alphaValue;
        GLint highlightColor;
    } _shaderProgramUniformLocations;

    static constexpr GLfloat s_PI = glm::pi<GLfloat>();
    static constexpr GLfloat s_2PI = glm::two_pi<GLfloat>();
    static constexpr GLfloat s_PI_OVER_2 = glm::half_pi<GLfloat>();

    void _computeAndSendMatrixUniforms(const glm::mat4& modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx) const;

};


#endif //A4_SKULL_H
