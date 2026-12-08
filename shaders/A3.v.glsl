#version 410 core

uniform mat4 mvpMatrix;
uniform mat4 modelMtx;
uniform mat3 normalMtx;

layout(location = 0) in vec3 vPos;
layout(location = 1) in vec3 normal;
layout(location = 0) out vec3 worldPos;
layout(location = 1) out vec3 worldNormal;

void main() {
    gl_Position = mvpMatrix * vec4(vPos, 1.0);

    // convert to world view
    worldPos = vec3(modelMtx * vec4(vPos, 1.0));
    worldNormal = normalMtx * normal;
}