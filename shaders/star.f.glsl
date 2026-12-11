#version 410 core

uniform vec3 glowColor;

in vec2 glowCoord;
in float fAlpha;

out vec4 fragColorOut;

void main() {
    float r = length(glowCoord);
    if (r > 1.0) discard;

    // soft falloff toward the edge
    float glow = pow(1.0 - r, 2.0);
    fragColorOut = vec4(glowColor, glow * fAlpha);
}
