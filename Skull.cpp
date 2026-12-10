#include "Skull.h"
#include "A4Engine.h"
#include <CSCI441/objects.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <random>

Skull::Skull(
    GLuint shaderProgramHandle,
    GLint mvpMtxUniformLocation,
    GLint normalMtxUniformLocation,
    GLint materialColorUniformLocation,
    GLint cameraPosUniformLocation,
    GLint alphaValueUniformLocation,
    GLint highlightColorUniformLocation,
    glm::vec3 pos,
    glm::vec3 head
) : _position(pos),
    _heading(glm::normalize(head)),
    _lookAngle(0),
    _hoverValue(0.f),
    _angelFlight(0.f),
    _isDying(false),
    _isDead(false),
    _isFalling(false),
    _shaderProgramHandle(0),
    _shaderProgramUniformLocations({.mvpMtx = -1, .normalMtx = -1, .materialColor = -1} )
{
    setProgramUniformLocations(shaderProgramHandle, mvpMtxUniformLocation, normalMtxUniformLocation, materialColorUniformLocation, cameraPosUniformLocation, alphaValueUniformLocation, highlightColorUniformLocation);
    // CSCI441::LogUtils::log("Newly created heading: <%f, %f>\n", _heading.x, _heading.z);
    _particles.emplace_back(glm::vec3(6.f, 8.f, 0.f));
    _particles.emplace_back(glm::vec3(0.f, 5.f, 6.f));
    _particles.emplace_back(glm::vec3(-6.f, 11.f, 0.f));
}

void Skull::drawSkull(glm::mat4 modelMtx, const glm::mat4 &viewMtx, const glm::mat4 &projMtx) const {

    modelMtx = glm::translate(modelMtx, glm::vec3(0.f, 10.f, 0.f) + _position + glm::vec3(0.f, glm::sin(_hoverValue) + _angelFlight, 0.f));
    modelMtx = glm::rotate(modelMtx, _lookAngle, glm::vec3(0.f, 1.f, 0.f));
    if (_isDying) modelMtx = glm::rotate(modelMtx, s_PI_OVER_2, glm::vec3(0.f, 0.f, 1.f));

    glm::vec3 skullColor(0.9f, 0.9f, 0.9f);
    _computeAndSendMatrixUniforms(modelMtx, viewMtx, projMtx);
    glProgramUniform3fv(_shaderProgramHandle, _shaderProgramUniformLocations.materialColor, 1, glm::value_ptr(skullColor));
    CSCI441::drawSolidCube(5.f);

    // TODO: draw an actual skull
    glm::vec3 eyeColor(0.f);
    glm::mat4 eyeMtx = glm::translate(modelMtx, glm::vec3(1.333f, 0.f, 2.6f));
    eyeMtx = glm::scale(eyeMtx, glm::vec3(1.f, 1.f, 0.1f));
    _computeAndSendMatrixUniforms(eyeMtx, viewMtx, projMtx);
    glProgramUniform3fv(_shaderProgramHandle, _shaderProgramUniformLocations.materialColor, 1, glm::value_ptr(eyeColor));
    CSCI441::drawSolidCube(2.f);
    eyeMtx = glm::translate(eyeMtx, glm::vec3(-2.667f, 0.f, 0.f));
    _computeAndSendMatrixUniforms(eyeMtx, viewMtx, projMtx);
    glProgramUniform3fv(_shaderProgramHandle, _shaderProgramUniformLocations.materialColor, 1, glm::value_ptr(eyeColor));
    CSCI441::drawSolidCube(2.f);

    modelMtx = glm::translate(modelMtx, glm::vec3(2.f, -3.f, 2.f));
    _computeAndSendMatrixUniforms(modelMtx, viewMtx, projMtx);
    glProgramUniform3fv(_shaderProgramHandle, _shaderProgramUniformLocations.materialColor, 1, glm::value_ptr(skullColor));
    CSCI441::drawSolidCube(1.f);
    modelMtx = glm::translate(modelMtx, glm::vec3(-1.3333f, 0.f, 0.f));
    _computeAndSendMatrixUniforms(modelMtx, viewMtx, projMtx);
    glProgramUniform3fv(_shaderProgramHandle, _shaderProgramUniformLocations.materialColor, 1, glm::value_ptr(skullColor));
    CSCI441::drawSolidCube(1.f);
    modelMtx = glm::translate(modelMtx, glm::vec3(-1.3333f, 0.f, 0.f));
    _computeAndSendMatrixUniforms(modelMtx, viewMtx, projMtx);
    glProgramUniform3fv(_shaderProgramHandle, _shaderProgramUniformLocations.materialColor, 1, glm::value_ptr(skullColor));
    CSCI441::drawSolidCube(1.f);
    modelMtx = glm::translate(modelMtx, glm::vec3(-1.3333f, 0.f, 0.f));
    _computeAndSendMatrixUniforms(modelMtx, viewMtx, projMtx);
    glProgramUniform3fv(_shaderProgramHandle, _shaderProgramUniformLocations.materialColor, 1, glm::value_ptr(skullColor));
    CSCI441::drawSolidCube(1.f);


}

