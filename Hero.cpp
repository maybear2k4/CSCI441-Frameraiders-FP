//
// Created by May on 10/23/2026.
//
#include "Hero.h"

#include <glm/gtc/matrix_transform.hpp>

#include <CSCI441/objects.hpp>
#include <CSCI441/OpenGLUtils.hpp>

#include "A4Engine.h"

Hero::Hero(
    const GLuint shaderProgramHandle,
    const GLint mvpMtxUniformLocation,
    const GLint modelMtxUniformLocation,
    const GLint normalMtxUniformLocation,
    const GLint materialColorUniformLocation
) : _shaderProgramHandle(0),
    _shaderProgramUniformLocations({-1, -1, -1, -1} ),
    _rotateHeroAngle(s_PI_OVER_2),
    _heroPivotAngle(0),
    _heroPivotSpeed(s_PI/48.0f),
    _colorBody( {1.0f, 0.5f, 0.7f} ), // blue
    _scaleBody( {0.5f, 1.8f, 1.0f} ),
    _colorHat( {0.5f, 1.0f, 0.5f} ), // green
    _scaleHat( {0.6f, 1.2f, 0.6f} ),
    _colorLimbs( {0.5f, 1.0f, 0.5f} ),
    _scaleArms( {0.6f, 0.8f, 0.6f} ),
    _rotateArmAngle(s_PI),
    _scaleLegs( {0.7f, 0.9f, 0.7f} ),
    _rotateLegAngle(s_PI),
    _colorHead( {0.0f, 1.0f, 0.0f} ),
    _scaleHead( {0.5f, 0.5f, 0.5f} )
{
    setProgramUniformLocations(shaderProgramHandle, mvpMtxUniformLocation, modelMtxUniformLocation, normalMtxUniformLocation, materialColorUniformLocation);
}

void Hero::setProgramUniformLocations(const GLuint shaderProgramHandle, const GLint mvpMtxUniformLocation, const GLint modelMtxUniformLocation, const GLint normalMtxUniformLocation, const GLint materialColorUniformLocation) {
    _shaderProgramHandle = shaderProgramHandle;
    _shaderProgramUniformLocations = {mvpMtxUniformLocation, modelMtxUniformLocation, normalMtxUniformLocation, materialColorUniformLocation};
}

void Hero::drawHero( glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx) const {
    modelMtx = glm::rotate( modelMtx, -_rotateHeroAngle, CSCI441::Y_AXIS );
    modelMtx = glm::rotate( modelMtx, _rotateHeroAngle, CSCI441::Z_AXIS );
    modelMtx = glm::rotate( modelMtx, _heroPivotAngle, CSCI441::Y_AXIS ); // pivot
    _drawHeroBody(modelMtx, viewMtx, projMtx);        // the body of our hero
    _drawHeroHead(modelMtx, viewMtx, projMtx);
    _drawHeroArm(true, modelMtx, viewMtx, projMtx);
    _drawHeroArm(false, modelMtx, viewMtx, projMtx);
    _drawHeroLeg(true, modelMtx, viewMtx, projMtx);
    _drawHeroLeg(false, modelMtx, viewMtx, projMtx);
    _drawHeroHat(modelMtx, viewMtx, projMtx);
}

glm::vec3 Hero::getHeroForwardVector()
{
    return glm::vec3(sin(_heroPivotAngle), 0, cos(_heroPivotAngle));
}

glm::vec3 Hero::getHeroRightVector()
{
    return glm::vec3(-cos(_heroPivotAngle), 0, sin(_heroPivotAngle));
}

void Hero::setHeroForwardVector(glm::vec3 forwardVector)
{
    _heroPivotAngle = atan2f(forwardVector.x, forwardVector.z);
}

void Hero::walkForward() {
    _limbAngle = sin(_sinAngle) * glm::radians(45.0f);
    _sinAngle += s_PI / 16.0f;
    if( _sinAngle > s_2PI  || _sinAngle < -s_2PI) _sinAngle = 0.0f;
}

void Hero::turnLeft()
{
    _heroPivotAngle += _heroPivotSpeed;
    if( _heroPivotAngle > s_2PI  || _heroPivotAngle < -s_2PI) _heroPivotAngle = 0.0f;
}

void Hero::turnRight()
{
    _heroPivotAngle -= _heroPivotSpeed;
    if( _heroPivotAngle > s_2PI  || _heroPivotAngle < -s_2PI) _heroPivotAngle = 0.0f;
}

