#pragma once

#include <entt/entt.hpp>

// Type aliases so the rest of the codebase never directly references EnTT
// names. If the underlying library ever changes, only this file needs updating.

using Registry = entt::registry;
using Entity   = entt::entity;

inline constexpr Entity NULL_ENTITY = entt::null;
