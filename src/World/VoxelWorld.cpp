#include "VoxelWorld.h"

#include <cmath>

#include "Scene.h"
#include "Utils/FastNoiseLite.h"
#include "Utils/ResourceManager.h"
#include "Descriptors/DescriptorWriter.h"
#include "Utils/VoxelMesher.h"

namespace {
    constexpr int kViewDistance = 2;
}

VoxelWorld::VoxelWorld(Device& device, Scene& scene)
    : m_device(device) {
    m_atlasTexture = ResourceManager::GetInstance().LoadImage(
        m_device,
        "resources/atlas.png",
        VK_FORMAT_R8G8B8A8_SRGB,
        VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
        VMA_MEMORY_USAGE_GPU_ONLY
    );

    scene.GetCamera().OnLeftClick.Subscribe([this] (Camera* camera) {
        // VoxelWorld decides what to do
        glm::vec3 pos = camera->GetPosition();
        glm::vec3 dir = camera->GetForward();
        glm::ivec3 hitBlock = RaycastBlock(pos, dir, 5.0f);
        if (hitBlock != glm::ivec3(-1)) {
            BreakBlock(hitBlock.x, hitBlock.y, hitBlock.z);
        }
    });

    scene.GetCamera().OnRightClick.Subscribe([this] (Camera* camera) {
        glm::vec3 pos = camera->GetPosition();
        glm::vec3 dir = camera->GetForward();

        // We need to find both the hit block and the face normal
        auto [hitBlock, hitNormal] = RaycastBlockWithNormal(pos, dir, 5.0f);

        if (hitBlock != glm::ivec3(-1)) {
            PlaceBlock(hitBlock, hitNormal, BLOCK_DIRT); // Example: place dirt block
        }
    });
}

void VoxelWorld::PlaceBlock(const glm::ivec3& hitBlock, const glm::vec3& hitNormal, uint8_t blockID) {
    // Compute world position to place the new block
    glm::ivec3 placePos = hitBlock + glm::ivec3(hitNormal);
    SetBlockWorld(placePos.x, placePos.y, placePos.z, blockID);
}

VoxelWorld::~VoxelWorld() {
}

void VoxelWorld::UpdateChunkStreaming(glm::vec3 playerPos) {
    const int pcx = static_cast<int>(std::floor(playerPos.x / CHUNK_SIZE));
    const int pcz = static_cast<int>(std::floor(playerPos.z / CHUNK_SIZE));

    for (int x = pcx - kViewDistance; x <= pcx + kViewDistance; ++x)
        for (int z = pcz - kViewDistance; z <= pcz + kViewDistance; ++z)
            LoadChunk(x, 0, z);
}

void VoxelWorld::SetBlockWorld(int wx, int wy, int wz, uint8_t blockID) {
    const int cx = WorldToChunk(wx);
    const int cy = WorldToChunk(wy);
    const int cz = WorldToChunk(wz);

    auto it = m_chunks.find({cx, cy, cz});
    if (it == m_chunks.end())
        return; // chunk not loaded

    Chunk* chunk = it->second.get();
    const int lx = WorldToLocal(wx);
    const int ly = WorldToLocal(wy);
    const int lz = WorldToLocal(wz);

    if (lx < 0 || lx >= CHUNK_SIZE ||
        ly < 0 || ly >= CHUNK_SIZE ||
        lz < 0 || lz >= CHUNK_SIZE)
        return;

    chunk->blocks[lx][ly][lz] = blockID;

    // Rebuild this chunk mesh
    RebuildChunkMesh(chunk);

    // Optionally rebuild neighboring chunks if the block was at the edge
    if (lx == 0) RebuildNeighborChunk(cx - 1, cy, cz);
    if (lx == CHUNK_SIZE - 1) RebuildNeighborChunk(cx + 1, cy, cz);
    if (ly == 0) RebuildNeighborChunk(cx, cy - 1, cz);
    if (ly == CHUNK_SIZE - 1) RebuildNeighborChunk(cx, cy + 1, cz);
    if (lz == 0) RebuildNeighborChunk(cx, cy, cz - 1);
    if (lz == CHUNK_SIZE - 1) RebuildNeighborChunk(cx, cy, cz + 1);
}

void VoxelWorld::BreakBlock(int wx, int wy, int wz) {
    SetBlockWorld(wx, wy, wz, 0); // 0 = air / empty
}

glm::ivec3 VoxelWorld::RaycastBlock(const glm::vec3& origin, const glm::vec3& direction, float maxDistance) {
    glm::vec3 pos = origin;

    for (float t = 0; t < maxDistance; t += 0.1f) {
        glm::ivec3 blockPos = glm::floor(pos);
        if (IsBlockSolidWorld(blockPos.x, blockPos.y, blockPos.z))
            return blockPos;
        pos += direction * 0.1f;
    }

    return glm::ivec3(-1); // no block hit
}

void VoxelWorld::RebuildNeighborChunk(int cx, int cy, int cz) {
    auto it = m_chunks.find({cx, cy, cz});
    if (it != m_chunks.end())
        RebuildChunkMesh(it->second.get());
}

