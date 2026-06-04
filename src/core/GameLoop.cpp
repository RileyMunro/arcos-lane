#include "core/GameLoop.h"

#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>
#include <spdlog/spdlog.h>

#include <algorithm>

#include "ecs/Components.h"
#include "systems/InventorySystem.h"
#include "world/TileMapLoader.h"

// ---------------------------------------------------------------------------
// Map loading
// ---------------------------------------------------------------------------

void GameLoop::loadMap(SDL_Renderer* renderer) {
    if (!TileMapLoader::load("assets/maps/duskhollow.json", renderer, m_tileMap)) {
        spdlog::error("Failed to load duskhollow.json — world will be empty");
        return;
    }

    spdlog::info("Map loaded: {}x{} tiles ({}x{} px)",
                 m_tileMap.mapWidth(), m_tileMap.mapHeight(),
                 m_tileMap.pixelWidth(), m_tileMap.pixelHeight());

    // Load player spritesheet.
    SDL_Surface* surf = IMG_Load("assets/sprites/tempsprite.png");
    if (!surf) {
        spdlog::error("Failed to load player sprite: {}", IMG_GetError());
        return;
    }
    m_playerTexture.reset(SDL_CreateTextureFromSurface(renderer, surf));
    SDL_FreeSurface(surf);
    spdlog::info("Player spritesheet loaded");

    // Spawn the player at the map's player_start object position.
    const MapObject* start = m_tileMap.findObject("player_start");
    float spawnX = start ? start->x : 192.0f;
    float spawnY = start ? start->y : 224.0f;

    Entity player = m_registry.create();
    m_registry.emplace<Transform>(player, spawnX, spawnY);
    m_registry.emplace<PlayerTag>(player);
    m_registry.emplace<Sprite>(player, m_playerTexture.get(),
                               SDL_Rect{0, 0, 16, 16}, 5, SDL_FLIP_NONE);
    m_registry.emplace<Velocity>(player, 0.0f, 0.0f, 60.0f);
    m_registry.emplace<Collider>(player, SDL_Rect{2, 8, 12, 8}, true);
    m_registry.emplace<Facing>(player);
    m_registry.emplace<Energy>(player);

    // Inventory with starting tools and seeds.
    auto& inv = m_registry.emplace<Inventory>(player);
    inv.slots[0] = {"cultivator",         1, 0, -1};
    inv.slots[1] = {"hydropulse",         1, 0, 20}; // 20 water charges
    inv.slots[2] = {"harvester_gauntlet", 1, 0, -1};
    inv.slots[3] = {"glowwheat_seed",    15, 0, -1};

    // Build animation definitions.
    Animation anim;
    auto r = [](int x, int y) -> SDL_Rect { return {x, y, 16, 16}; };

    anim.animations["idle_down"]  = { { r(0,0) },                             1.0f  };
    anim.animations["idle_left"]  = { { r(16,0) },                            1.0f  };
    anim.animations["idle_up"]    = { { r(32,0) },                            1.0f  };
    anim.animations["idle_right"] = { { r(16,0) },                            1.0f  };
    anim.animations["walk_down"]  = { { r(0,0), r(48,0), r(0,0), r(96,0) },  0.15f };
    anim.animations["walk_left"]  = { { r(16,0),r(64,0), r(16,0),r(112,0) }, 0.15f };
    anim.animations["walk_up"]    = { { r(32,0),r(80,0), r(32,0),r(128,0) }, 0.15f };
    anim.animations["walk_right"] = { { r(16,0),r(64,0), r(16,0),r(112,0) }, 0.15f };

    m_registry.emplace<Animation>(player, std::move(anim));
    m_registry.emplace<AnimationState>(player);

    spdlog::debug("Player spawned at ({}, {})", spawnX, spawnY);

    // Create camera entity targeting the player.
    Entity cameraEntity = m_registry.create();
    Camera cam;
    cam.target    = player;
    cam.viewportW = 380.0f;
    cam.viewportH = 180.0f;
    cam.mapW      = static_cast<float>(m_tileMap.pixelWidth());
    cam.mapH      = static_cast<float>(m_tileMap.pixelHeight());

    // Initialize camera directly on player (no lerp on first frame).
    cam.x = spawnX + 8.0f - cam.viewportW / 2.0f;
    cam.y = spawnY + 8.0f - cam.viewportH / 2.0f;
    float maxX = cam.mapW - cam.viewportW;
    float maxY = cam.mapH - cam.viewportH;
    if (maxX >= 0.0f) cam.x = std::clamp(cam.x, 0.0f, maxX);
    else              cam.x = maxX / 2.0f;
    if (maxY >= 0.0f) cam.y = std::clamp(cam.y, 0.0f, maxY);
    else              cam.y = maxY / 2.0f;
    cam.renderX = cam.x;
    cam.renderY = cam.y;

    m_registry.emplace<Camera>(cameraEntity, cam);
    spdlog::debug("Camera entity created (map {}x{} px)", cam.mapW, cam.mapH);
}

