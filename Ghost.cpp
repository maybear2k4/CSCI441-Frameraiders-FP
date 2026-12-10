//
// Created by May on 10/23/2026.
//
#include "Ghost.h"

#include <glm/gtc/matrix_transform.hpp>

#include <CSCI441/objects.hpp>
#include <CSCI441/OpenGLUtils.hpp>

#include "A4Engine.h"

Ghost::Ghost(
    const GLuint shaderProgramHandle,
    const GLint mvpMtxUniformLocation,
    const GLint modelMtxUniformLocation,
    const GLint normalMtxUniformLocation,
    const GLint materialColorUniformLocation
) : _shaderProgramHandle(0),
    _shaderProgramUniformLocations({-1, -1, -1, -1} ),
    _ghostPivotAngle(0),
    _ghostPivotSpeed(s_PI/48.0f),
    _colorBody( {0.7f, 0.7f, 0.7f} ), // light gray
    _scaleBody( {1.0f, 1.0f, 1.0f} ),
    _colorEyes( {0.0f, 0.0f, 0.0f} ), // black
    _scaleEyes( {0.5f, 0.5f, 0.5f} ),
    _blobSpinAngle(0.0f),
    _scaleBlobs({0.4f, 0.4f, 0.4f} ),
    ghostPosition(glm::vec3(0.0f, 8.0f, 0.0f)),
    falling(false),
    dead(false)
{
    setProgramUniformLocations(shaderProgramHandle, mvpMtxUniformLocation, modelMtxUniformLocation, normalMtxUniformLocation, materialColorUniformLocation);
}

void Ghost::setProgramUniformLocations(const GLuint shaderProgramHandle, const GLint mvpMtxUniformLocation, const GLint modelMtxUniformLocation, const GLint normalMtxUniformLocation, const GLint materialColorUniformLocation) {
    _shaderProgramHandle = shaderProgramHandle;
    _shaderProgramUniformLocations = {mvpMtxUniformLocation, modelMtxUniformLocation, normalMtxUniformLocation, materialColorUniformLocation};
}

void Ghost::drawGhost( glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx) const {
    modelMtx = glm::translate( modelMtx, ghostPosition ); // positional
    modelMtx = glm::rotate( modelMtx, _ghostPivotAngle, CSCI441::Y_AXIS ); // pivot
    _drawGhostBody(modelMtx, viewMtx, projMtx);        // the body of our ghost
    _drawGhostBlobs(modelMtx, viewMtx, projMtx);       // blobs
    _drawGhostEyes(modelMtx, viewMtx, projMtx);        // eyes
}

void Ghost::_drawGhostBody(glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx) const
{
    modelMtx = scale(modelMtx, _scaleBody);
    _computeAndSendMatrixUniforms(modelMtx, viewMtx, projMtx);
    glProgramUniform3fv(_shaderProgramHandle, _shaderProgramUniformLocations.materialColor, 1, glm::value_ptr(_colorBody));
    CSCI441::drawSolidSphere(1.0f, 16, 16);
}

void Ghost::_drawGhostBlobs(glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx) const
{
    modelMtx = scale(modelMtx, _scaleBlobs);
    modelMtx = translate(modelMtx, glm::vec3(0.0f, -1.8f, 0.0f));
    for (int i = 0; i < 4; i++)
    {
        glm::mat4 modelMtx2 = glm::rotate(modelMtx, i * s_PI_OVER_2 + _blobSpinAngle, CSCI441::Y_AXIS);
        modelMtx2 = glm::translate(modelMtx2, glm::vec3(0.0f, 0.0f, -1.5f));
        _computeAndSendMatrixUniforms(modelMtx2, viewMtx, projMtx);
        glProgramUniform3fv(_shaderProgramHandle, _shaderProgramUniformLocations.materialColor, 1, glm::value_ptr(_colorBody));
        CSCI441::drawSolidSphere(0.9f, 16, 16);
    }
}

void Ghost::_drawGhostEyes(glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx) const
{
    modelMtx = scale(modelMtx, _scaleEyes);
    glm::mat4 modelMtx2 = translate(modelMtx, glm::vec3(-1.0f, 0.5f, 0.7f));
    modelMtx = translate(modelMtx, glm::vec3(1.0f, 0.5f, 0.7f));
    _computeAndSendMatrixUniforms(modelMtx, viewMtx, projMtx);
    glProgramUniform3fv(_shaderProgramHandle, _shaderProgramUniformLocations.materialColor, 1, glm::value_ptr(_colorEyes));
    CSCI441::drawSolidSphere(1.0f, 16, 16);
    _computeAndSendMatrixUniforms(modelMtx2, viewMtx, projMtx);
    glProgramUniform3fv(_shaderProgramHandle, _shaderProgramUniformLocations.materialColor, 1, glm::value_ptr(_colorEyes));
    CSCI441::drawSolidSphere(1.0f, 16, 16);
}

glm::vec3 Ghost::getGhostForwardVector()
{
    return glm::vec3(sin(_ghostPivotAngle), 0, cos(_ghostPivotAngle));
}

void Ghost::setGhostForwardVector(glm::vec3 forwardVector)
{
    _ghostPivotAngle = atan2f(forwardVector.x, forwardVector.z);
}

void Ghost::_computeAndSendMatrixUniforms(const glm::mat4& modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx) const {
    // precompute the Model-View-Projection matrix on the CPU
    glm::mat4 mvpMtx = projMtx * viewMtx * modelMtx;
    // then send it to the shader on the GPU to apply to every vertex
    glProgramUniformMatrix4fv( _shaderProgramHandle, _shaderProgramUniformLocations.mvpMtx, 1, GL_FALSE, glm::value_ptr(mvpMtx) );

    glProgramUniformMatrix4fv( _shaderProgramHandle, _shaderProgramUniformLocations.modelMtx, 1, GL_FALSE, glm::value_ptr(modelMtx) );

    glm::mat3 normalMtx = glm::mat3( glm::transpose( glm::inverse( modelMtx )));
    glProgramUniformMatrix3fv( _shaderProgramHandle, _shaderProgramUniformLocations.normalMtx, 1, GL_FALSE, glm::value_ptr(normalMtx) );
}

void Ghost::fly()
{
    _blobSpinAngle += 0.05f;
}

void Ghost::chase(glm::vec3 chaseCoords)
{
    if (dot(normalize(chaseCoords - ghostPosition), getGhostForwardVector()) < 0.99f)
    {
        if (dot(glm::vec3(sin(_ghostPivotAngle+0.01f), 0, cos(_ghostPivotAngle+0.01f)), normalize(chaseCoords - ghostPosition)) >
            dot(glm::vec3(sin(_ghostPivotAngle-0.01f), 0, cos(_ghostPivotAngle-0.01f)), normalize(chaseCoords - ghostPosition)))
        {
            _ghostPivotAngle += 0.01f;
        }
        else
        {
            _ghostPivotAngle -= 0.01f;
        }
    }
    ghostPosition += 0.1f * getGhostForwardVector();
}
