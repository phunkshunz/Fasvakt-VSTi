#pragma once
#include "Patches.h"

namespace fx::browse {
inline constexpr int folderCount=bank::folders, presetCount=bank::count;
inline constexpr auto folderOf=bank::folderOf;
inline constexpr auto firstInFolder=bank::firstIn;
inline constexpr auto positionInFolder=bank::positionOf;
inline constexpr auto sizeOfFolder=bank::sizeOf;
inline constexpr auto step=bank::step;
inline std::string nameInFolder(int id) {
 const auto position=positionInFolder(id);
 if(id>=bank::legacyCount)return tonal::recipes[folderOf(id)-bank::legacyFolders][position].name;
 return std::string(styles[position/std::size(textures)])+" "+textures[position%std::size(textures)];
}
inline const char* nameOfFolder(int folder, bool sv) {
 static constexpr const char* svLegacy[]={"TRÄKLICK","SKINNSLAG","KANTSLAG","DUBSTAB","IHÅLIG PULS","GUMMISEKVENS","TONAD PERC","INDUSTRIELL","DJUPA ACKORD","DÄMPADE KEYS","DRÖNARE","RÖRELSE"};
 static_assert(std::size(svLegacy)==bank::legacyFolders&&std::size(roles)==bank::legacyFolders);
 if(folder<bank::legacyFolders)return sv?svLegacy[folder]:roles[folder];
 return sv?bank::tonalNameSV[size_t(folder-bank::legacyFolders)]:bank::tonalName[size_t(folder-bank::legacyFolders)];
}
}
