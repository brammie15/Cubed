#version 450

layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inTexCoord;
layout(location = 3) in vec4 inTangent;
layout(location = 4) in vec4 inColor;

layout(location = 0) out vec3 fragNormal;
layout(location = 1) out vec3 fragPos;

layout(binding = 0) uniform CameraUBO {
    mat4 view;
    mat4 proj;
} camera;

layout(push_constant) uniform PushConstants {
    mat4 model;
} pushConstants;

void main()
{
    gl_Position = camera.proj * camera.view * pushConstants.model * vec4(inPos, 1.0);
    fragPos = vec3(vec4(inPos, 1.0));
    fragNormal = inNormal;
}