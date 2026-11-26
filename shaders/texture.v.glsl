#version 410 core

// uniform inputs
uniform mat4 mvpMatrix;

// attribute inputs
layout(location = 0) in vec3 vPos;
layout(location = 2) in vec2 tCoordAttr;

// varying outputs
out vec3 tCoordVar;

void main() {
    gl_Position = mvpMatrix * vec4(vPos, 1.0);

    tCoordVar = vPos;
}