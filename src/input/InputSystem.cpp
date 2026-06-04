#include "input/InputSystem.h"

InputSystem::InputSystem() {
    m_held.fill(false);
    m_pressed.fill(false);
    m_released.fill(false);
    m_prevHeld.fill(false);

    m_mouseHeld.fill(false);
    m_mousePressed.fill(false);
    m_mouseReleased.fill(false);
    m_prevMouseHeld.fill(false);

    // Default bindings: primary + alt for each action.
    m_bindings[static_cast<int>(Action::MoveUp)]    = { SDL_SCANCODE_W,      SDL_SCANCODE_UP    };
    m_bindings[static_cast<int>(Action::MoveDown)]  = { SDL_SCANCODE_S,      SDL_SCANCODE_DOWN  };
    m_bindings[static_cast<int>(Action::MoveLeft)]  = { SDL_SCANCODE_A,      SDL_SCANCODE_LEFT  };
    m_bindings[static_cast<int>(Action::MoveRight)] = { SDL_SCANCODE_D,      SDL_SCANCODE_RIGHT };
    m_bindings[static_cast<int>(Action::Interact)]  = { SDL_SCANCODE_E,      SDL_SCANCODE_SPACE };
    m_bindings[static_cast<int>(Action::Cancel)]    = { SDL_SCANCODE_ESCAPE, SDL_SCANCODE_UNKNOWN };
    m_bindings[static_cast<int>(Action::Pause)]     = { SDL_SCANCODE_P,      SDL_SCANCODE_UNKNOWN };
    m_bindings[static_cast<int>(Action::Inventory)] = { SDL_SCANCODE_TAB,    SDL_SCANCODE_UNKNOWN };
    m_bindings[static_cast<int>(Action::Ship)]        = { SDL_SCANCODE_F,      SDL_SCANCODE_UNKNOWN };
    m_bindings[static_cast<int>(Action::DebugToggle)] = { SDL_SCANCODE_F1,     SDL_SCANCODE_UNKNOWN };
    m_bindings[static_cast<int>(Action::DebugDrain)]  = { SDL_SCANCODE_F2,     SDL_SCANCODE_UNKNOWN };
    m_bindings[static_cast<int>(Action::ToolCycle)]  = { SDL_SCANCODE_Q,      SDL_SCANCODE_UNKNOWN };
}

void InputSystem::processEvent(const SDL_Event& event) {
    switch (event.type) {
    case SDL_QUIT:
        m_quit = true;
        break;
    case SDL_MOUSEMOTION:
        m_mouseX = event.motion.x;
        m_mouseY = event.motion.y;
        break;
    case SDL_MOUSEWHEEL:
        m_scrollY += event.wheel.y;
        break;
    default:
        break;
    }
}

void InputSystem::update() {
    // Snapshot scroll accumulated during processEvent(), then reset.
    m_scrollSnap = m_scrollY;
    m_scrollY = 0;

    // --- Keyboard ---
    const Uint8* keys = SDL_GetKeyboardState(nullptr);

    m_prevHeld = m_held;

    for (int i = 0; i < ACTION_COUNT; ++i) {
        const Binding& b = m_bindings[i];
        bool down = false;

        if (b.primary != SDL_SCANCODE_UNKNOWN && keys[b.primary])
            down = true;
        if (b.alt != SDL_SCANCODE_UNKNOWN && keys[b.alt])
            down = true;

        m_held[i]     = down;
        m_pressed[i]  = down && !m_prevHeld[i];
        m_released[i] = !down && m_prevHeld[i];
    }

    // --- Mouse buttons ---
    Uint32 buttons = SDL_GetMouseState(nullptr, nullptr);
    m_prevMouseHeld = m_mouseHeld;

    m_mouseHeld[0] = (buttons & SDL_BUTTON_LMASK) != 0;
    m_mouseHeld[1] = (buttons & SDL_BUTTON_MMASK) != 0;
    m_mouseHeld[2] = (buttons & SDL_BUTTON_RMASK) != 0;

    for (int i = 0; i < MOUSE_BUTTON_COUNT; ++i) {
        m_mousePressed[i]  = m_mouseHeld[i] && !m_prevMouseHeld[i];
        m_mouseReleased[i] = !m_mouseHeld[i] && m_prevMouseHeld[i];
    }
}

bool InputSystem::isHeld(Action action) const {
    int i = static_cast<int>(action);
    return i >= 0 && i < ACTION_COUNT && m_held[i];
}

bool InputSystem::isPressed(Action action) const {
    int i = static_cast<int>(action);
    return i >= 0 && i < ACTION_COUNT && m_pressed[i];
}

bool InputSystem::isReleased(Action action) const {
    int i = static_cast<int>(action);
    return i >= 0 && i < ACTION_COUNT && m_released[i];
}

void InputSystem::bind(Action action, SDL_Scancode key, int slot) {
    int i = static_cast<int>(action);
    if (i < 0 || i >= ACTION_COUNT) return;

    if (slot == 0)
        m_bindings[i].primary = key;
    else
        m_bindings[i].alt = key;
}

bool InputSystem::mouseHeld(MouseButton btn) const {
    int i = static_cast<int>(btn);
    return i >= 0 && i < MOUSE_BUTTON_COUNT && m_mouseHeld[i];
}

bool InputSystem::mousePressed(MouseButton btn) const {
    int i = static_cast<int>(btn);
    return i >= 0 && i < MOUSE_BUTTON_COUNT && m_mousePressed[i];
}

bool InputSystem::mouseReleased(MouseButton btn) const {
    int i = static_cast<int>(btn);
    return i >= 0 && i < MOUSE_BUTTON_COUNT && m_mouseReleased[i];
}
