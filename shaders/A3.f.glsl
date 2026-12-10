#version 410 core

uniform vec3  materialColor;
uniform vec3  cameraPosition;
uniform vec3  highlightColor;
uniform float materialShininess;

uniform vec3 lightDirection;
uniform vec3 lightColor;

uniform vec3 spotLightPosition;
uniform vec3 spotLightDirection;
uniform vec3 spotLightColor;

layout(location = 0) in vec3 worldPos;
layout(location = 1) in vec3 worldNormal;
layout(location = 0) out vec4 fragColorOut;

// cosines
const float cutOff = 0.9659;
const float outerCutOff = 0.8660;

void main() {

    vec3 norm = normalize(worldNormal);
    vec3 viewDir  = normalize(cameraPosition - worldPos);

    // directional light
    vec3 dirLight = normalize(-lightDirection);

    float diff = max(dot(norm, dirLight), 0.0);

    vec3 ambient  = lightColor * materialColor * 0.2;
    vec3 diffuse  = lightColor * materialColor * diff;

    vec3 halfway = normalize(dirLight + viewDir);
    float spec = (diff > 0.0) ? pow(max(dot(norm, halfway), 0.0), materialShininess) : 0.0;
    vec3 specular = lightColor * highlightColor * spec;

    // spot light
    vec3 spotLight = normalize(spotLightPosition - worldPos);   // fragment -> light
    float theta = dot(spotLight, normalize(-spotLightDirection));

    if (theta > outerCutOff) {
        float epsilon = cutOff - outerCutOff;
        float intensity = clamp((theta - outerCutOff) / epsilon, 0.0, 1.0);

        float spotDiff = max(dot(norm, spotLight), 0.0);
        vec3 spotDiffuse = spotLightColor * materialColor * spotDiff;

        vec3 spotHalfway = normalize(spotLight + viewDir);
        float spotSpec = (spotDiff > 0.0) ? pow(max(dot(norm, spotHalfway), 0.0), materialShininess) : 0.0;
        vec3 spotSpecular = spotLightColor * highlightColor * spotSpec;

        diffuse += spotDiffuse * intensity;
        specular += spotSpecular * intensity;
    }

    fragColorOut = vec4(clamp(ambient + diffuse + specular, 0.0, 1.0), 1.0);

}