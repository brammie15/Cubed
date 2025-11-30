#ifndef VOXELWORLD_H
#define VOXELWORLD_H

#include "Chunk.h"
#include "ChunkCoords.h"

struct ChunkCoords;

class VoxelWorld {
public:
    explicit VoxelWorld(Device& deviceRef);
    ~VoxelWorld();
    void Init(Device& deviceRef);
    void UpdateChunks(glm::vec3 playerPos);


    std::unordered_map<ChunkCoords, std::unique_ptr<Chunk>, ChunkCoordsHash> m_chunks{};
private:
    Device& m_device;
    void GenerateTestTerrain(Chunk* chunk, int chunkX, int chunkY, int chunkZ);
    void GenerateChunk(Device& deviceRef, int chunkX, int chunkY, int chunkZ);
    void BuildMesh(Chunk* chunk);
};
#endif //VOXELWORLD_H
