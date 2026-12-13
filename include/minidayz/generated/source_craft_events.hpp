#pragma once
#include <cstddef>
#include <cstdint>
namespace minidayz::items {
enum class SourceCraftOutputKind : std::uint8_t {ground_item, inventory_item, building_mode, world_object};
struct SourceCraftEvent {
    const char* function;
    std::uint64_t source_uid;
    SourceCraftOutputKind kind;
    std::uint16_t result;
    float source_wait_seconds;
};
inline constexpr std::size_t kOriginalCraftFunctionCount = 19;
inline constexpr SourceCraftEvent kOriginalCraftFunctions[] = {
    {"Craft_1",3394606754986424ULL,SourceCraftOutputKind::ground_item,454,5.00f},
    {"Craft_21",5857097494378506ULL,SourceCraftOutputKind::inventory_item,51,5.00f},
    {"Craft_22",6171369527712243ULL,SourceCraftOutputKind::inventory_item,51,5.00f},
    {"Craft_3",6293809025927058ULL,SourceCraftOutputKind::inventory_item,23,3.00f},
    {"Craft_31",2239503927585829ULL,SourceCraftOutputKind::inventory_item,23,3.00f},
    {"Craft_32",4965810052695226ULL,SourceCraftOutputKind::inventory_item,23,3.00f},
    {"Craft_33",6261597536526534ULL,SourceCraftOutputKind::inventory_item,23,3.00f},
    {"Craft_34",1095807241173636ULL,SourceCraftOutputKind::inventory_item,23,3.00f},
    {"Craft_4",9521528803584301ULL,SourceCraftOutputKind::ground_item,455,5.00f},
    {"Craft_5",4860170170632921ULL,SourceCraftOutputKind::ground_item,163,5.00f},
    {"Craft_ak",8016043411981855ULL,SourceCraftOutputKind::inventory_item,147,0.00f},
    {"Craft_bed",317701422318052ULL,SourceCraftOutputKind::building_mode,12,0.00f},
    {"Craft_bed1",362363248998085ULL,SourceCraftOutputKind::building_mode,12,0.00f},
    {"Craft_fishing_rod",642735773637272ULL,SourceCraftOutputKind::world_object,837,4.00f},
    {"Craft_molotov_flare",554787549161111ULL,SourceCraftOutputKind::inventory_item,102,0.00f},
    {"Craft_molotov_whiskey",832456160298927ULL,SourceCraftOutputKind::inventory_item,102,0.00f},
    {"Craft_rail",7958912387827208ULL,SourceCraftOutputKind::inventory_item,148,0.00f},
    {"Craft_tent",596327516047430ULL,SourceCraftOutputKind::ground_item,117,5.00f},
    {"Craft_xiaoyinqi",9837716596519874ULL,SourceCraftOutputKind::inventory_item,127,5.00f},
};
} // namespace minidayz::items
