#include "world/TileMapLoader.h"
#include "world/TileMap.h"
#include "core/SDLWrappers.h"

#include <SDL.h>
#include <SDL_image.h>
#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>

#include <filesystem>
#include <fstream>

using json = nlohmann::json;

bool TileMapLoader::load(const std::string& tmxPath,
                         SDL_Renderer*      renderer,
                         TileMap&           outMap)
{
    // --- Read and parse JSON ---
    std::ifstream file(tmxPath);
    if (!file.is_open()) {
        spdlog::error("TileMapLoader: cannot open '{}'", tmxPath);
        return false;
    }

    json root = json::parse(file, nullptr, false);
    if (root.is_discarded()) {
        spdlog::error("TileMapLoader: JSON parse error in '{}'", tmxPath);
        return false;
    }

    outMap.m_mapWidth   = root.value("width", 0);
    outMap.m_mapHeight  = root.value("height", 0);
    outMap.m_tileWidth  = root.value("tilewidth", 0);
    outMap.m_tileHeight = root.value("tileheight", 0);

    if (outMap.m_mapWidth <= 0 || outMap.m_mapHeight <= 0 ||
        outMap.m_tileWidth <= 0 || outMap.m_tileHeight <= 0) {
        spdlog::error("TileMapLoader: invalid map dimensions in '{}'", tmxPath);
        return false;
    }

    spdlog::debug("TileMapLoader: map {}x{} tiles, tile size {}x{}",
                  outMap.m_mapWidth, outMap.m_mapHeight,
                  outMap.m_tileWidth, outMap.m_tileHeight);

    // --- Load tilesets ---
    namespace fs = std::filesystem;
    fs::path tmxDir = fs::path(tmxPath).parent_path();

    for (const auto& tsEntry : root["tilesets"]) {
        std::string imageRelPath = tsEntry.value("image", "");
        if (imageRelPath.empty()) {
            spdlog::warn("TileMapLoader: tileset has no image, skipping");
            continue;
        }

        // Resolve image path relative to the TMX file's directory.
        fs::path imagePath = fs::weakly_canonical(tmxDir / imageRelPath);
        std::string imagePathStr = imagePath.string();

        SDL_Surface* surface = IMG_Load(imagePathStr.c_str());
        if (!surface) {
            spdlog::error("TileMapLoader: IMG_Load('{}') failed: {}",
                          imagePathStr, IMG_GetError());
            return false;
        }

        SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surface);
        SDL_FreeSurface(surface);
        if (!tex) {
            spdlog::error("TileMapLoader: SDL_CreateTextureFromSurface failed: {}",
                          SDL_GetError());
            return false;
        }

        TilesetInfo info;
        info.texture    = SDLTexture(tex);
        info.firstGid   = tsEntry.value("firstgid", 1);
        info.tileWidth  = tsEntry.value("tilewidth", outMap.m_tileWidth);
        info.tileHeight = tsEntry.value("tileheight", outMap.m_tileHeight);
        info.columns    = tsEntry.value("columns", 1);

        spdlog::debug("TileMapLoader: tileset '{}' loaded (firstgid={}, {}x{}, {} cols)",
                      tsEntry.value("name", "?"), info.firstGid,
                      info.tileWidth, info.tileHeight, info.columns);

        outMap.m_tilesets.push_back(std::move(info));
    }

    if (outMap.m_tilesets.empty()) {
        spdlog::error("TileMapLoader: no tilesets loaded from '{}'", tmxPath);
        return false;
    }

    // --- Parse layers ---
    const int tileCount = outMap.m_mapWidth * outMap.m_mapHeight;

    for (const auto& layer : root["layers"]) {
        std::string layerType = layer.value("type", "");
        std::string layerName = layer.value("name", "");

        if (layerType == "tilelayer") {
            auto data = layer["data"].get<std::vector<int>>();
            if (static_cast<int>(data.size()) != tileCount) {
                spdlog::warn("TileMapLoader: layer '{}' has {} tiles, expected {}",
                             layerName, data.size(), tileCount);
            }

            if (layerName == "collision") {
                // Convert to bool grid: any non-zero GID = solid.
                outMap.m_collisionGrid.resize(data.size());
                for (size_t i = 0; i < data.size(); ++i) {
                    outMap.m_collisionGrid[i] = (data[i] > 0);
                }
                spdlog::debug("TileMapLoader: collision layer parsed");
            } else {
                // Visual layer — preserve file order for correct render order.
                TileLayer tl;
                tl.name  = layerName;
                tl.id    = layer.value("id", 0);
                tl.tiles = std::move(data);
                outMap.m_visualLayers.push_back(std::move(tl));
                spdlog::debug("TileMapLoader: visual layer '{}' parsed", layerName);
            }
        } else if (layerType == "objectgroup") {
            for (const auto& obj : layer["objects"]) {
                MapObject mo;
                mo.id     = obj.value("id", 0);
                mo.name   = obj.value("name", "");
                mo.type   = obj.value("type", "");
                mo.x      = obj.value("x", 0.0f);
                mo.y      = obj.value("y", 0.0f);
                mo.width  = obj.value("width", 0.0f);
                mo.height = obj.value("height", 0.0f);

                if (obj.contains("properties")) {
                    for (const auto& prop : obj["properties"]) {
                        std::string key = prop.value("name", "");
                        // Tiled properties can be various types; coerce to string.
                        if (prop["value"].is_string()) {
                            mo.properties[key] = prop["value"].get<std::string>();
                        } else {
                            mo.properties[key] = prop["value"].dump();
                        }
                    }
                }

                outMap.m_objects.push_back(std::move(mo));
            }
            spdlog::debug("TileMapLoader: object layer '{}' parsed ({} objects)",
                          layerName, outMap.m_objects.size());
        }
    }

    outMap.m_loaded = true;
    spdlog::info("TileMapLoader: '{}' loaded successfully "
                 "({}x{} tiles, {} visual layers, {} objects)",
                 tmxPath,
                 outMap.m_mapWidth, outMap.m_mapHeight,
                 outMap.m_visualLayers.size(),
                 outMap.m_objects.size());
    return true;
}
