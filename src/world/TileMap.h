#pragma once

#include <SDL.h>
#include <string>
#include <unordered_map>
#include <vector>

#include "core/SDLWrappers.h"

// One tileset loaded from a Tiled map. Owns the SDL texture via RAII.
struct TilesetInfo {
    SDLTexture texture;     // RAII-owned texture (unique_ptr)
    int        firstGid  = 0;
    int        tileWidth = 0;
    int        tileHeight= 0;
    int        columns   = 0; // tiles per row in the image
};

// A single tile layer: name plus a flat grid of tile GIDs.
// GID 0 means "empty" (no tile). Non-zero GIDs are 1-based.
struct TileLayer {
    std::string      name;
    int              id = 0;
    std::vector<int> tiles; // mapWidth * mapHeight flat array, row-major
};

// A game object from Tiled's object layer (spawn points, triggers, zones).
struct MapObject {
    int         id = 0;
    std::string name;
    std::string type;        // "spawn" | "trigger"
    float       x = 0.0f;
    float       y = 0.0f;
    float       width  = 0.0f;
    float       height = 0.0f;
    std::unordered_map<std::string, std::string> properties;
};

// Holds all parsed Tiled map data and renders tile layers with viewport culling.
// This is world data, not an ECS entity. Owned by GameLoop.
class TileMap {
public:
    TileMap() = default;
    ~TileMap() = default;

    TileMap(const TileMap&) = delete;
    TileMap& operator=(const TileMap&) = delete;
    TileMap(TileMap&&) = default;
    TileMap& operator=(TileMap&&) = default;

    bool isLoaded()  const { return m_loaded; }
    int  mapWidth()  const { return m_mapWidth; }
    int  mapHeight() const { return m_mapHeight; }
    int  tileWidth() const { return m_tileWidth; }
    int  tileHeight()const { return m_tileHeight; }

    // Pixel dimensions of the entire map.
    int pixelWidth()  const { return m_mapWidth * m_tileWidth; }
    int pixelHeight() const { return m_mapHeight * m_tileHeight; }

    // Returns true if the tile at (tileX, tileY) is solid.
    // Out-of-bounds coordinates return true (world boundary = wall).
    bool isSolid(int tileX, int tileY) const;

    // All parsed objects from the object layer.
    const std::vector<MapObject>& objects() const { return m_objects; }

    // Find the first object with the given name, or nullptr.
    const MapObject* findObject(const std::string& name) const;

    // Draw all visual tile layers (ground -> buildings -> objects).
    // Only tiles within the viewport are drawn.
    void render(SDL_Renderer* renderer,
                float cameraX, float cameraY,
                int viewportW, int viewportH) const;

private:
    friend class TileMapLoader;

    bool m_loaded = false;

    int m_mapWidth   = 0; // tiles
    int m_mapHeight  = 0; // tiles
    int m_tileWidth  = 0; // pixels per tile
    int m_tileHeight = 0; // pixels per tile

    std::vector<TilesetInfo> m_tilesets;
    std::vector<TileLayer>   m_visualLayers;  // in render order
    std::vector<bool>        m_collisionGrid; // mapWidth * mapHeight
    std::vector<MapObject>   m_objects;
};
