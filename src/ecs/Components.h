#pragma once

#include <SDL.h>
#include <entt/entt.hpp>
#include <string>
#include <array>
#include <vector>
#include <unordered_map>

// ============================================================
// Components — plain data structs, no methods.
//
// Entities are IDs. Components are data. Systems are logic.
// Keep components as dumb as possible so systems can compose freely.
// ============================================================

// World position in pixels. Origin is top-left of the map.
struct Transform {
    float x = 0.0f;
    float y = 0.0f;
};

// Visual representation of an entity.
// texture is NON-OWNING — lifetime is managed by TextureCache (task 1.4+).
// For now, test textures are held by the scene that creates them.
struct Sprite {
    SDL_Texture*     texture = nullptr; // non-owning raw pointer
    SDL_Rect         srcRect = {0, 0, 0, 0};
    int              layer   = 0;       // lower layers draw first (under higher layers)
    SDL_RendererFlip flip    = SDL_FLIP_NONE;
};

// Movement intent expressed as a normalized direction + scalar speed.
// InputSystem writes dx/dy each tick; MovementSystem applies them.
//   position += (dx, dy) * speed * dt
// dx/dy should stay in [-1, 1]. Diagonal movement must be normalized
// before writing so it doesn't move faster than cardinal directions.
struct Velocity {
    float dx    = 0.0f;   // horizontal direction: -1 left, 0 still, 1 right
    float dy    = 0.0f;   // vertical direction:   -1 up,   0 still, 1 down
    float speed = 100.0f; // pixels per second at full direction magnitude
};

// Axis-aligned bounding box used for collision detection.
// rect is in LOCAL space — offset from the entity's Transform position.
// (Allows the hitbox to be smaller than or offset from the sprite.)
struct Collider {
    SDL_Rect rect  = {0, 0, 0, 0};
    bool     solid = true; // solid = blocks movement; false = trigger zone only
};

// Marker component — no data. Identifies the player-controlled entity.
// Systems that should only run for the player query for this tag.
struct PlayerTag {};

// A single animation clip: a sequence of source rects played at a fixed rate.
struct AnimationDef {
    std::vector<SDL_Rect> frames;
    float frameDuration = 0.15f; // seconds per frame
};

// All named animation clips for an entity (e.g. "walk_down", "idle_left").
struct Animation {
    std::unordered_map<std::string, AnimationDef> animations;
};

// Runtime playback state. Updated by AnimationSystem each tick.
struct AnimationState {
    std::string currentAnim = "idle_down";
    int         frameIndex  = 0;
    float       elapsed     = 0.0f;
};

// Camera viewport state. Attached to a single "camera entity".
// CameraSystem writes position each tick; RenderSystem reads it.
struct Camera {
    float x = 0.0f;             // world-space top-left of viewport
    float y = 0.0f;
    float viewportW = 380.0f;   // matches SDL logical resolution
    float viewportH = 180.0f;
    entt::entity target = entt::null; // entity to follow
    float mapW = 0.0f;          // map pixel bounds for clamping
    float mapH = 0.0f;
    float shakeIntensity = 0.0f;  // current max shake offset (px)
    float shakeDuration  = 0.0f;  // seconds remaining
    float shakeDecay     = 1.0f;  // intensity falloff rate
    float renderX = 0.0f;       // final position (after follow + clamp + shake)
    float renderY = 0.0f;
};

enum class Direction { Down, Left, Up, Right };

// Which way the entity is facing. Written by input, read by AnimationSystem.
struct Facing {
    Direction dir = Direction::Down;
};

// Player energy / stamina. Drained by farming actions, restored by sleeping.
// penalty is applied to max energy the morning after passing out.
struct Energy {
    int   current = 100;  // 0–max
    int   max     = 100;  // base maximum
    float penalty = 1.0f; // 1.0 = normal, 0.8 = after passing out
};

// A single slot in the inventory grid.
struct InventorySlot {
    std::string itemId;         // "" = empty slot
    int         quantity   = 0;
    int         quality    = 0; // 0–3 star quality rating
    int         durability = -1; // -1 = N/A; >=0 = current charges (e.g. hydropulse water)
};

// Player inventory: 40 slots (5 rows x 8 cols).
// Slots 0–7 are the hotbar (always visible at bottom of screen).
// selectedSlot is the active hotbar index (0–7).
struct Inventory {
    static constexpr int COLS         = 8;
    static constexpr int ROWS         = 5;
    static constexpr int TOTAL_SLOTS  = COLS * ROWS;  // 40
    static constexpr int HOTBAR_SLOTS = COLS;          // 8

    std::array<InventorySlot, TOTAL_SLOTS> slots{};
    int selectedSlot = 0; // 0–7, active hotbar index
};

// --- Farm grid (architecture rule: tiles are a 2D array, not ECS entities) ---
struct FarmTile {
    bool tilled  = false;
    bool watered = false;

    // Crop state (empty cropId = no crop planted)
    std::string cropId;          // "" = empty, "glowwheat" / "moonpods" / etc.
    int   growthStage   = 0;     // 0 = seed, increments daily when watered
    int   totalStages   = 0;     // from CropDefinition, cached on plant
    float waterLevel    = 0.0f;  // 0.0–1.0
    bool  dead          = false;

    // Quality tracking
    int daysAlive       = 0;     // total days since planting
    int daysWatered     = 0;     // days the tile was watered (for quality calc)
};

struct FarmGridComponent {
    int   gridWidth  = 0;
    int   gridHeight = 0;
    float originX    = 0.0f;  // world-pixel top-left
    float originY    = 0.0f;
    std::vector<FarmTile> tiles;  // row-major, size = w * h
};

// Marker for entities the player can interact with via E key.
// InteractSystem queries these to find the nearest interactable in range.
struct Interactable {
    float radius = 20.0f;   // max interaction distance (center-to-center, px)
    std::string type;        // "fermenter", "bed", "water_source", etc.
};

// Fermenter building state. Processing countdown decremented by onNewDay callback.
struct FermenterData {
    std::string inputItemId;   // "" if empty
    int  inputQuantity = 0;
    int  inputQuality  = 0;
    int  daysRemaining = 0;    // countdown, decremented on onNewDay
    bool complete      = false;
};
