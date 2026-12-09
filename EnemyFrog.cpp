#include "EnemyFrog.h"

#include <glm/gtc/matrix_transform.hpp>

#include <CSCI441/objects.hpp>
#include <CSCI441/OpenGLUtils.hpp>

#include "A4Engine.h"

EnemyFrog::EnemyFrog(
    const GLuint shaderProgramHandle,
    const GLint mvpMtxUniformLocation,
    const GLint normalMtxUniformLocation,
    const GLint materialColorUniformLocation
) : _legAngle(0.0f),
    _legAngleRotationSpeed(s_PI / 16.0f),
    _shaderProgramHandle(0),
    _shaderProgramUniformLocations({-1, -1, -1} ),
    _rotateFrogAngle(s_PI_OVER_2),
    _colorBody( {1.0f, 0.0f, 0.0f} ),
    _scaleBody( {20.0f, 5.0f, 10.0f} ),
    _colorArm( {1.0f, 0.0f, 0.0f} ),
    _scaleArm( {0.3f, 0.5f, 0.2f} ),
    _rotateArmAngle(s_PI_OVER_2),
    _colorNose( {1.0f, 0.0f, 0.0f} ),
    _rotateNoseAngle(s_PI_OVER_2),
    _colorleg( {1.0f, 0.0f, 0.0f} ),
    _scaleleg( {0.2f, 0.25f, 0.25f} ),
    _scalefoot( {0.25f, 0.08f, 0.45f} ),
    _transleg( {-0.2f, 0.0f, 0.0f} ),
    _rotatelegAngle(-s_PI_OVER_2 * 1.5 + s_PI_OVER_2),
    _colorTail( {1.0f, 0.0f, 0.0f} )
{
    setProgramUniformLocations(shaderProgramHandle, mvpMtxUniformLocation, normalMtxUniformLocation, materialColorUniformLocation);
}

void EnemyFrog::setProgramUniformLocations(const GLuint shaderProgramHandle, const GLint mvpMtxUniformLocation, const GLint normalMtxUniformLocation, const GLint materialColorUniformLocation) {
    _shaderProgramHandle = shaderProgramHandle;
    _shaderProgramUniformLocations = {mvpMtxUniformLocation, normalMtxUniformLocation, materialColorUniformLocation};
}

void EnemyFrog::drawFrog( glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx ) const {
    modelMtx = glm::rotate( modelMtx, -_rotateFrogAngle, CSCI441::Y_AXIS );
    //modelMtx = glm::rotate( modelMtx, _rotateFrogAngle, CSCI441::Z_AXIS );
    _drawFrogBody(modelMtx, viewMtx, projMtx);        // the body of our Frog
    _drawFrogArm(true, modelMtx, viewMtx, projMtx);  // the left Arm
    _drawFrogArm(false, modelMtx, viewMtx, projMtx); // the right Arm
    //_drawFrogNose(modelMtx, viewMtx, projMtx);        // the nose
    _drawFrogleg(true, modelMtx, viewMtx, projMtx);   // the leg
    _drawFrogleg(false, modelMtx, viewMtx, projMtx);
    _drawFrogFeet(true, modelMtx, viewMtx, projMtx);
    _drawFrogFeet(false, modelMtx, viewMtx, projMtx);
    //_drawFrogTail(modelMtx, viewMtx, projMtx);        // the tail
}

void EnemyFrog::stepToward(const glm::vec3& target) {
    if (!_alive) return;

    glm::vec3 dir = target - _position;
    dir.y = 0.0f;
    const float dist = glm::length(dir);
    if (dist < 0.0001f) return;

    // same convention as the player: forward = (sin h, 0, cos h)
    _heading = std::atan2(dir.x, dir.z);

    const float step = glm::min(_speed * _stepDistance, dist);   // don't overshoot
    _position += (dir / dist) * step;

    flyForward();   // animate the legs while moving
}

void EnemyFrog::setHeading(const glm::vec3& newHeading)
{
    _heading = std::atan2(newHeading.x, newHeading.z);
}

glm::vec3 EnemyFrog::getForwardVector() const
{
    return glm::vec3(std::sin(_heading), 0.0f, std::cos(_heading));
}

bool EnemyFrog::collidesWith(const EnemyFrog& other) const {
    if (this == &other || !_alive || !other._alive) return false;
    return collidesWith(other._position, other._radius);
}

bool EnemyFrog::collidesWith(const glm::vec3& point, const GLfloat radius) const {
    glm::vec3 d = point - _position;
    d.y = 0.0f;
    const float r = _radius + radius;
    return glm::dot(d, d) < r * r;
}

glm::mat4 EnemyFrog::getModelMtx() const {
    glm::mat4 m = glm::translate(glm::mat4(1.0f), _position);
    return glm::rotate(m, _heading + glm::pi<float>(), CSCI441::Y_AXIS);
}

void EnemyFrog::flyForward() {
    _legAngle += _legAngleRotationSpeed;
    if( _legAngle > s_2PI ) _legAngle -= s_2PI;
}

void EnemyFrog::flyBackward() {
    _legAngle -= _legAngleRotationSpeed;
    if( _legAngle < 0.0f ) _legAngle += s_2PI;
}

void EnemyFrog::flyForwardSlow() {
    _legAngle += _legAngleRotationSpeed/7;
    if( _legAngle > s_2PI ) _legAngle -= s_2PI;
}

void EnemyFrog::flyBackwardSlow() {
    _legAngle -= _legAngleRotationSpeed/5;
    if( _legAngle < 0.0f ) _legAngle += s_2PI;
}

