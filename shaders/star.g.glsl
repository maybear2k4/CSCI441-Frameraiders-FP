#version 410 core

layout(points) in;
layout(triangle_strip, max_vertices = 4) out;

uniform mat4 projMtx;

in float gSize[];
in float gAlpha[];

out vec2 glowCoord;
out float fAlpha;

void emitCorner(vec2 corner) {
    gl_Position = projMtx * (gl_in[0].gl_Position + vec4(corner * gSize[0], 0.0, 0.0));
    glowCoord = corner;
    fAlpha = gAlpha[0];
    EmitVertex();
}

void main() {
    emitCorner(vec2(-1.0, -1.0));
    emitCorner(vec2(-1.0,  1.0));
    emitCorner(vec2( 1.0, -1.0));
    emitCorner(vec2( 1.0,  1.0));
    EndPrimitive();
}