std::pair<glm::ivec3, glm::vec3> VoxelWorld::RaycastBlockWithNormal(
    const glm::vec3& origin, const glm::vec3& direction, float maxDistance)
{
    glm::vec3 pos = origin;

    for (float t = 0; t < maxDistance; t += 0.05f) { // smaller step = more precise
        glm::ivec3 blockPos = glm::floor(pos);

        if (IsBlockSolidWorld(blockPos.x, blockPos.y, blockPos.z)) {
            // Compute the local position inside the block
            glm::vec3 localPos = pos - glm::vec3(blockPos);
            glm::vec3 delta = localPos - glm::vec3(0.5f); // relative to block center
            glm::vec3 normal(0.0f);

            // Pick the axis with the largest distance from the block center
            if (std::abs(delta.x) > std::abs(delta.y) && std::abs(delta.x) > std::abs(delta.z))
                normal.x = (delta.x > 0.0f) ? 1.0f : -1.0f;
            else if (std::abs(delta.y) > std::abs(delta.z))
                normal.y = (delta.y > 0.0f) ? 1.0f : -1.0f;
            else
                normal.z = (delta.z > 0.0f) ? 1.0f : -1.0f;

            return {blockPos, normal};
        }

        pos += direction * 0.05f;
    }

    return {glm::ivec3(-1), glm::vec3(0)}; // no hit
}

void VoxelWorld::LoadChunk(int cx, int cy, int cz) {
    const ChunkCoords coords{cx, cy, cz};
    if (m_chunks.contains(coords)) return;

    auto chunk = std::make_unique<Chunk>();
    chunk->coords = coords;
    Chunk* chunkPtr = chunk.get();

    m_chunks[coords] = std::move(chunk);

    GenerateTerrainHeightmap(chunkPtr, cx, cy, cz);
    RebuildChunkMesh(chunkPtr);

    static const ChunkCoords neighbors[] = {
        {1, 0, 0}, {-1, 0, 0},
        {0, 1, 0}, {0, -1, 0},
        {0, 0, 1}, {0, 0, -1}
    };

    for (const auto& dir: neighbors) {
        const ChunkCoords n = coords + dir;
        if (auto it = m_chunks.find(n); it != m_chunks.end())
            RebuildChunkMesh(it->second.get());
    }
}

bool VoxelWorld::IsBlockSolidWorld(int wx, int wy, int wz) const {
    const int cx = WorldToChunk(wx);
    const int cy = WorldToChunk(wy);
    const int cz = WorldToChunk(wz);

    const auto it = m_chunks.find({cx, cy, cz});
    if (it == m_chunks.end())
        return false;

    const int lx = WorldToLocal(wx);
    const int ly = WorldToLocal(wy);
    const int lz = WorldToLocal(wz);

    if (lx < 0 || lx >= CHUNK_SIZE ||
        ly < 0 || ly >= CHUNK_SIZE ||
        lz < 0 || lz >= CHUNK_SIZE)
        return false;

    return it->second->blocks[lx][ly][lz] != 0;
}

void VoxelWorld::GenerateTerrainHeightmap(Chunk* chunk, int cx, int cy, int cz) {
    static FastNoiseLite noise;
    noise.SetNoiseType(FastNoiseLite::NoiseType_Perlin);
    noise.SetFrequency(0.05f);

    for (int x = 0; x < CHUNK_SIZE; ++x) {
        for (int z = 0; z < CHUNK_SIZE; ++z) {
            const int wx = cx * CHUNK_SIZE + x;
            const int wz = cz * CHUNK_SIZE + z;
            const float height = noise.GetNoise(static_cast<float>(wx), static_cast<float>(wz)) * 8.f + 8.f;

            for (int y = 0; y < CHUNK_SIZE; ++y) {
                const int wy = cy * CHUNK_SIZE + y;

                if (wy > height) {
                    chunk->blocks[x][y][z] = BLOCK_AIR;
                } else if (wy == static_cast<int>(std::floor(height))) {
                    chunk->blocks[x][y][z] = BLOCK_GRASS; // top layer
                } else if (wy >= static_cast<int>(std::floor(height)) - 3) {
                    chunk->blocks[x][y][z] = BLOCK_DIRT; // a few layers of dirt
                } else {
                    chunk->blocks[x][y][z] = BLOCK_STONE; // rest is stone
                }
            }
        }
    }
}

void VoxelWorld::RebuildChunkMesh(Chunk* chunk) {
    chunk->vertices.clear();
    chunk->indices.clear();

    GenerateMeshWithNeighbors(chunk->coords, chunk->blocks,
                              [this] (int wx, int wy, int wz) { return IsBlockSolidWorld(wx, wy, wz); },
                              chunk->vertices, chunk->indices
    );

    UploadChunkMesh(chunk);
}

void VoxelWorld::UploadChunkMesh(Chunk* chunk) {
    const size_t vertexBytes = chunk->vertices.size() * sizeof(Vertex3D);
    const size_t indexBytes = chunk->indices.size() * sizeof(uint32_t);

    Buffer vertexStaging(m_device, vertexBytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VMA_MEMORY_USAGE_CPU_ONLY);
    Buffer indexStaging(m_device, indexBytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VMA_MEMORY_USAGE_CPU_ONLY);

    vertexStaging.copyTo(chunk->vertices.data(), vertexBytes);
    indexStaging.copyTo(chunk->indices.data(), indexBytes);
    vkDeviceWaitIdle(m_device.device());
    chunk->gpu.vertexBuffer = std::make_unique<Buffer>(
        m_device, vertexBytes,
        VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        VMA_MEMORY_USAGE_GPU_ONLY
    );

    chunk->gpu.indexBuffer = std::make_unique<Buffer>(
        m_device, indexBytes,
        VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        VMA_MEMORY_USAGE_GPU_ONLY
    );

    m_device.copyBuffer(&vertexStaging, chunk->gpu.vertexBuffer.get(), vertexBytes);
    m_device.copyBuffer(&indexStaging, chunk->gpu.indexBuffer.get(), indexBytes);

    chunk->gpu.indexCount = static_cast<uint32_t>(chunk->indices.size());
}
