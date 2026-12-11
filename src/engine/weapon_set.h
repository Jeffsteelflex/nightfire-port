#pragma once

#include <array>
#include <cstdint>

constexpr int kPickupSlotsPerSet = 5;
constexpr int kPickupSets = 11;  // Rows stored in the disc's PickupMatrix.
constexpr int kRandomPickupSet = kPickupSets - 1;
constexpr int kCustomPickupSet = kPickupSets;

using CustomWeaponSet = std::array<int16_t, kPickupSlotsPerSet>;
