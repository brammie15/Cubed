#ifndef VOXELMESHER_H
#define VOXELMESHER_H

#include <functional>

#include "World/Chunk.h"

static const int dx[6] = {  1, -1,  0,  0,  0,  0 };
static const int dy[6] = {  0,  0,  1, -1,  0,  0 };
static const int dz[6] = {  0,  0,  0,  0,  1, -1 };

// Unit cube face vertex positions
static const float faceVertices[6][4][3] = {
    // +X
    {{1,0,0},{1,0,1},{1,1,1},{1,1,0}},
    // -X
    {{0,0,1},{0,0,0},{0,1,0},{0,1,1}},
    // +Y
    {{0,1,0},{1,1,0},{1,1,1},{0,1,1}},
    // -Y
    {{0,0,1},{1,0,1},{1,0,0},{0,0,0}},
    // +Z
    {{1,0,1},{0,0,1},{0,1,1},{1,1,1}},
    // -Z
    {{0,0,0},{1,0,0},{1,1,0},{0,1,0}}
};

// Face normals
static const float faceNormals[6][3] = {
    { 1, 0, 0}, {-1, 0, 0},
    { 0, 1, 0}, { 0,-1, 0},
    { 0, 0, 1}, { 0, 0,-1}
};

static const float uvs[4][2] = {
    {0,0},{1,0},{1,1},{0,1}
};

constexpr int ATLAS_TILES_X = 8;
constexpr int ATLAS_TILES_Y = 8;
constexpr float TILE_W = 1.0f / ATLAS_TILES_X;
constexpr float TILE_H = 1.0f / ATLAS_TILES_Y;


enum BlockType : uint8_t {
    BLOCK_AIR = 0,
    BLOCK_GRASS = 1,
    BLOCK_DIRT = 2,
    BLOCK_STONE = 3,
};

struct AtlasTile {
    int x, y;
};

using BlockAccessor = std::function<uint8_t(int wx, int wy, int wz)>;

void GenerateMeshWithNeighbors(
    const ChunkCoords& chunkCoords,
    uint8_t blocks[CHUNK_SIZE][CHUNK_SIZE][CHUNK_SIZE],
    const BlockAccessor& getBlock,
    std::vector<Vertex3D>& vertices,
    std::vector<uint32_t>& indices)
{
    vertices.clear();
    indices.clear();

    auto GetTileForBlock = [&](uint8_t block, int face) -> AtlasTile
    {
        switch (block)
        {
            case BLOCK_GRASS: return (face == 2) ? AtlasTile{0,0} : (face == 3) ? AtlasTile{1,0} : AtlasTile{2,0};
            case BLOCK_DIRT:  return {3,0};
            case BLOCK_STONE: return {4,0};
            default: return {0,15};
        }
    };

    auto BuildAtlasUVs = [&](int tx, int ty, glm::vec2 uv[4])
    {
        float u0 = tx * TILE_W;
        float v0 = ty * TILE_H;
        float u1 = u0 + TILE_W;
        float v1 = v0 + TILE_H;

        uv[0] = {u0, v1};
        uv[1] = {u1, v1};
        uv[2] = {u1, v0};
        uv[3] = {u0, v0};
    };

    for (int x = 0; x < CHUNK_SIZE; x++)
    for (int y = 0; y < CHUNK_SIZE; y++)
    for (int z = 0; z < CHUNK_SIZE; z++)
    {
        uint8_t block = blocks[x][y][z];
        if (block == BLOCK_AIR)
            continue;

        for (int face = 0; face < 6; face++)
        {
            int wx = chunkCoords.x * CHUNK_SIZE + x + dx[face];
            int wy = chunkCoords.y * CHUNK_SIZE + y + dy[face];
            int wz = chunkCoords.z * CHUNK_SIZE + z + dz[face];

            if (getBlock(wx, wy, wz) != BLOCK_AIR)
                continue;

            uint32_t startIndex = (uint32_t)vertices.size();
            AtlasTile tile = GetTileForBlock(block, face);
            glm::vec2 atlasUVs[4];
            BuildAtlasUVs(tile.x, tile.y, atlasUVs);

            for (int v = 0; v < 4; v++)
            {
                Vertex3D vert;
                vert.position[0] = x + faceVertices[face][v][0];
                vert.position[1] = y + faceVertices[face][v][1];
                vert.position[2] = z + faceVertices[face][v][2];
                vert.normal[0] = faceNormals[face][0];
                vert.normal[1] = faceNormals[face][1];
                vert.normal[2] = faceNormals[face][2];
                vert.uv[0] = atlasUVs[v].x;
                vert.uv[1] = atlasUVs[v].y;
                vertices.push_back(vert);
            }

            indices.push_back(startIndex + 0);
            indices.push_back(startIndex + 1);
            indices.push_back(startIndex + 2);
            indices.push_back(startIndex + 2);
            indices.push_back(startIndex + 3);
            indices.push_back(startIndex + 0);
        }
    }
}

#endif //VOXELMESHER_H
