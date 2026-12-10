#version 410 core

uniform vec3  materialColor;
uniform vec3  lightDirection;
uniform vec3  lightColor;
uniform vec3  cameraPosition;
uniform vec3  highlightColor;
uniform float materialShininess;

layout(location = 0) in vec3 worldPos;
layout(location = 1) in vec3 worldNormal;
layout(location = 0) out vec4 fragColorOut;

void main() {
    vec3 norm     = normalize(worldNormal);
    vec3 lightDir = normalize(-lightDirection);
    vec3 viewDir  = normalize(cameraPosition - worldPos);

    vec3 ambient = lightColor * materialColor * 0.2;

    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = lightColor * materialColor * diff;

    vec3 halfway = normalize(lightDir + viewDir);
    float spec = (diff > 0.0) ? pow(max(dot(norm, halfway), 0.0), materialShininess) : 0.0;
    vec3 specular = lightColor * highlightColor * spec;

    fragColorOut = vec4(clamp(diffuse + ambient + specular, 0.0, 1.0), 1.0);
}