#ifndef A4_EnemyFrog_H
#define A4_EnemyFrog_H

#include <glad/gl.h>

#include <glm/gtc/type_ptr.hpp>

#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>

/// \brief Creates and renders an animated Frog that can fly forward/backwards by having the rear leg spin
/// \note implementation is an example in hierarchical structuring and connecting an object to a particular shader program
class EnemyFrog {
public:

    /// \brief state accessors
    void setPosition(const glm::vec3& pos) { _position = pos; }
    const glm::vec3& getPosition() const { return _position; }
    void setHeading(const GLfloat heading) { _heading = heading; }
    GLfloat getHeading() const { return _heading; }
    GLfloat getRadius() const { return _radius; }
    void setSpeed(const GLfloat speed) { _speed = speed; }

    /// \brief steps towards player
    void stepToward(const glm::vec3& target);
    /// \brief check colission
    bool collidesWith(const EnemyFrog& other) const;
    /// \brief collide function
    bool collidesWith(const glm::vec3& point, GLfloat radius) const;
    /// \brief self explanatory
    void destroy() { _alive = false; }
    bool isAlive() const { return _alive; }
    /// \brief model matrix placing the enemy at its position and heading
    glm::mat4 getModelMtx() const;

    /// \brief creates a simple Frog that gives the appearance of flight
    /// \param shaderProgramHandle shader program handle that the Frog should be drawn using
    /// \param mvpMtxUniformLocation uniform location for the full precomputed MVP matrix
    /// \param normalMtxUniformLocation uniform location for the precomputed Normal matrix
    /// \param materialColorUniformLocation uniform location for the material diffuse color
    EnemyFrog( GLuint shaderProgramHandle, GLint mvpMtxUniformLocation, GLint normalMtxUniformLocation, GLint materialColorUniformLocation );

    /// \brief draws the model Frog for a given MVP matrix
    /// \param modelMtx existing model matrix to apply to Frog
    /// \param viewMtx camera view matrix to apply to Frog
    /// \param projMtx camera projection matrix to apply to Frog
    /// \note internally uses the provided shader program and sets the necessary uniforms
    /// for the MVP and Normal Matrices as well as the material diffuse color
    void drawFrog( glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx ) const;

    void setFrogForwardVector(glm::vec3 forwardVector);

    glm::vec3 getForwardVector() const;

    /// \brief simulates the Frog flying forward by rotating the leg clockwise
    void flyForward();
    /// \brief simulates the Frog flying backward by rotating the leg counter-clockwise
    void flyBackward();

    /// \brief simulates the Frog flying forward by rotating the leg clockwise
    void flyForwardSlow();
    /// \brief simulates the Frog flying backward by rotating the leg counter-clockwise
    void flyBackwardSlow();

    void setHeading(const glm::vec3& newHeading);

    glm::vec3 _position = glm::vec3(0.0f);
    GLfloat _heading = 0.0f;

    /// \brief connects Frog object to a specific shader to render against and where to transfer the uniform values to
    /// \param shaderProgramHandle shader program handle that the Frog should be drawn using
    /// \param mvpMtxUniformLocation uniform location for the full precomputed MVP matrix
    /// \param normalMtxUniformLocation uniform location for the precomputed Normal matrix
    /// \param materialColorUniformLocation uniform location for the material diffuse color
    void setProgramUniformLocations( GLuint shaderProgramHandle, GLint mvpMtxUniformLocation, GLint normalMtxUniformLocation, GLint materialColorUniformLocation );

private:

    /// \brief current angle of rotation for the leg
    GLfloat _legAngle;
    /// \brief one rotation step
    const GLfloat _legAngleRotationSpeed;

    GLfloat _speed = 0.5f;
    GLfloat _stepDistance = 0.1f;
    // hitbox radius
    GLfloat _radius = 0.2f;
    bool _alive = true;

