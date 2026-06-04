#pragma once

#include <SDL.h>

#include "core/SDLWrappers.h"
#include "ecs/Registry.h"
#include "systems/RenderSystem.h"
#include "systems/MovementSystem.h"
#include "systems/AnimationSystem.h"
#include "systems/CollisionSystem.h"
#include "systems/CameraSystem.h"
#include "systems/PlayerInputSystem.h"
#include "systems/EnergySystem.h"
#include "systems/FarmingSystem.h"
#include "systems/PlayerActionSystem.h"
#include "systems/InteractSystem.h"
#include "systems/FermenterSystem.h"
#include "input/InputSystem.h"
#include "ui/DebugOverlay.h"
#include "ui/HotbarUI.h"
#include "ui/InventoryUI.h"
#include "ui/FermenterUI.h"
#include "world/CropDatabase.h"
#include "world/ItemDatabase.h"
#include "world/TileMap.h"
#include "world/TimeSystem.h"

// Fixed-timestep game loop using an accumulator pattern.
//
// The simulation advances in discrete 60 Hz ticks regardless of frame rate.
// Rendering receives an interpolation alpha (0..1) representing how far
// between the previous and next simulation tick the frame falls, allowing
// smooth visuals at any refresh rate.
//
// Diagram:
//   accumulator += frameTime
//   while accumulator >= TICK_RATE:
//       update(TICK_RATE)        // fixed-step game logic
//       accumulator -= TICK_RATE
//   render(accumulator / TICK_RATE)  // alpha for visual interpolation
class GameLoop {
public:
    static constexpr float TICK_RATE    = 1.0f / 60.0f;
    static constexpr float MAX_FRAME_DT = 0.25f;

    // Runs until quit (ESC or window close). Blocking call.
    void run(SDL_Window* window, SDL_Renderer* renderer);

    void quit() { m_running = false; }

private:
    bool m_running = false;

    Registry           m_registry;
    InputSystem        m_inputSystem;
    RenderSystem       m_renderSystem;
    PlayerInputSystem  m_playerInputSystem;
    MovementSystem     m_movementSystem;
    AnimationSystem    m_animationSystem;
    CollisionSystem    m_collisionSystem;
    CameraSystem       m_cameraSystem;
    TimeSystem         m_timeSystem;
    EnergySystem       m_energySystem;
    FarmingSystem      m_farmingSystem;
    PlayerActionSystem m_playerActionSystem;
    InteractSystem     m_interactSystem;
    FermenterSystem    m_fermenterSystem;
    CropDatabase       m_cropDatabase;
    ItemDatabase       m_itemDatabase;
    TileMap            m_tileMap;
    DebugOverlay       m_debugOverlay;
    HotbarUI           m_hotbarUI;
    InventoryUI        m_inventoryUI;
    FermenterUI        m_fermenterUI;

    SDLTexture      m_playerTexture; // RAII owner of player spritesheet
    float           m_lastFrameTime = 0.0f;

    // Loads duskhollow.tmx and spawns the player at the map's spawn point.
    void loadMap(SDL_Renderer* renderer);

    void processInput();
    void update(float dt);
    void render(SDL_Renderer* renderer, float alpha);
};
