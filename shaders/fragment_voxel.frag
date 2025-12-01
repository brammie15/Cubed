#version 450

layout(location = 0) in vec3 fragNormal;
layout(location = 1) in vec3 fragPos;
layout(location = 2) in vec2 fragUV;

layout(location = 0) out vec4 outColor;
layout(binding = 1) uniform sampler2D atlas;

// Hemisphere lighting colors
const vec3 skyColor = vec3(0.6, 0.7, 0.9);     // light from above
const vec3 groundColor = vec3(0.3, 0.25, 0.2); // reflected light from below

layout(binding = 0) uniform CameraUBO {
    mat4 view;
    mat4 proj;
    vec3 cameraPos;
} camera;

void main()
{
    // Normalize normal
    vec3 normal = normalize(fragNormal);

    // Dot with “up” to get top-facing weight
    float diff = normal.y * 0.5 + 0.5; // remap from [-1,1] to [0,1]

    // Hemisphere light: mix between ground and sky color
    vec3 hemiLight = mix(groundColor, skyColor, diff);

    // Apply texture
    vec3 texColor = texture(atlas, fragUV).rgb;
    vec3 color = texColor * hemiLight;

    // Clamp to avoid over-bright pixels
    color = clamp(color, 0.0, 1.0);

    outColor = vec4(color, 1.0);
}
