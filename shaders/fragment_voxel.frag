#version 450

layout(location = 0) in vec3 fragNormal;
layout(location = 1) in vec3 fragPos;

layout(location = 0) out vec4 outColor;

// Light properties (you can make these uniforms for more flexibility)
const vec3 lightPos = vec3(5.0, 5.0, 5.0);
const vec3 lightColor = vec3(1.0, 1.0, 1.0);
const vec3 baseColor = vec3(1.0, 0.0, 0.0); // red
const float ambientStrength = 0.1;

void main()
{
    // Normalize the normal
    vec3 normal = normalize(fragNormal);

    // Calculate light direction
    vec3 lightDir = normalize(lightPos - fragPos);

    // Lambertian reflectance (diffuse)
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 diffuse = diff * lightColor;

    // Ambient lighting
    vec3 ambient = ambientStrength * lightColor;

    // Combine lighting
    vec3 result = (ambient + diffuse) * baseColor;

    outColor = vec4(result, 1.0);
}