// ---------------------------------------------------------------------------
// Main loop
// ---------------------------------------------------------------------------

void GameLoop::run([[maybe_unused]] SDL_Window* window, SDL_Renderer* renderer) {
    m_running = true;

    IMG_Init(IMG_INIT_PNG);
    TTF_Init();
    loadMap(renderer);
    if (!m_cropDatabase.load("data/crops.json")) {
        spdlog::warn("CropDatabase failed to load — farming will use fallback behavior");
    }
    if (!m_itemDatabase.load("data/items.json")) {
        spdlog::warn("ItemDatabase failed to load — inventory will have no item definitions");
    }
    m_farmingSystem.init(m_registry, m_tileMap, m_timeSystem, m_cropDatabase, m_itemDatabase);
    m_interactSystem.init(m_registry, m_tileMap);
    m_fermenterSystem.init(m_registry, m_tileMap, m_timeSystem, m_itemDatabase);
    m_energySystem.init(m_timeSystem);
    m_fermenterUI.init(renderer, m_itemDatabase, "assets/fonts/mono.ttf", 7);
    m_playerActionSystem.init(m_itemDatabase, m_farmingSystem, m_tileMap,
                              m_interactSystem, m_energySystem, m_timeSystem,
                              m_fermenterUI);
    m_debugOverlay.init(renderer, "assets/fonts/mono.ttf");
    m_hotbarUI.init(renderer, m_itemDatabase, "assets/fonts/mono.ttf", 7);
    m_inventoryUI.init(renderer, m_itemDatabase, "assets/fonts/mono.ttf", 7);

    const Uint64 frequency   = SDL_GetPerformanceFrequency();
    Uint64       prevCounter = SDL_GetPerformanceCounter();
    float        accumulator = 0.0f;

    spdlog::debug("Game loop started ({} ticks/sec)", static_cast<int>(1.0f / TICK_RATE));

    while (m_running) {
        const Uint64 currentCounter = SDL_GetPerformanceCounter();
        float frameTime = static_cast<float>(currentCounter - prevCounter)
                          / static_cast<float>(frequency);
        prevCounter = currentCounter;

        if (frameTime > MAX_FRAME_DT)
            frameTime = MAX_FRAME_DT;

        m_lastFrameTime = frameTime;
        accumulator += frameTime;

        processInput();

        while (accumulator >= TICK_RATE) {
            update(TICK_RATE);
            accumulator -= TICK_RATE;
        }

        render(renderer, accumulator / TICK_RATE);
    }

    TTF_Quit();
    IMG_Quit();
    spdlog::debug("Game loop exited");
}

// ---------------------------------------------------------------------------
// Input / Update / Render
// ---------------------------------------------------------------------------

void GameLoop::processInput() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        m_inputSystem.processEvent(event);
    }

    m_inputSystem.update();

    if (m_inputSystem.shouldQuit()) {
        m_running = false;
    }

    // ESC quits only when no modal UI is open. Modal UIs handle their own close.
    if (m_inputSystem.isPressed(Action::Cancel)
        && !m_inventoryUI.isOpen() && !m_fermenterUI.isOpen()) {
        m_running = false;
    }

    if (m_inputSystem.isPressed(Action::DebugToggle)) {
        m_debugOverlay.toggle();
    }

    if (m_inputSystem.isPressed(Action::DebugDrain)) {
        EnergySystem::drain(m_registry, 10);
    }
}

void GameLoop::update(float dt) {
    // Time system runs first — callbacks may fire here (crop growth, fermenter tick, etc.)
    m_timeSystem.update(dt);
    m_energySystem.update(m_registry, m_timeSystem);

    // Modal UIs consume input first (toggle, click, drag).
    m_inventoryUI.update(m_registry, m_inputSystem, dt);
    m_fermenterUI.update(m_registry, m_inputSystem, m_fermenterSystem, dt);

    // When any modal UI is open, suppress player movement and world actions.
    bool anyModalOpen = m_inventoryUI.isOpen() || m_fermenterUI.isOpen();
    if (!anyModalOpen) {
        m_playerInputSystem.update(m_registry, m_inputSystem);
        m_movementSystem.update(m_registry, dt);
        m_collisionSystem.update(m_registry, m_tileMap, dt);
        m_playerActionSystem.update(m_registry, m_inputSystem);
        m_hotbarUI.update(m_registry, m_inputSystem);
    }

    m_animationSystem.update(m_registry, dt);
    m_cameraSystem.update(m_registry, dt);
}

