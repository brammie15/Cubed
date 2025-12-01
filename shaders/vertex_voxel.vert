#version 450

layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inTexCoord;
layout(location = 3) in vec4 inTangent;
layout(location = 4) in vec4 inColor;

layout(location = 0) out vec3 fragNormal;
layout(location = 1) out vec3 fragPos;
layout(location = 2) out vec2 fragUV;

layout(binding = 0) uniform CameraUBO {
    mat4 view;
    mat4 proj;
    vec3 cameraPos; // camera world position for specular
} camera;

layout(push_constant) uniform PushConstants {
    mat4 model;
} pushConstants;

void main()
{
    // Transform vertex position to world space
    vec4 worldPos = pushConstants.model * vec4(inPos, 1.0);
    fragPos = worldPos.xyz;

    // Transform normal correctly
    mat3 normalMatrix = transpose(inverse(mat3(pushConstants.model)));
    fragNormal = normalize(normalMatrix * inNormal);

    fragUV = inTexCoord;

    gl_Position = camera.proj * camera.view * worldPos;
}
