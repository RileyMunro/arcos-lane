#pragma once

#include <SDL.h>
#include <array>
#include <cstring>

// Abstract game actions decoupled from physical keys.
// Each action supports two bindings (primary + alt) for convenience
// (e.g. WASD and arrow keys for movement).
enum class Action {
    MoveUp,
    MoveDown,
    MoveLeft,
    MoveRight,
    Interact,
    Cancel,
    Pause,
    Inventory,
    Ship,
    DebugToggle,
    DebugDrain,   // F2 — drain 10 energy (debug only)
    ToolCycle,    // Q — cycle equipped tool
    COUNT // must be last — used to size arrays
};

inline constexpr int ACTION_COUNT = static_cast<int>(Action::COUNT);

// Mouse button indices for mouseHeld/mousePressed/mouseReleased queries.
enum class MouseButton {
    Left   = 0,
    Middle = 1,
    Right  = 2,
    COUNT
};

inline constexpr int MOUSE_BUTTON_COUNT = static_cast<int>(MouseButton::COUNT);

// Manages keyboard + mouse state and maps physical keys to abstract actions.
// Designed so gamepad support can be added later by extending the Binding
// struct with an SDL_GameControllerButton field and polling the controller
// alongside the keyboard in update().
//
// Usage each frame:
//   1. Call processEvent() inside the SDL_PollEvent loop
//   2. Call update() once after the event loop
//   3. Query isHeld/isPressed/isReleased as needed
class InputSystem {
public:
    InputSystem();

    // Feed SDL events (handles SDL_QUIT, mouse motion/buttons).
    void processEvent(const SDL_Event& event);

    // Snapshot keyboard state and compute pressed/released edges.
    // Call once per frame after all events have been polled.
    void update();

    // --- Action queries (keyboard) ---
    bool isHeld(Action action)     const;  // key is currently down
    bool isPressed(Action action)  const;  // key went down this frame
    bool isReleased(Action action) const;  // key went up this frame

    // Rebind a key at runtime. slot 0 = primary, slot 1 = alt.
    void bind(Action action, SDL_Scancode key, int slot = 0);

    // --- Mouse queries ---
    int  mouseX() const { return m_mouseX; }
    int  mouseY() const { return m_mouseY; }
    int  scrollY() const { return m_scrollSnap; }  // +1 up, -1 down (this frame)
    bool mouseHeld(MouseButton btn)     const;
    bool mousePressed(MouseButton btn)  const;
    bool mouseReleased(MouseButton btn) const;

    // True after SDL_QUIT event is received.
    bool shouldQuit() const { return m_quit; }

private:
    // --- Keyboard bindings ---
    struct Binding {
        SDL_Scancode primary = SDL_SCANCODE_UNKNOWN;
        SDL_Scancode alt     = SDL_SCANCODE_UNKNOWN;
        // Future: SDL_GameControllerButton gamepad = SDL_CONTROLLER_BUTTON_INVALID;
    };

    std::array<Binding, ACTION_COUNT> m_bindings;
    std::array<bool, ACTION_COUNT>    m_held{};
    std::array<bool, ACTION_COUNT>    m_pressed{};
    std::array<bool, ACTION_COUNT>    m_released{};
    std::array<bool, ACTION_COUNT>    m_prevHeld{};

    // --- Mouse state ---
    int m_mouseX     = 0;
    int m_mouseY     = 0;
    int m_scrollY    = 0;  // accumulator (written by processEvent)
    int m_scrollSnap = 0;  // snapshot (read by consumers via scrollY())
    std::array<bool, MOUSE_BUTTON_COUNT> m_mouseHeld{};
    std::array<bool, MOUSE_BUTTON_COUNT> m_mousePressed{};
    std::array<bool, MOUSE_BUTTON_COUNT> m_mouseReleased{};
    std::array<bool, MOUSE_BUTTON_COUNT> m_prevMouseHeld{};

    bool m_quit = false;
};
