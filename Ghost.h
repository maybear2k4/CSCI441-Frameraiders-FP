//
// Created by May on 10/23/2026.
//

#ifndef A3_GHOST_H
#define A3_GHOST_H

#include <glad/gl.h>

#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>

/// \brief Creates and renders an animated ghost
/// \note implementation is an example in hierarchical structuring and connecting an object to a particular shader program
class Ghost {
public:
    /// \brief creates a ghost model
    /// \param shaderProgramHandle shader program handle that the ghost should be drawn using
    /// \param mvpMtxUniformLocation uniform location for the full precomputed MVP matrix
    /// \param modelMtxUniformLocation uniform location for the model matrix
    /// \param normalMtxUniformLocation uniform location for the precomputed Normal matrix
    /// \param materialColorUniformLocation uniform location for the material diffuse color
    Ghost( GLuint shaderProgramHandle, GLint mvpMtxUniformLocation, GLint modelMtxUniformLocation, GLint normalMtxUniformLocation, GLint materialColorUniformLocation);


    /// \brief draws the model plane for a given MVP matrix
    /// \param modelMtx existing model matrix to apply to ghost
    /// \param viewMtx camera view matrix to apply to ghost
    /// \param projMtx camera projection matrix to apply to ghost
    /// \note internally uses the provided shader program and sets the necessary uniforms
    /// for the MVP and Normal Matrices as well as the material diffuse color
    void drawGhost( glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx) const;

    /// \brief gets the forward direction vector
    glm::vec3 getGhostForwardVector();
    /// \brief sets the forward direction vector
    void setGhostForwardVector(glm::vec3 forwardVector);

    /// \brief connects Plane object to a specific shader to render against and where to transfer the uniform values to
    /// \param shaderProgramHandle shader program handle that the plane should be drawn using
    /// \param mvpMtxUniformLocation uniform location for the full precomputed MVP matrix
    /// \param modelMtxUniformLocation uniform location for the model matrix
    /// \param normalMtxUniformLocation uniform location for the precomputed Normal matrix
    /// \param materialColorUniformLocation uniform location for the material diffuse color
    void setProgramUniformLocations( GLuint shaderProgramHandle, GLint mvpMtxUniformLocation, GLint modelMtxUniformLocation, GLint normalMtxUniformLocation, GLint materialColorUniformLocation);

    /// \brief the ghost's position
    glm::vec3 ghostPosition;

    /// \brief makes the ghost fly
    void fly();
    /// \brief makes the ghost chase a point
    void chase(glm::vec3 chaseCoords);

    /// \brief is the ghost falling
    bool falling;
    /// \brief is the ghost dead
    bool dead;

private:
    /// \brief handle of the shader program to use when drawing the plane
    GLuint _shaderProgramHandle;
    /// \brief stores the uniform locations needed for the plan information
    struct ShaderProgramUniformLocations {
        /// \brief location of the precomputed ModelViewProjection matrix
        GLint mvpMtx;
        /// \brief location of the model matrix
        GLint modelMtx;
        /// \brief location of the precomputed Normal matrix
        GLint normalMtx;
        /// \brief location of the material diffuse color
        GLint materialColor;
    } _shaderProgramUniformLocations;

    /// \brief angle to pivot our ghost at
    GLfloat _ghostPivotAngle;
    /// \brief pivot speed
    const GLfloat _ghostPivotSpeed;

    /// \brief color the ghost's body
    const glm::vec3 _colorBody;
    /// \brief amount to scale the ghost's body by
    const glm::vec3 _scaleBody;
    /// \brief the current angle of the spinning blobs
    GLfloat _blobSpinAngle;
    /// \brief amount to scale the ghost's blobs by
    const glm::vec3 _scaleBlobs;
    /// \brief color the ghost's eyes
    const glm::vec3 _colorEyes;
    /// \brief amount to scale the ghost's eyes by
    const glm::vec3 _scaleEyes;

    /// \brief PI
    static constexpr GLfloat s_PI = glm::pi<GLfloat>();
    /// \brief 2*PI
    static constexpr GLfloat s_2PI = glm::two_pi<GLfloat>();
    /// \brief PI/2
    static constexpr GLfloat s_PI_OVER_2 = glm::half_pi<GLfloat>();

    /// \brief draws just the ghost's body
    /// \param modelMtx existing model matrix to apply to ghost
    /// \param viewMtx camera view matrix to apply to ghost
    /// \param projMtx camera projection matrix to apply to ghost
    void _drawGhostBody(glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx ) const;
    /// \brief draws just the ghost's blobs
    /// \param modelMtx existing model matrix to apply to ghost
    /// \param viewMtx camera view matrix to apply to ghost
    /// \param projMtx camera projection matrix to apply to ghost
    void _drawGhostBlobs(glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx ) const;
    /// \brief draws just the ghost's eyes
    /// \param modelMtx existing model matrix to apply to ghost
    /// \param viewMtx camera view matrix to apply to ghost
    /// \param projMtx camera projection matrix to apply to ghost
    void _drawGhostEyes(glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx ) const;



    /// \brief precomputes the matrix uniforms CPU-side and then sends them
    /// to the GPU to be used in the shader for each vertex.  It is more efficient
    /// to calculate these once and then use the resultant product in the shader.
    /// \param modelMtx model transformation matrix
    /// \param viewMtx camera view matrix
    /// \param projMtx camera projection matrix
    void _computeAndSendMatrixUniforms(const glm::mat4& modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx) const;

};

#endif //A3_GHOST_H
