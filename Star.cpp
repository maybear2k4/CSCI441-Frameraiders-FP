#include "Star.h"

#include <cmath>
#include <random>

namespace
{
    GLfloat randRange(const GLfloat lo, const GLfloat hi)
    {
        static std::mt19937 rng(std::random_device{}());
        std::uniform_real_distribution<GLfloat> dist(lo, hi);
        return dist(rng);
    }

    GLfloat wrapAngle(GLfloat angle)
    {
        while (angle > glm::pi<GLfloat>()) angle -= glm::two_pi<GLfloat>();
        while (angle < -glm::pi<GLfloat>()) angle += glm::two_pi<GLfloat>();
        return angle;
    }
}

Star::Star(const glm::vec3 position)
    : position(position),
      _headingAngle(randRange(0.0f, glm::two_pi<GLfloat>())),
      _pulsePhase(randRange(0.0f, glm::two_pi<GLfloat>())),
      _bobPhase(randRange(0.0f, glm::two_pi<GLfloat>()))
{
}

void Star::update()
{
    _pulsePhase += 0.08f;
    _bobPhase += 0.05f;
}

glm::vec3 Star::computeStep(const glm::vec3& target)
{
    glm::vec3 toTarget = target - position;
    toTarget.y = 0.0f;

    GLfloat turnAmount = 0.0f;
    if (glm::length(toTarget) > 0.001f)
    {
        const GLfloat desiredAngle = std::atan2(toTarget.x, toTarget.z);
        turnAmount = wrapAngle(desiredAngle - _headingAngle);
        _headingAngle = wrapAngle(_headingAngle + glm::clamp(turnAmount, -MAX_TURN, MAX_TURN));
    }

    // slow down on sharp turns
    const GLfloat speedScale = glm::max(0.3f, std::cos(glm::min(std::abs(turnAmount), glm::half_pi<GLfloat>())));
    return glm::vec3(std::sin(_headingAngle), 0.0f, std::cos(_headingAngle)) * (SPEED * speedScale);
}

void Star::appendParticles(std::vector<StarParticleVertex>& out) const
{
    const GLfloat pulse = 1.0f + 0.12f * std::sin(_pulsePhase);
    // halo behind the solid body
    out.push_back({getDrawPosition(), glm::vec2(0.0f), 5.0f * pulse, 0.7f});
}

glm::vec3 Star::getDrawPosition() const
{
    return position + glm::vec3(0.0f, std::sin(_bobPhase) * 0.6f, 0.0f);
}

GLfloat Star::getHeadingAngle() const
{
    return _headingAngle;
}