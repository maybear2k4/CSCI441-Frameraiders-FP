#version 410 core

uniform vec3 materialColor;
uniform vec3 lightSource;
uniform vec3 lightColor;
uniform vec3 cameraPos;

layout(location = 0) in vec3 worldPos;
layout(location = 1) in vec3 worldNormal;
layout(location = 0) out vec4 fragColorOut;

void main() {
    vec3 norm = normalize(worldNormal);
    vec3 lightDir = normalize(-lightSource);
    vec3 viewDir = normalize(cameraPos - worldPos);

    // ambient
    vec3 ambient = lightColor * materialColor * 0.2;
    // diffuse
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = lightColor * materialColor * diff;
    // specular
    vec3 halfway = normalize(lightDir + viewDir);
    float reflectance = 29.0;
    float spec = (diff > 0.0) ? pow(max(dot(norm, halfway), 0.0), reflectance) : 0.0;
    vec3 specular = lightColor * 0.5 * spec;


    // final color
    fragColorOut = vec4(clamp(diffuse + ambient + specular, 0.0, 1.0), 1.0);
}