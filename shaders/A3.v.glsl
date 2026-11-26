#version 410 core

// uniform inputs
uniform mat4 mvpMatrix;                 // the precomputed Model-View-Projection Matrix
uniform mat4 modelMtx;
uniform vec3 materialColor;             // the material color for our vertex (& thus whole object)

uniform vec3 lightDirection;
uniform vec3 lightColor;

uniform vec3 pointLightPosition;        // point light settings
uniform vec3 pointLightColor;

uniform vec3 spotLightPosition;         // spot light settings
uniform vec3 spotLightDirection;
uniform vec3 spotLightColor;

uniform vec3 cameraPosition;            // used for calculations of specular lighting
uniform vec3 highlightColor;
uniform float materialShininess;

uniform mat3 normalMatrix;

// attribute inputs
layout(location = 0) in vec3 vPos;      // the position of this specific vertex in object space

layout(location = 1) in vec3 vNormal;

// varying outputs
layout(location = 0) out vec3 color;    // color to apply to this vertex

void main() {

    // POSITIONAL OPERATIONS

    // transform & output the vertex in clip space
    gl_Position = mvpMatrix * vec4(vPos, 1.0);

    // get the world coordinates of the vertex
    vec3 worldCoordinates = (modelMtx * vec4(vPos, 1.0)).xyz;

    // DIRECTIONAL LIGHT OPERATIONS

    vec3 calculatedDirection = -1.0 * normalize(lightDirection);

    vec3 multipliedNormal = normalize(normalMatrix * vNormal);

    // calculate view direction
    vec3 viewDirection = normalize(cameraPosition - worldCoordinates);

    // calculate reflection direction
    vec3 reflectionDirection = reflect(-calculatedDirection, multipliedNormal);

    // calculate highlight intensity
    float highlightIntensity = pow(max(dot(reflectionDirection, viewDirection), 0.0), materialShininess);

    // calculate specular lighting using highlight color, highlight intensity, and light color
    vec3 specularColor = highlightColor * highlightIntensity * lightColor;

    // ambient lighting, honestly just coded this into the shader since its the same for all objects
    vec3 ambientLightColor = vec3(1.0, 1.0, 1.0);
    float ambientStrength = 0.15;
    vec3 ambientColor = ambientLightColor * ambientStrength * materialColor;

    // assign the diffuse color for this vertex
    vec3 calculatedColor = lightColor * materialColor * max(dot(calculatedDirection, multipliedNormal), 0.0);

    // POINT LIGHT OPERATIONS

    // attenuation variables (reused for spotlight)
    float linear = 0.01;
    float quadratic = 0.005;

    // direction and distance values
    vec3 pointDir = normalize(pointLightPosition - worldCoordinates);
    float pointDist = length(pointLightPosition - worldCoordinates);

    // calculate attenuation
    float pointAttenuation = 1.0 / (1.0 + (linear * pointDist) + (quadratic * pointDist * pointDist));

    // point diffuse
    vec3 pointDiffuseColor = pointAttenuation * pointLightColor * materialColor * max(dot(pointDir, multipliedNormal), 0.0);

    // point specular
    vec3 pointReflect = reflect(-pointDir, multipliedNormal);
    float pointHighlightIntensity = pow(max(dot(pointReflect, viewDirection), 0.0), materialShininess);
    vec3 pointSpecularColor = pointAttenuation * pointLightColor * highlightColor * pointHighlightIntensity;

    // point ambient (very low intensity cause idk if this is even necessary)
    float pointAmbientStrength = 0.05;
    vec3 pointAmbientColor = pointAttenuation * pointLightColor * pointAmbientStrength * materialColor;

    // SPOT LIGHT OPERATIONS

    // cutoff variables (attentuation variables are reused)
    float incutoff = cos(radians(20.0));
    float outcutoff = cos(radians(25.0));

    // direction and distance values
    vec3 spotDir = normalize(spotLightPosition - worldCoordinates);
    float spotDist = length(spotLightPosition - worldCoordinates);

    // calculate attenuation
    float spotAttenuation = 1.0 / (1.0 + (linear * spotDist) + (quadratic * spotDist * spotDist));

    // calculating if the vertex is in the spotlight, including soft edges
    float inSpotLight = dot(spotDir, normalize(-spotLightDirection));
    float edge = incutoff - outcutoff;
    float spotIntensity = clamp((inSpotLight - outcutoff) / edge, 0.0, 1.0);

    // spot diffuse
    vec3 spotDiffuseColor = spotAttenuation * materialColor * spotIntensity * spotLightColor * max(dot(spotDir, multipliedNormal), 0.0);

    // spot specular
    vec3 spotReflect = reflect(-spotDir, multipliedNormal);
    float spotHighlightIntensity = pow(max(dot(spotReflect, viewDirection), 0.0), materialShininess);
    vec3 spotSpecularColor = spotAttenuation * spotLightColor * highlightColor * spotHighlightIntensity * spotIntensity;

    // spot ambient (very low intensity cause idk if this is even necessary)
    float spotAmbientStrength = 0.05;
    vec3 spotAmbientColor = spotAttenuation * spotLightColor * spotAmbientStrength * materialColor * spotIntensity;

    // FINAL COLOR SUMMATION

    // add all light components together
    color = calculatedColor + specularColor + ambientColor + pointDiffuseColor + pointSpecularColor + pointAmbientColor + spotDiffuseColor + spotSpecularColor + spotAmbientColor;

}
