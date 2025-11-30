#include "VoxelWorld.h"

#include <iostream>

#include "Utils/VoxelMesher.h"
#include "Utils/FastNoiseLite.h"

VoxelWorld::VoxelWorld(Device& deviceRef): m_device{deviceRef}, m_chunks{} {
}

VoxelWorld::~VoxelWorld() {
}

void VoxelWorld::Init(Device& deviceRef)
{
    // GenerateTestTerrain();
    // BuildMesh();
    //
    // const Buffer vertexStagingBuffer = Buffer(
    //     deviceRef,
    //     m_chunk->vertices.size() * sizeof(Vertex3D),
    //     VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
    //     VMA_MEMORY_USAGE_CPU_ONLY
    // );
    // vertexStagingBuffer.SetName("Vertex Staging Buffer");
    //
    // const Buffer indexStagingBuffer = Buffer(
    //     deviceRef,
    //     m_chunk->indices.size() * sizeof(uint32_t),
    //     VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
    //     VMA_MEMORY_USAGE_CPU_ONLY
    // );
    // indexStagingBuffer.SetName("Index Staging Buffer");
    //
    // //Copy data to staging buffers
    // vertexStagingBuffer.copyTo(m_chunk->vertices.data(), m_chunk->vertices.size() * sizeof(Vertex3D));
    // indexStagingBuffer.copyTo(m_chunk->indices.data(), m_chunk->indices.size() * sizeof(uint32_t));
    //
    // //Create GPU buffers
    // m_chunk->gpu.vertexBuffer = std::make_unique<Buffer>(
    //     deviceRef,
    //     m_chunk->vertices.size() * sizeof(Vertex3D),
    //     VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
    //     VMA_MEMORY_USAGE_GPU_ONLY
    // );
    // m_chunk->gpu.vertexBuffer->SetName("Vertex Buffer");
    //
    // m_chunk->gpu.indexBuffer = std::make_unique<Buffer>(
    //     deviceRef,
    //     m_chunk->indices.size() * sizeof(uint32_t),
    //     VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
    //     VMA_MEMORY_USAGE_GPU_ONLY
    // );
    // m_chunk->gpu.indexBuffer->SetName("Index Buffer");
    //
    // deviceRef.copyBuffer(
    //     &vertexStagingBuffer,
    //     m_chunk->gpu.vertexBuffer.get(),
    //     m_chunk->vertices.size() * sizeof(Vertex3D)
    // );
    //
    // deviceRef.copyBuffer(
    //     &indexStagingBuffer,
    //     m_chunk->gpu.indexBuffer.get(),
    //     m_chunk->indices.size() * sizeof(uint32_t)
    // );
    //
    // m_chunk->gpu.indexCount = static_cast<uint32_t>(m_chunk->indices.size());
}

void VoxelWorld::BuildMesh(Chunk* chunk)
{
    chunk->vertices.clear();
    chunk->indices.clear();

    GenerateNaiveMesh(chunk->blocks, chunk->vertices, chunk->indices);

    // Upload to GPU as you currently do in Init()
    const Buffer vertexStagingBuffer(m_device,
        chunk->vertices.size() * sizeof(Vertex3D),
        VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
        VMA_MEMORY_USAGE_CPU_ONLY);
    vertexStagingBuffer.copyTo(chunk->vertices.data(), chunk->vertices.size() * sizeof(Vertex3D));

    const Buffer indexStagingBuffer(m_device,
        chunk->indices.size() * sizeof(uint32_t),
        VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
        VMA_MEMORY_USAGE_CPU_ONLY);
    indexStagingBuffer.copyTo(chunk->indices.data(), chunk->indices.size() * sizeof(uint32_t));

    chunk->gpu.vertexBuffer = std::make_unique<Buffer>(
        m_device,
        chunk->vertices.size() * sizeof(Vertex3D),
        VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        VMA_MEMORY_USAGE_GPU_ONLY
    );

    chunk->gpu.indexBuffer = std::make_unique<Buffer>(
        m_device,
        chunk->indices.size() * sizeof(uint32_t),
        VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        VMA_MEMORY_USAGE_GPU_ONLY
    );

    m_device.copyBuffer(&vertexStagingBuffer, chunk->gpu.vertexBuffer.get(), chunk->vertices.size() * sizeof(Vertex3D));
    m_device.copyBuffer(&indexStagingBuffer, chunk->gpu.indexBuffer.get(), chunk->indices.size() * sizeof(uint32_t));

    chunk->gpu.indexCount = static_cast<uint32_t>(chunk->indices.size());
}

void VoxelWorld::UpdateChunks(glm::vec3 playerPos)
{
    int playerChunkX = static_cast<int>(floor(playerPos.x / CHUNK_SIZE));
    int playerChunkY = 0; // For simplicity, assume single Y layer
    int playerChunkZ = static_cast<int>(floor(playerPos.z / CHUNK_SIZE));

    int viewDistance = 2; // number of chunks in each direction

    for(int x = playerChunkX - viewDistance; x <= playerChunkX + viewDistance; x++) {
        for(int z = playerChunkZ - viewDistance; z <= playerChunkZ + viewDistance; z++) {
            GenerateChunk(m_device, x, playerChunkY, z);
        }
    }
}

void VoxelWorld::GenerateTestTerrain(Chunk* chunk, int chunkX, int chunkY, int chunkZ)
{
    static FastNoiseLite noise;
    noise.SetNoiseType(FastNoiseLite::NoiseType_Perlin);
    noise.SetFrequency(0.05f); // tweak for smoothness

    for(int x = 0; x < CHUNK_SIZE; x++) {
        for(int z = 0; z < CHUNK_SIZE; z++) {
            int worldX = x + chunkX * CHUNK_SIZE;
            int worldZ = z + chunkZ * CHUNK_SIZE;

            float height = noise.GetNoise((float)worldX, (float)worldZ) * 8.f + 8.f;
            int heightInt = static_cast<int>(height);

            for(int y = 0; y < CHUNK_SIZE; y++) {
                int worldY = y + chunkY * CHUNK_SIZE;
                chunk->blocks[x][y][z] = (worldY <= heightInt) ? 1 : 0;
            }
        }
    }
}


void VoxelWorld::GenerateChunk(Device& deviceRef, int chunkX, int chunkY, int chunkZ) {
    ChunkCoords coords{chunkX, chunkY, chunkZ};
    if (m_chunks.find(coords) != m_chunks.end()) return;

    auto chunk = std::make_unique<Chunk>();

    GenerateTestTerrain(chunk.get(), chunkX, chunkY, chunkZ);
    BuildMesh(chunk.get());

    m_chunks[coords] = std::move(chunk);
}
