#ifndef A4_PARTICLE_H
#define A4_PARTICLE_H

#include <glad/gl.h>
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>


class Particle {

public:

    Particle(glm::vec3 position);
    void update();
    glm::vec3 getPosition() const;

private:

    glm::vec3 _position;

};

#endif //A4_PARTICLE_H
