#include "world/TileMap.h"

#include <algorithm>

bool TileMap::isSolid(int tileX, int tileY) const {
    if (tileX < 0 || tileY < 0 || tileX >= m_mapWidth || tileY >= m_mapHeight)
        return true;
    return m_collisionGrid[tileY * m_mapWidth + tileX];
}

const MapObject* TileMap::findObject(const std::string& name) const {
    for (const auto& obj : m_objects) {
        if (obj.name == name) return &obj;
    }
    return nullptr;
}

void TileMap::render(SDL_Renderer* renderer,
                     float cameraX, float cameraY,
                     int viewportW, int viewportH) const
{
    if (!m_loaded || m_tilesets.empty()) return;

    // Visible tile range (clamp to map bounds, +1 for partial tiles at edges).
    int startCol = std::max(0, static_cast<int>(cameraX) / m_tileWidth);
    int startRow = std::max(0, static_cast<int>(cameraY) / m_tileHeight);
    int endCol   = std::min(m_mapWidth,
                     static_cast<int>(cameraX + viewportW) / m_tileWidth + 1);
    int endRow   = std::min(m_mapHeight,
                     static_cast<int>(cameraY + viewportH) / m_tileHeight + 1);

    for (const auto& layer : m_visualLayers) {
        for (int row = startRow; row < endRow; ++row) {
            for (int col = startCol; col < endCol; ++col) {
                int gid = layer.tiles[row * m_mapWidth + col];
                if (gid == 0) continue;

                // Find the tileset this GID belongs to (largest firstGid <= gid).
                const TilesetInfo* ts = nullptr;
                for (auto it = m_tilesets.rbegin(); it != m_tilesets.rend(); ++it) {
                    if (it->firstGid <= gid) { ts = &(*it); break; }
                }
                if (!ts) continue;

                int localId = gid - ts->firstGid;
                int srcX    = (localId % ts->columns) * ts->tileWidth;
                int srcY    = (localId / ts->columns) * ts->tileHeight;

                SDL_Rect src = { srcX, srcY, ts->tileWidth, ts->tileHeight };
                SDL_Rect dst = {
                    col * m_tileWidth  - static_cast<int>(cameraX),
                    row * m_tileHeight - static_cast<int>(cameraY),
                    m_tileWidth,
                    m_tileHeight
                };

                SDL_RenderCopy(renderer, ts->texture.get(), &src, &dst);
            }
        }
    }
}
