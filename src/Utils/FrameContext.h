#ifndef FRAMECONTEXT_H
#define FRAMECONTEXT_H

#include "Camera.h"
#include "Core/Device.h"
#include "World/Scene.h"

struct FrameContext {
    int frameIndex{};
    float frameTime{};
    VkCommandBuffer commandBuffer{};
    Camera& camera;
    Scene& currentScene;
};

#endif //FRAMECONTEXT_H
