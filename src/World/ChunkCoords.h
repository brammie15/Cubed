#ifndef CHUNKCOORDS_H
#define CHUNKCOORDS_H

#include <unordered_map>
#include <tuple>

struct ChunkCoords {
    int x, y, z;

    bool operator==(const ChunkCoords& other) const {
        return x == other.x && y == other.y && z == other.z;
    }

    ChunkCoords operator+(const ChunkCoords& chunk_coords) const;
};

inline ChunkCoords ChunkCoords::operator+(const ChunkCoords& chunk_coords) const {
    return ChunkCoords{
        x + chunk_coords.x,
        y + chunk_coords.y,
        z + chunk_coords.z
    };
}

struct ChunkCoordsHash {
    size_t operator()(const ChunkCoords& c) const noexcept {
        return std::hash<int>()(c.x) ^ (std::hash<int>()(c.y) << 1) ^ (std::hash<int>()(c.z) << 2);
    }
};

#endif // CHUNKCOORDS_H