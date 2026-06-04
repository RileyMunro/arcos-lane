#pragma once

#include "ecs/Registry.h"

class InputSystem;
class ItemDatabase;
class TileMap;
class FarmingSystem;
class InteractSystem;
class EnergySystem;
class TimeSystem;
class FermenterUI;

// Dispatches the player's E-key interact action based on context.
//
// On Action::Interact press:
//   1. Check farm-tile interactions (tool dispatch via FarmingSystem)
//   2. Check world-entity interactions via InteractSystem (bed, water source, fermenter)
class PlayerActionSystem {
public:
    void init(const ItemDatabase& itemDb, FarmingSystem& farming,
              const TileMap& tileMap, InteractSystem& interact,
              EnergySystem& energy, TimeSystem& time,
              FermenterUI& fermenterUI);

    void update(Registry& registry, const InputSystem& input);

private:
    const ItemDatabase* m_itemDb      = nullptr;
    FarmingSystem*      m_farming     = nullptr;
    const TileMap*      m_tileMap     = nullptr;
    InteractSystem*     m_interact    = nullptr;
    EnergySystem*       m_energy      = nullptr;
    TimeSystem*         m_time        = nullptr;
    FermenterUI*        m_fermenterUI = nullptr;
};
