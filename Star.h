#ifndef A4_STAR_H
#define A4_STAR_H

#include <vector>

#include <glad/gl.h>
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>

/// \brief one glow particle for the star shader
struct StarParticleVertex {
    glm::vec3 center;
    /// \brief camera-space offset from center
    glm::vec2 offset;
    GLfloat size;
    GLfloat alpha;
};

/// \brief solid four-point star enemy with glow
class Star {
public:
    explicit Star(glm::vec3 position);

    void update();
    /// \brief turns toward target, returns this frame's move
    glm::vec3 computeStep(const glm::vec3& target);
    void appendParticles(std::vector<StarParticleVertex>& out) const;

    /// \brief position including hover bob
    glm::vec3 getDrawPosition() const;
    GLfloat getHeadingAngle() const;

    glm::vec3 position;

    static constexpr GLfloat RADIUS = 1.5f;
    static constexpr GLfloat HOVER_HEIGHT = 7.0f;
    static constexpr GLfloat ARM_LENGTH = 3.6f;

private:
    GLfloat _headingAngle;
    GLfloat _pulsePhase;
    GLfloat _bobPhase;

    /// \brief slightly slower than the hero (0.25)
    static constexpr GLfloat SPEED = 0.06f;
    static constexpr GLfloat MAX_TURN = 0.1f;
};

#endif //A4_STAR_H