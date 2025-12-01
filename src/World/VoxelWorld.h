#ifndef VOXELWORLD_H
#define VOXELWORLD_H

#include "Chunk.h"
#include "ChunkCoords.h"
#include "Descriptors/DescriptorPool.h"
#include "Descriptors/DescriptorSetLayout.h"
#include "Resources/Image.h"

class Scene;
struct ChunkCoords;

class VoxelWorld {
public:
    explicit VoxelWorld(Device& device, Scene& scene);
    ~VoxelWorld();

    void UpdateChunkStreaming(glm::vec3 playerPos);
    void SetBlockWorld(int wx, int wy, int wz, uint8_t blockID);
    void BreakBlock(int wx, int wy, int wz);
    Image* m_atlasTexture;
    std::unordered_map<ChunkCoords, std::unique_ptr<Chunk>, ChunkCoordsHash> m_chunks{};

    glm::ivec3 RaycastBlock(const glm::vec3& origin, const glm::vec3& direction, float maxDistance);

private:
    Device& m_device;

    int WorldToChunk(int w) const {
        return (w >= 0) ? w / CHUNK_SIZE : (w - CHUNK_SIZE + 1) / CHUNK_SIZE;
    }

    int WorldToLocal(int w) const {
        int c = WorldToChunk(w);
        return w - c * CHUNK_SIZE;
    }

    // Core chunk functions
    void LoadChunk(int cx, int cy, int cz);
    void GenerateTerrainHeightmap(Chunk* chunk, int cx, int cy, int cz);
    void RebuildChunkMesh(Chunk* chunk);
    void UploadChunkMesh(Chunk* chunk);
    bool IsBlockSolidWorld(int wx, int wy, int wz) const;

    void RebuildNeighborChunk(int cx, int cy, int cz);

    std::pair<glm::ivec3, glm::vec3> RaycastBlockWithNormal(const glm::vec3& origin, const glm::vec3& direction, float maxDistance);
    void PlaceBlock(const glm::ivec3& hitBlock, const glm::vec3& hitNormal, uint8_t blockID);
};

#endif //VOXELWORLD_H
