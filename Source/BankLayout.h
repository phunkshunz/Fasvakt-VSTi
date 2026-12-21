#pragma once
#include <array>
namespace fx::bank {
inline constexpr int legacyFolders=12, legacyPerFolder=20, legacyCount=legacyFolders*legacyPerFolder;
inline constexpr int tonalFolders=6, tonalPerFolder=12, tonalCount=tonalFolders*tonalPerFolder;
inline constexpr int folders=legacyFolders+tonalFolders, count=legacyCount+tonalCount;
inline constexpr std::array<const char*,tonalFolders> tonalName={"BASEMENT CHORDS","OFFBEAT DUB","MUTED PLUCKS","GHOST TEXTURES","TONAL FRAGMENTS","DRY SEQUENCES"};
inline constexpr std::array<const char*,tonalFolders> tonalNameSV={"KÄLLARACKORD","BAKTAKTSDUB","DÄMPADE PLUCK","SPÖKTEXTURER","TONFRAGMENT","TORRA SEKVENSER"};
inline constexpr int folderOf(int presetId) {
 return presetId<legacyCount?presetId/legacyPerFolder:legacyFolders+(presetId-legacyCount)/tonalPerFolder;
}
inline constexpr int sizeOf(int folder) { return folder<legacyFolders?legacyPerFolder:tonalPerFolder; }
inline constexpr int firstIn(int folder) {
 return folder<legacyFolders?folder*legacyPerFolder:legacyCount+(folder-legacyFolders)*tonalPerFolder;
}
inline constexpr int positionOf(int presetId) { return presetId-firstIn(folderOf(presetId)); }
inline constexpr int step(int presetId,bool forward) {
 const auto folder=folderOf(presetId);
 const auto size=sizeOf(folder);
 return firstIn(folder)+(positionOf(presetId)+size+(forward?1:-1))%size;
}
static_assert(legacyCount==240&&count==312);
}
