#include "ForwardPass.h"
#include "ForwardPass.h"

#include <array>
#include <stdexcept>

#include "Descriptors/DescriptorSetLayout.h"
#include "Descriptors/DescriptorWriter.h"
#include "glm/ext/matrix_transform.hpp"
#include "Rendering/Pipeline.h"
#include "Resources/Buffer.h"
#include "Utils/DebugLabel.h"
#include "Utils/ResourceManager.h"

ForwardPass::ForwardPass(Device& deviceRef, Swapchain& swapchain, Scene* scene): m_device{deviceRef}, m_uniformBuffer{deviceRef}, m_swapchain{swapchain} {
    m_descriptorPool = DescriptorPool::Builder(m_device)
            .SetName("BlitPass Descriptor Pool")
            .setMaxSets(Swapchain::MAX_FRAMES_IN_FLIGHT * 2)
            .addPoolSize(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, Swapchain::MAX_FRAMES_IN_FLIGHT * 3)
            .addPoolSize(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, Swapchain::MAX_FRAMES_IN_FLIGHT * 2)
            .build();

    m_descriptorSetLayout = DescriptorSetLayout::Builder(m_device)
            .addBinding(0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT) // Uniform buffer binding
            .addBinding(1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT)
            .build();

    const std::array<VkDescriptorSetLayout, 1> descriptorSetLayouts = {
        m_descriptorSetLayout->getDescriptorSetLayout()
    };

    VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
    pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipelineLayoutInfo.setLayoutCount = static_cast<uint32_t>(descriptorSetLayouts.size());
    pipelineLayoutInfo.pSetLayouts = descriptorSetLayouts.data();

    VkPushConstantRange pushConstantRange{};
    pushConstantRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    pushConstantRange.offset = 0;
    pushConstantRange.size = sizeof(PushConstant);
    pipelineLayoutInfo.pushConstantRangeCount = 1;
    pipelineLayoutInfo.pPushConstantRanges = &pushConstantRange;


    if (vkCreatePipelineLayout(m_device.device(), &pipelineLayoutInfo, nullptr, &m_pipelineLayout) !=
        VK_SUCCESS) {
        throw std::runtime_error("failed to create pipeline layout!");
    }

    PipelineConfigInfo pipelineConfig{};
    Pipeline::DefaultPipelineConfigInfo(pipelineConfig);
    pipelineConfig.name = "ForwardPass Pipeline";
    // pipelineConfig.depthStencilInfo.depthCompareOp = VK_COMPARE_OP_GREATER;

    pipelineConfig.pipelineLayout = m_pipelineLayout;
    pipelineConfig.colorAttachments = {swapchain.GetSwapChainImageFormat()};
    pipelineConfig.vertexBindingDescriptions = Vertex3D::GetBindingDescription();
    pipelineConfig.vertexAttributeDescriptions = Vertex3D::GetAttributeDescriptions();

    pipelineConfig.depthStencilInfo.depthTestEnable = VK_TRUE;
    pipelineConfig.depthStencilInfo.depthWriteEnable = VK_TRUE;
    pipelineConfig.depthStencilInfo.depthCompareOp = VK_COMPARE_OP_LESS;
    pipelineConfig.depthAttachment = swapchain.GetDepthImage(0).GetFormat();

    pipelineConfig.rasterizationInfo.cullMode = VK_CULL_MODE_NONE;

    pipelineConfig.depthAttachment = swapchain.GetDepthImage(0).GetFormat();

    m_pipeline = std::make_unique<Pipeline>(
        m_device,
        "shaders/vertex_voxel.vert.spv",
        "shaders/fragment_voxel.frag.spv",
        pipelineConfig
    );

    m_descriptorSets.resize(Swapchain::MAX_FRAMES_IN_FLIGHT);

    for (size_t i = 0; i < Swapchain::MAX_FRAMES_IN_FLIGHT; i++) {
        // Allocate descriptor set
        m_descriptorPool->allocateDescriptor(m_descriptorSetLayout->getDescriptorSetLayout(), m_descriptorSets[i]);

        auto bufferInfo = m_uniformBuffer.getDescriptorBufferInfo(i);

        auto descripinfo = scene->GetVoxelWorld()->m_atlasTexture->descriptorInfo();

        DescriptorWriter(*m_descriptorSetLayout, *m_descriptorPool)
                .writeBuffer(0, &bufferInfo)
                .writeImage(1, &descripinfo)
                .build(m_descriptorSets[i]);
    }
}

ForwardPass::~ForwardPass() {
    vkDestroyPipelineLayout(m_device.device(), m_pipelineLayout, nullptr);
    m_descriptorPool.reset();
    m_descriptorSetLayout.reset();
    m_pipeline.reset();
}


void ForwardPass::Record(const FrameContext& context) {
    const uint32_t imageIndex = context.frameIndex;
    const auto commandBuffer = context.commandBuffer;

    UniformBufferData ubo{};
    ubo.view = context.camera.GetViewMatrix();
    ubo.proj = context.camera.GetProjectionMatrix();
    ubo.proj[1][1] *= -1;
    ubo.cameraPos = context.camera.GetPosition();

    m_uniformBuffer.update(imageIndex, ubo);

    DebugLabel::BeginCmdLabel(
        commandBuffer,
        "Forward Pass",
        {0.8f, 0.2f, 0.2f, 1.0f}
    );

    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipelineLayout, 0, 1, &m_descriptorSets[imageIndex], 0, nullptr);

    m_pipeline->bind(commandBuffer);

    VoxelWorld* world = context.currentScene.GetVoxelWorld();

    for (auto& [coords, chunk]: world->m_chunks) {
        if (!chunk || !chunk->gpu.vertexBuffer || !chunk->gpu.indexBuffer) continue;

        glm::mat4 model = glm::translate(
            glm::mat4(1.0f), glm::vec3(
                coords.x * CHUNK_SIZE,
                coords.y * CHUNK_SIZE,
                coords.z * CHUNK_SIZE
            )
        );

        PushConstant pc{};
        pc.model = model;

        // Push model matrix as push constant
        vkCmdPushConstants(
            commandBuffer,
            m_pipelineLayout,
            VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
            0,
            sizeof(glm::mat4),
            &model
        );

        const VkBuffer buffers[] = {chunk->gpu.vertexBuffer->getBuffer()};
        const VkDeviceSize offsets[] = {0};
        vkCmdBindVertexBuffers(commandBuffer, 0, 1, buffers, offsets);
        vkCmdBindIndexBuffer(commandBuffer, chunk->gpu.indexBuffer->getBuffer(), 0, VK_INDEX_TYPE_UINT32);

        vkCmdDrawIndexed(commandBuffer, chunk->gpu.indexCount, 1, 0, 0, 0);
    }

    DebugLabel::EndCmdLabel(commandBuffer);
}

void ForwardPass::Resize(VkExtent2D newSize) {
}
