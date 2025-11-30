#ifndef VOXELMESHER_H
#define VOXELMESHER_H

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

void GenerateNaiveMesh(
    uint8_t blocks[CHUNK_SIZE][CHUNK_SIZE][CHUNK_SIZE],
    std::vector<Vertex3D>& vertices,
    std::vector<uint32_t>& indices)
{
    vertices.clear();
    indices.clear();

    for (int x = 0; x < CHUNK_SIZE; x++)
    for (int y = 0; y < CHUNK_SIZE; y++)
    for (int z = 0; z < CHUNK_SIZE; z++)
    {
        if (blocks[x][y][z] == 0)
            continue;

        for (int face = 0; face < 6; face++)
        {
            int nx = x + dx[face];
            int ny = y + dy[face];
            int nz = z + dz[face];

            bool neighborSolid =
                nx >= 0 && nx < CHUNK_SIZE &&
                ny >= 0 && ny < CHUNK_SIZE &&
                nz >= 0 && nz < CHUNK_SIZE &&
                blocks[nx][ny][nz] != 0;

            // Skip face if neighbor blocks it
            if (neighborSolid)
                continue;

            uint32_t startIndex = (uint32_t)vertices.size();

            // Create face vertices
            for (int v = 0; v < 4; v++)
            {
                Vertex3D vert;

                vert.position[0] = x + faceVertices[face][v][0];
                vert.position[1] = y + faceVertices[face][v][1];
                vert.position[2] = z + faceVertices[face][v][2];

                vert.normal[0] = faceNormals[face][0];
                vert.normal[1] = faceNormals[face][1];
                vert.normal[2] = faceNormals[face][2];

                vert.uv[0] = uvs[v][0];
                vert.uv[1] = uvs[v][1];

                vertices.push_back(vert);
            }

            // Two triangles per face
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
