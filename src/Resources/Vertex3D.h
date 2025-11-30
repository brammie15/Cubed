#ifndef VERTEX3D_H
#define VERTEX3D_H

#include <vulkan/vulkan.h>
#include <array>
#include <glm/glm.hpp>

struct Vertex3D
{
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 uv;
    glm::vec3 tangent;
    glm::vec4 color;

    static std::vector<VkVertexInputBindingDescription> GetBindingDescription()
    {
        std::vector<VkVertexInputBindingDescription> bindingDescriptions(1);
        bindingDescriptions[0].binding = 0;
        bindingDescriptions[0].stride = sizeof(Vertex3D);
        bindingDescriptions[0].inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
        return bindingDescriptions;
    }

    static std::vector<VkVertexInputAttributeDescription> GetAttributeDescriptions()
    {
        std::vector<VkVertexInputAttributeDescription> attributeDescriptions{};

        attributeDescriptions.push_back({0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex3D, position)}); // Position
        attributeDescriptions.push_back({1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex3D, normal)});   // Normal
        attributeDescriptions.push_back({2, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(Vertex3D, uv)});            // UV
        attributeDescriptions.push_back({3, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex3D, tangent)}); // Tangent
        attributeDescriptions.push_back({4, 0, VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(Vertex3D, color)}); // Color

        return attributeDescriptions;
    }

    // Optional: Equality operator for deduplication via hashmap
    bool operator==(const Vertex3D& other) const
    {
        return position == other.position &&
               normal   == other.normal   &&
               uv       == other.uv       &&
               tangent  == other.tangent  &&
               color    == other.color;
    }
};

#endif //VERTEX3D_H
