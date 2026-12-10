#include "Particle.h"

Particle::Particle(glm::vec3 position) : _position(position) {
    // construct
}

void Particle::update() {
    _position += glm::vec3(0.f, 0.05f, 0.f);
}

glm::vec3 Particle::getPosition() const {
    return _position;
}
