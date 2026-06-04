#pragma once

#include <string>

class TileMap;
struct SDL_Renderer;

// Loads a Tiled map from a JSON-format .tmx file.
// Tileset image paths in the .tmx are resolved relative to the .tmx file's
// directory, then normalized to handle patterns like "../../assets/tiles/...".
class TileMapLoader {
public:
    // Returns true on success. Populates outMap. Logs errors via spdlog.
    // tmxPath is relative to the working directory the game is launched from.
    static bool load(const std::string& tmxPath,
                     SDL_Renderer*      renderer,
                     TileMap&           outMap);
};
