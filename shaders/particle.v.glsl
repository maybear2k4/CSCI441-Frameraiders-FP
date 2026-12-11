#version 410 core

uniform mat4 mvMatrix;
in vec3 vPos;

void main() {
    gl_Position = mvMatrix * vec4(vPos, 1.0);
}
