#ifndef FORWARDPASS_H
#define FORWARDPASS_H

#include "Core/Device.h"
#include "Descriptors/DescriptorPool.h"

#include <glm/glm.hpp>

#include "Descriptors/DescriptorSetLayout.h"
#include "Rendering/Pipeline.h"
#include "Resources/Image.h"
#include "Resources/UniformBuffer.h"
#include "World/Scene.h"
#include "Utils/FrameContext.h"

class ForwardPass final {
public:
    explicit ForwardPass(Device& deviceRef, Swapchain& swapchain, Scene* scene);

    ~ForwardPass();

    // Record render commands into the provided command buffer/frame context
    void Record(const FrameContext& context);

    void Resize(VkExtent2D newSize);

    struct alignas(16) UniformBufferData {
        glm::mat4 view;
        glm::mat4 proj;
        glm::vec3 cameraPos;
    };

    struct PushConstant {
        glm::mat4 model;
    };

private:
    Device& m_device;
    Swapchain& m_swapchain;
    uint32_t m_framesInFlight{1};

    std::unique_ptr<DescriptorPool> m_descriptorPool;

    std::unique_ptr<DescriptorSetLayout> m_descriptorSetLayout;
    VkPipelineLayout m_pipelineLayout{VK_NULL_HANDLE};

    std::unique_ptr<Pipeline> m_pipeline;

    vov::UniformBuffer<UniformBufferData> m_uniformBuffer;

    std::vector<VkDescriptorSet> m_descriptorSets{};
};

#endif // FORWARDPASS_H