void Skull::update() {

    // update him
    if (_isDying) {
        _angelFlight += 0.1;
        if (_angelFlight > 20.f) _isDead = true;
    } else {
        _hoverValue += 0.05f;

        // check for collision
        // if (glm::length(glm::vec2(hero->getPosition().x, hero->getPosition().z) - glm::vec2(_position.x, _position.z)) < 3.f) {
        //     // TODO: collide with hero
        //     hero->kill();
        // }

        // for (auto & skull : skulls) {
        //     // TODO: collide with other skulls
        //     if ((glm::length(skull->getPosition() - _position) < 7.f) && !_isDying && !skull->dying() && skull != this) {
        //         die();
        //         skull->die();
        //     }
        // }
    }
    if (_isFalling) {
        _position += glm::vec3(0.f, -2.f, 0.f);
        if (_position.y < -200.f) _isDead = true;
    }

    for (int i = 0; i < _particles.size(); i++) {
        _particles.at(i).update();
        if (_particles.at(i).getPosition().y > 14.f) {
            _particles.erase(_particles.begin() + i);
            i--;
        }
    }
    if (_particles.size() < 3) {
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_real_distribution<float> dist(0.f, s_2PI);
        _particles.emplace_back(glm::vec3(glm::rotate(glm::mat4(1.f), dist(gen), glm::vec3(0.f, 1.f, 0.f)) * glm::vec4(0.f, 0.f, 6.f, 0.f)) + glm::vec3(0.f, 5.f, 0.f));
    }

}

void Skull::move(glm::vec3 point) {

    if (_heading.z == 1.f && _position.z > 60.f) {
        _position = glm::vec3(60.f, 0.f, 60.f);
        _lookAngle -= s_PI_OVER_2;
        _heading = glm::vec3(-1.f, 0.f, 0.f);
    } else if (_heading.z == -1.f && _position.z < -60.f) {
        _position = glm::vec3(-60.f, 0.f, -60.f);
        _lookAngle -= s_PI_OVER_2;
        _heading = glm::vec3(1.f, 0.f, 0.f);
    } else if (_heading.x == 1.f && _position.x > 60.f) {
        _position = glm::vec3(60.f, 0.f, -60.f);
        _lookAngle -= s_PI_OVER_2;
        _heading = glm::vec3(0.f, 0.f, 1.f);
    } else if (_heading.x == -1.f && _position.x < -60.f) {
        _position = glm::vec3(-60.f, 0.f, 60.f);
        _lookAngle -= s_PI_OVER_2;
        _heading = glm::vec3(0.f, 0.f, -1.f);
    } else {
        _position += _heading * 0.2f;
    }
}

void Skull::die() {
    _isDying = true;
}

void Skull::computeParticleInfo(GLuint &vao, GLuint &vbo, GLuint &ibo, GLint &vPos, GLushort* indices) {
    glm::vec3 positions[_particles.size()];
    for (int i = 0; i < _particles.size(); i++) {
        positions[i] = _particles[i].getPosition();
        indices[i] = i;
    }
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, _particles.size() * sizeof(glm::vec3), positions, GL_STATIC_DRAW);
    glEnableVertexAttribArray(vPos);
    glVertexAttribPointer(vPos, 3, GL_FLOAT, GL_FALSE, 0, (void*) 0);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, _particles.size() * sizeof(GLushort), indices, GL_STATIC_DRAW);
}

void Skull::setProgramUniformLocations(const GLuint shaderProgramHandle, const GLint mvpMtxUniformLocation, const GLint normalMtxUniformLocation, const GLint materialColorUniformLocation, GLint cameraPosUniformLocation, GLint alphaValueUniformLocation, GLint highlightColorUniformLocation) {
    _shaderProgramHandle = shaderProgramHandle;
    _shaderProgramUniformLocations = {mvpMtxUniformLocation, normalMtxUniformLocation, materialColorUniformLocation, cameraPosUniformLocation, alphaValueUniformLocation, highlightColorUniformLocation};
}

void Skull::_computeAndSendMatrixUniforms(const glm::mat4& modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx) const {
    glm::mat4 mvpMtx = projMtx * viewMtx * modelMtx;
    glProgramUniformMatrix4fv( _shaderProgramHandle, _shaderProgramUniformLocations.mvpMtx, 1, GL_FALSE, glm::value_ptr(mvpMtx) );
    glm::mat3 normalMtx = glm::mat3( glm::transpose( glm::inverse( modelMtx )));
    glProgramUniformMatrix3fv( _shaderProgramHandle, _shaderProgramUniformLocations.normalMtx, 1, GL_FALSE, glm::value_ptr(normalMtx) );
}

glm::vec3 Skull::getPosition() const {
    return _position;
}

void Skull::setPosition(glm::vec3 pos) {
    _position = pos;
}

glm::vec3 Skull::getHeading() const {
    return _heading;
}

void Skull::setHeading(glm::vec3 heading) {
    _heading = heading;
}

bool Skull::dying() const {
    return _isDying;
}

bool Skull::dead() const {
    return _isDead;
}
