#ifndef CHUNK_H
#define CHUNK_H
#include <memory>
#include <vector>

#include "Resources/Buffer.h"
#include "Resources/Vertex3D.h"

constexpr int CHUNK_SIZE = 16;

struct ChunkGPU
{
    std::unique_ptr<Buffer> vertexBuffer{};
    std::unique_ptr<Buffer> indexBuffer{};
    uint32_t indexCount{};
};

struct Chunk
{
    // CPU voxel data
    uint8_t blocks[CHUNK_SIZE][CHUNK_SIZE][CHUNK_SIZE]{};

    // CPU mesh data
    std::vector<Vertex3D> vertices{};
    std::vector<uint32_t> indices{};

    // GPU data
    ChunkGPU gpu{};
};

#endif //CHUNK_H