void Hero::_drawHeroBody(glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx ) const {
    modelMtx = glm::scale( modelMtx, _scaleBody );
    _computeAndSendMatrixUniforms(modelMtx, viewMtx, projMtx);
    glProgramUniform3fv(_shaderProgramHandle, _shaderProgramUniformLocations.materialColor, 1, glm::value_ptr(_colorBody));

    CSCI441::drawSolidCube( 0.1 );
}

void Hero::_drawHeroHead(glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx ) const {
    modelMtx = glm::translate( modelMtx, glm::vec3(0.0f, 0.15f, 0.0f) );
    modelMtx = glm::rotate( modelMtx, s_PI_OVER_2, CSCI441::Y_AXIS );
    modelMtx = glm::scale( modelMtx, _scaleHead );

    _computeAndSendMatrixUniforms(modelMtx, viewMtx, projMtx);

    glProgramUniform3fv(_shaderProgramHandle, _shaderProgramUniformLocations.materialColor, 1, glm::value_ptr(_colorBody));

    CSCI441::drawSolidTorus(0.05, 0.1, 16, 16);
}

void Hero::_drawHeroHat(glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx ) const {
    modelMtx = glm::translate( modelMtx, glm::vec3(-0.01f, 0.21f, 0.0f ));
    modelMtx = glm::scale( modelMtx, _scaleHat );
    modelMtx = glm::rotate(modelMtx, s_PI_OVER_2 / 3, CSCI441::Z_AXIS );

    _computeAndSendMatrixUniforms(modelMtx, viewMtx, projMtx);

    glProgramUniform3fv(_shaderProgramHandle, _shaderProgramUniformLocations.materialColor, 1, glm::value_ptr(_colorHat));

    CSCI441::drawSolidCone( 0.06f, 0.12f,  16, 16 );
}

void Hero::_drawHeroArm(const bool leftArm, glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx ) const {
    modelMtx = glm::translate( modelMtx, glm::vec3(0.0f, 0.05f, (leftArm ? -1.f : 1.f) * 0.05f) );
    modelMtx = glm::scale( modelMtx, _scaleArms );
    modelMtx = glm::rotate( modelMtx, (leftArm ? -1.f : 1.f) * _rotateArmAngle * 0.9f, CSCI441::X_AXIS );
    modelMtx = glm::rotate( modelMtx, (leftArm ? -1.f : 1.f) * _limbAngle, CSCI441::Z_AXIS ); // arm swing

    _computeAndSendMatrixUniforms(modelMtx, viewMtx, projMtx);

    glProgramUniform3fv(_shaderProgramHandle, _shaderProgramUniformLocations.materialColor, 1, glm::value_ptr(_colorLimbs));

    CSCI441::drawSolidCone( 0.05f, 0.2f,  16, 16 );
}

void Hero::_drawHeroLeg(const bool leftLeg, glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx ) const {
    modelMtx = glm::translate( modelMtx, glm::vec3(0.0f, -0.08f, (leftLeg ? -1.f : 1.f) * 0.04f) );
    modelMtx = glm::scale( modelMtx, _scaleLegs );
    modelMtx = glm::rotate( modelMtx, (leftLeg ? -1.f : 1.f) * _rotateLegAngle, CSCI441::X_AXIS );
    modelMtx = glm::rotate( modelMtx, (leftLeg ? 1.f : -1.f)  * _limbAngle * 0.6f, CSCI441::Z_AXIS ); // leg swing

    _computeAndSendMatrixUniforms(modelMtx, viewMtx, projMtx);

    glProgramUniform3fv(_shaderProgramHandle, _shaderProgramUniformLocations.materialColor, 1, glm::value_ptr(_colorLimbs));

    CSCI441::drawSolidCone( 0.05f, 0.2f, 16, 16 );
}

void Hero::_computeAndSendMatrixUniforms(const glm::mat4& modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx) const {
    // precompute the Model-View-Projection matrix on the CPU
    glm::mat4 mvpMtx = projMtx * viewMtx * modelMtx;
    // then send it to the shader on the GPU to apply to every vertex
    glProgramUniformMatrix4fv( _shaderProgramHandle, _shaderProgramUniformLocations.mvpMtx, 1, GL_FALSE, glm::value_ptr(mvpMtx) );

    glProgramUniformMatrix4fv( _shaderProgramHandle, _shaderProgramUniformLocations.modelMtx, 1, GL_FALSE, glm::value_ptr(modelMtx) );

    glm::mat3 normalMtx = glm::mat3( glm::transpose( glm::inverse( modelMtx )));
    glProgramUniformMatrix3fv( _shaderProgramHandle, _shaderProgramUniformLocations.normalMtx, 1, GL_FALSE, glm::value_ptr(normalMtx) );
}
