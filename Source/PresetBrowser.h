#pragma once
#include "Patches.h"

namespace fx::browse {
// A folder is an existing sound role, not a renumbered preset bank.
// These indices match the factory IDs already saved in host projects.
inline constexpr int folderCount=int(std::size(roles));
inline constexpr int presetsPerFolder=int(std::size(styles)*std::size(textures));
inline constexpr int presetCount=folderCount*presetsPerFolder;
static_assert(presetCount==240);

inline constexpr int folderOf(int presetId) { return presetId/presetsPerFolder; }
inline constexpr int firstInFolder(int folder) { return folder*presetsPerFolder; }
inline constexpr int positionInFolder(int presetId) { return presetId%presetsPerFolder; }
inline constexpr int step(int presetId,bool forward) {
 return firstInFolder(folderOf(presetId))
        +(positionInFolder(presetId)+presetsPerFolder+(forward?1:-1))%presetsPerFolder;
}

inline std::string nameInFolder(int presetId) {
 auto position=positionInFolder(presetId);
 return std::string(styles[position/std::size(textures)])+" "+textures[position%std::size(textures)];
}
}
