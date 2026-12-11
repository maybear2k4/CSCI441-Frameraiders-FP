#version 410 core

uniform mat4 viewMtx;

in vec3 vCenter;
// camera-space offset, so particles face camera
in vec2 vOffset;
in float vSize;
in float vAlpha;

out float gSize;
out float gAlpha;

void main() {
    gl_Position = viewMtx * vec4(vCenter, 1.0) + vec4(vOffset, 0.0, 0.0);
    gSize = vSize;
    gAlpha = vAlpha;
}