void EnemyFrog::_drawFrogBody(glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx ) const {
    modelMtx = glm::scale( modelMtx, _scaleBody );

    _computeAndSendMatrixUniforms(modelMtx, viewMtx, projMtx);

    glProgramUniform3fv(_shaderProgramHandle, _shaderProgramUniformLocations.materialColor, 1, glm::value_ptr(_colorBody));

    CSCI441::drawSolidSphere( 0.1, 16, 16 );
}

void EnemyFrog::_drawFrogArm(const bool leftArm, glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx ) const {
    modelMtx = glm::translate( modelMtx, glm::vec3(0.0f, 0.0f, (leftArm ? -0.1f : 0.1f )));
    modelMtx = glm::scale( modelMtx, _scaleArm );
    modelMtx = glm::rotate( modelMtx,_legAngle, CSCI441::Z_AXIS );
    modelMtx = glm::rotate( modelMtx, (leftArm ? -1.f : 1.f) * _rotateArmAngle, CSCI441::Y_AXIS );

    _computeAndSendMatrixUniforms(modelMtx, viewMtx, projMtx);

    glProgramUniform3fv(_shaderProgramHandle, _shaderProgramUniformLocations.materialColor, 1, glm::value_ptr(_colorArm));

    CSCI441::drawSolidCylinder(1.0f, 0.9f, 3.0f, 16, 16);
    CSCI441::drawSolidSphere(1.0f, 8, 8);
}

void EnemyFrog::_drawFrogNose(glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx ) const {
    modelMtx = glm::rotate( modelMtx, _rotateNoseAngle, CSCI441::Z_AXIS );

    _computeAndSendMatrixUniforms(modelMtx, viewMtx, projMtx);

    glProgramUniform3fv(_shaderProgramHandle, _shaderProgramUniformLocations.materialColor, 1, glm::value_ptr(_colorNose));

    CSCI441::drawSolidCone( 0.025f, 0.3f, 16, 16 );
}

void EnemyFrog::_drawFrogleg(const bool leftArm, glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx ) const {
    const float side = leftArm ? -1.0f : 1.0f;

    // move to the hip (the pivot point)
    modelMtx = glm::translate(modelMtx, glm::vec3(0.15f, 0.05f, side * 0.04f));
    // splay the leg outward (fixed angle)
    modelMtx = glm::rotate(modelMtx, side * _rotatelegAngle, CSCI441::Y_AXIS);
    // swing the leg back and forth (animated angle)
    modelMtx = glm::rotate(modelMtx, glm::sin(_legAngle) * 0.6f, CSCI441::Y_AXIS);
    // push the leg away from the pivot so the rotation actually moves it
    modelMtx = glm::translate(modelMtx, glm::vec3(0.0f, -0.05f, 0.0f));
    modelMtx = glm::scale(modelMtx, _scaleleg);

    _computeAndSendMatrixUniforms(modelMtx, viewMtx, projMtx);
    glProgramUniform3fv(_shaderProgramHandle, _shaderProgramUniformLocations.materialColor, 1, glm::value_ptr(_colorleg));
    CSCI441::drawSolidSphere(2.0f, 16, 16);
}

void EnemyFrog::_drawFrogFeet(const bool leftArm, glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx ) const {
    const float side = leftArm ? -1.0f : 1.0f;

    // move to the hip (the pivot point)
    modelMtx = glm::translate(modelMtx, glm::vec3(0.08f, 0.0f, side * 0.04f));
    // splay the leg outward (fixed angle)
    modelMtx = glm::rotate(modelMtx, side * _rotatelegAngle, CSCI441::Y_AXIS);
    // swing the leg back and forth (animated angle)
    modelMtx = glm::rotate(modelMtx, glm::sin(_legAngle) * 0.6f, CSCI441::Y_AXIS);
    // push the leg away from the pivot so the rotation actually moves it
    modelMtx = glm::translate(modelMtx, glm::vec3(0.0f, -0.05f, 0.0f));
    modelMtx = glm::scale(modelMtx, _scalefoot);

    _computeAndSendMatrixUniforms(modelMtx, viewMtx, projMtx);
    glProgramUniform3fv(_shaderProgramHandle, _shaderProgramUniformLocations.materialColor, 1, glm::value_ptr(_colorleg));
    CSCI441::drawSolidSphere(2.0f, 16, 16);
}

void EnemyFrog::_drawFrogTail(const glm::mat4& modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx ) const {
    _computeAndSendMatrixUniforms(modelMtx, viewMtx, projMtx);

    glProgramUniform3fv(_shaderProgramHandle, _shaderProgramUniformLocations.materialColor, 1, glm::value_ptr(_colorTail));

    CSCI441::drawSolidCone( 0.02f, 0.1f, 16, 16 );
}

void EnemyFrog::_computeAndSendMatrixUniforms(const glm::mat4& modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx) const {
    // precompute the Model-View-Projection matrix on the CPU
    glm::mat4 mvpMtx = projMtx * viewMtx * modelMtx;
    // then send it to the shader on the GPU to apply to every vertex
    glProgramUniformMatrix4fv( _shaderProgramHandle, _shaderProgramUniformLocations.mvpMtx, 1, GL_FALSE, glm::value_ptr(mvpMtx) );

    glm::mat3 normalMtx = glm::mat3( glm::transpose( glm::inverse( modelMtx )));
    glProgramUniformMatrix3fv( _shaderProgramHandle, _shaderProgramUniformLocations.normalMtx, 1, GL_FALSE, glm::value_ptr(normalMtx) );
}
