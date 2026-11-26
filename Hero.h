//
// Created by May on 10/23/2026.
//

#ifndef A3_HERO_H
#define A3_HERO_H

#include <glad/gl.h>

#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>

/// \brief Creates and renders an animated plane that can fly forward/backwards by having the rear propeller spin
/// \note implementation is an example in hierarchical structuring and connecting an object to a particular shader program
class Hero {
public:
    /// \brief creates a hero model
    /// \param shaderProgramHandle shader program handle that the hero should be drawn using
    /// \param mvpMtxUniformLocation uniform location for the full precomputed MVP matrix
    /// \param normalMtxUniformLocation uniform location for the precomputed Normal matrix
    /// \param materialColorUniformLocation uniform location for the material diffuse color
    Hero( GLuint shaderProgramHandle, GLint mvpMtxUniformLocation, GLint modelMtxUniformLocation, GLint normalMtxUniformLocation, GLint materialColorUniformLocation);


    /// \brief draws the model plane for a given MVP matrix
    /// \param modelMtx existing model matrix to apply to hero
    /// \param viewMtx camera view matrix to apply to hero
    /// \param projMtx camera projection matrix to apply to hero
    /// \note internally uses the provided shader program and sets the necessary uniforms
    /// for the MVP and Normal Matrices as well as the material diffuse color
    void drawHero( glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx) const;

    /// \brief gets the forward direction vector
    glm::vec3 getHeroForwardVector();
    /// \brief get the right direction vector
    glm::vec3 getHeroRightVector();

    /// \brief sets the forward direction vector
    void setHeroForwardVector(glm::vec3 forwardVector);

    /// \brief moves the hero's arms with forward walking
    void walkForward();

    /// \brief turns the hero to the left
    void turnLeft();
    /// \brief turns the hero to the right
    void turnRight();

    /// \brief connects Plane object to a specific shader to render against and where to transfer the uniform values to
    /// \param shaderProgramHandle shader program handle that the plane should be drawn using
    /// \param mvpMtxUniformLocation uniform location for the full precomputed MVP matrix
    /// \param normalMtxUniformLocation uniform location for the precomputed Normal matrix
    /// \param materialColorUniformLocation uniform location for the material diffuse color
    void setProgramUniformLocations( GLuint shaderProgramHandle, GLint mvpMtxUniformLocation, GLint modelMtxUniformLocation, GLint normalMtxUniformLocation, GLint materialColorUniformLocation);


private:
    /// \brief current angle of rotation for the hero's limbs
    GLfloat _limbAngle;
    /// \brief sin iterator
    GLfloat _sinAngle;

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

    /// \brief angle to rotate our hero at
    const GLfloat _rotateHeroAngle;
    /// \brief angle to pivot our hero at
    GLfloat _heroPivotAngle;
    /// \brief pivot speed
    const GLfloat _heroPivotSpeed;

    /// \brief color the hero's body
    const glm::vec3 _colorBody;
    /// \brief amount to scale the hero's body by
    const glm::vec3 _scaleBody;

    /// \brief color the hero's hat
    const glm::vec3 _colorHat;
    /// \brief amount to scale the hero's hat by
    const glm::vec3 _scaleHat;

    /// \brief color the hero's limbs
    const glm::vec3 _colorLimbs;
    /// \brief amount to scale the hero's arms by
    const glm::vec3 _scaleArms;
    /// \brief amount to rotate the plane's wing by
    const GLfloat _rotateArmAngle;
    /// \brief amount to scale the hero's legs by
    const glm::vec3 _scaleLegs;
    /// \brief amount to rotate the plane's wing by
    const GLfloat _rotateLegAngle;

    /// \brief color the hero's head
    const glm::vec3 _colorHead;
    /// \brief amount to scale the hero's head by
    const glm::vec3 _scaleHead;

    /// \brief PI
    static constexpr GLfloat s_PI = glm::pi<GLfloat>();
    /// \brief 2*PI
    static constexpr GLfloat s_2PI = glm::two_pi<GLfloat>();
    /// \brief PI/2
    static constexpr GLfloat s_PI_OVER_2 = glm::half_pi<GLfloat>();

    /// \brief draws just the hero's body
    /// \param modelMtx existing model matrix to apply to hero
    /// \param viewMtx camera view matrix to apply to hero
    /// \param projMtx camera projection matrix to apply to hero
    void _drawHeroBody(glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx ) const;
    /// \brief draws just the hero's head
    /// \param modelMtx existing model matrix to apply to hero
    /// \param viewMtx camera view matrix to apply to hero
    /// \param projMtx camera projection matrix to apply to hero
    void _drawHeroHead(glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx ) const;
    /// \brief draws just the hero's hat
    /// \param modelMtx existing model matrix to apply to hero
    /// \param viewMtx camera view matrix to apply to hero
    /// \param projMtx camera projection matrix to apply to hero
    void _drawHeroHat(glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx ) const;
    /// \brief draws a single arm
    /// \param leftArm true if left arm, false if right arm (controls rotation)
    /// \param modelMtx existing model matrix to apply to hero
    /// \param viewMtx camera view matrix to apply to hero
    /// \param projMtx camera projection matrix to apply to hero
    void _drawHeroArm(bool leftArm, glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx ) const;
    /// \brief draws a single leg
    /// \param leftLeg true if left leg, false if right leg (controls rotation)
    /// \param modelMtx existing model matrix to apply to hero
    /// \param viewMtx camera view matrix to apply to hero
    /// \param projMtx camera projection matrix to apply to hero
    void _drawHeroLeg(bool leftLeg, glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx ) const;

    /// \brief precomputes the matrix uniforms CPU-side and then sends them
    /// to the GPU to be used in the shader for each vertex.  It is more efficient
    /// to calculate these once and then use the resultant product in the shader.
    /// \param modelMtx model transformation matrix
    /// \param viewMtx camera view matrix
    /// \param projMtx camera projection matrix
    void _computeAndSendMatrixUniforms(const glm::mat4& modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx) const;

};

#endif //A3_HERO_H