void GameLoop::render(SDL_Renderer* renderer, [[maybe_unused]] float alpha) {
    // Read camera position from the Camera component.
    float camX = 0.0f, camY = 0.0f;
    int viewW = 380, viewH = 180;

    auto cameraView = m_registry.view<Camera>();
    for (auto entity : cameraView) {
        const auto& cam = cameraView.get<Camera>(entity);
        camX  = cam.renderX;
        camY  = cam.renderY;
        viewW = static_cast<int>(cam.viewportW);
        viewH = static_cast<int>(cam.viewportH);
        break; // only one camera
    }

    SDL_SetRenderDrawColor(renderer, 24, 32, 38, 255);
    SDL_RenderClear(renderer);

    // Draw world tiles first (ground → buildings → objects layers).
    if (m_tileMap.isLoaded()) {
        m_tileMap.render(renderer, camX, camY, viewW, viewH);
    }

    // Draw farm tile overlays (ground-level, under entities).
    m_farmingSystem.render(m_registry, renderer, camX, camY);

    // Draw ECS entities (player, NPCs, items) on top.
    m_renderSystem.update(m_registry, renderer, camX, camY);

    // Energy bar HUD: bottom-left corner, always visible.
    {
        auto energyView = m_registry.view<PlayerTag, Energy>();
        for (auto entity : energyView) {
            const auto& e = energyView.get<Energy>(entity);
            int eMax = static_cast<int>(e.max * e.penalty);
            float ratio = (eMax > 0) ? static_cast<float>(e.current) / eMax : 0.0f;

            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

            // Background bar (dark).
            SDL_SetRenderDrawColor(renderer, 20, 20, 20, 200);
            SDL_Rect bg = {4, viewH - 8, 42, 6};
            SDL_RenderFillRect(renderer, &bg);

            // Fill bar — green > amber below 30% > red below 15%.
            if (ratio > 0.30f)       SDL_SetRenderDrawColor(renderer, 60, 180, 80, 255);
            else if (ratio > 0.15f)  SDL_SetRenderDrawColor(renderer, 220, 160, 40, 255);
            else                     SDL_SetRenderDrawColor(renderer, 200, 50, 40, 255);

            SDL_Rect fill = {5, viewH - 7, static_cast<int>(40.0f * ratio), 4};
            SDL_RenderFillRect(renderer, &fill);
            break;
        }
    }

    // Day/night tint overlay (drawn over the world, under the debug HUD).
    auto tint = m_timeSystem.getDayNightTint();
    if (tint.a > 0) {
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, tint.r, tint.g, tint.b, tint.a);
        SDL_Rect fullScreen = {0, 0, viewW, viewH};
        SDL_RenderFillRect(renderer, &fullScreen);
    }

    // Hotbar: always visible, rendered after tint so it stays bright.
    m_hotbarUI.render(m_registry, renderer);

    // Modal UIs: render on top of everything when open.
    m_inventoryUI.render(m_registry, renderer);
    m_fermenterUI.render(m_registry, renderer);

    // Debug overlay: render at native resolution for crisp text.
    if (m_debugOverlay.isVisible()) {
        int fps = (m_lastFrameTime > 0.0f)
                  ? static_cast<int>(1.0f / m_lastFrameTime)
                  : 0;
        m_debugOverlay.pushLine("FPS: " + std::to_string(fps));
        m_debugOverlay.pushLine(m_timeSystem.formatTime());
        m_debugOverlay.pushLine(EnergySystem::formatDebug(m_registry));
        m_debugOverlay.pushLine(FarmingSystem::formatDebug(m_registry));
        m_debugOverlay.pushLine(InventorySystem::formatDebug(m_registry));

        auto playerView = m_registry.view<PlayerTag, Transform>();
        for (auto entity : playerView) {
            const auto& tf = playerView.get<Transform>(entity);
            m_debugOverlay.pushLine(
                "Pos: " + std::to_string(static_cast<int>(tf.x))
                + ", " + std::to_string(static_cast<int>(tf.y)));
            break;
        }

        SDL_RenderSetLogicalSize(renderer, 0, 0);
        m_debugOverlay.render(renderer);
        SDL_RenderSetLogicalSize(renderer, 380, 180);
    }

    SDL_RenderPresent(renderer);
}