    /// \brief handle of the shader program to use when draArm the Frog
    GLuint _shaderProgramHandle;
    /// \brief stores the uniform locations needed for the plan information
    struct ShaderProgramUniformLocations {
        /// \brief location of the precomputed ModelViewProjection matrix
        GLint mvpMtx;
        /// \brief location of the precomputed Normal matrix
        GLint normalMtx;
        /// \brief location of the material diffuse color
        GLint materialColor;
    } _shaderProgramUniformLocations;

    /// \brief angle to rotate our Frog at
    const GLfloat _rotateFrogAngle;
    const GLfloat _rotatelegAngle;

    /// \brief color the Frog's body
    const glm::vec3 _colorBody;
    /// \brief amount to scale the Frog's body by
    const glm::vec3 _scaleBody;

    /// \brief color the Frog's Arm
    const glm::vec3 _colorArm;
    /// \brief amount to scale the Frog's Arm by
    const glm::vec3 _scaleArm;
    /// \brief amount to rotate the Frog's Arm by
    const GLfloat _rotateArmAngle;

    /// \brief color the Frog's nose
    const glm::vec3 _colorNose;
    /// \brief amount to rotate the Frog's nose by
    const GLfloat _rotateNoseAngle;

    /// \brief color the Frog's leg
    const glm::vec3 _colorleg;
    /// \brief amount to scale the Frog's leg by
    const glm::vec3 _scaleleg;
    const glm::vec3 _scalefoot;
    /// \brief amount to translate the Frog's leg by
    const glm::vec3 _transleg;

    /// \brief color the Frog's tail
    const glm::vec3 _colorTail;

    /// \brief PI
    static constexpr GLfloat s_PI = glm::pi<GLfloat>();
    /// \brief 2*PI
    static constexpr GLfloat s_2PI = glm::two_pi<GLfloat>();
    /// \brief PI/2
    static constexpr GLfloat s_PI_OVER_2 = glm::half_pi<GLfloat>();

    /// \brief draws just the Frog's body
    /// \param modelMtx existing model matrix to apply to Frog
    /// \param viewMtx camera view matrix to apply to Frog
    /// \param projMtx camera projection matrix to apply to Frog
    void _drawFrogBody(glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx ) const;
    /// \brief draws a single Arm
    /// \param leftArm true if left Arm, false if right Arm (controls rotation)
    /// \param modelMtx existing model matrix to apply to Frog
    /// \param viewMtx camera view matrix to apply to Frog
    /// \param projMtx camera projection matrix to apply to Frog
    void _drawFrogArm(bool leftArm, glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx ) const;
    /// \brief draws the nose of the Frog
    /// \param modelMtx existing model matrix to apply to Frog
    /// \param viewMtx camera view matrix to apply to Frog
    /// \param projMtx camera projection matrix to apply to Frog
    void _drawFrogNose(glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx ) const;
    /// \brief draws the two leg pieces
    /// \param modelMtx existing model matrix to apply to Frog
    /// \param viewMtx camera view matrix to apply to Frog
    /// \param projMtx camera projection matrix to apply to Frog
    void _drawFrogleg(const bool leftArm, glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx ) const;
    void _drawFrogFeet(const bool leftArm, glm::mat4 modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx ) const;
    /// \brief draws the tail of the Frog
    /// \param modelMtx existing model matrix to apply to Frog
    /// \param viewMtx camera view matrix to apply to Frog
    /// \param projMtx camera projection matrix to apply to Frog
    void _drawFrogTail(const glm::mat4& modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx ) const;

    /// \brief precomputes the matrix uniforms CPU-side and then sends them
    /// to the GPU to be used in the shader for each vertex.  It is more efficient
    /// to calculate these once and then use the resultant product in the shader.
    /// \param modelMtx model transformation matrix
    /// \param viewMtx camera view matrix
    /// \param projMtx camera projection matrix
    void _computeAndSendMatrixUniforms(const glm::mat4& modelMtx, const glm::mat4& viewMtx, const glm::mat4& projMtx) const;
};


#endif//LAB05_EnemyFrog_H
