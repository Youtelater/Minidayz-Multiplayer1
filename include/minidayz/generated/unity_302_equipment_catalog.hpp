#pragma once
#include <cstddef>
#include <cstdint>

namespace minidayz::items {

// Generated from data/stage1/unity_302_equipment_catalog.json. Do not edit.
// Unity 3.0.2 equipment rows absent from the original 63-row catalog.
// Slot 0=head, slot 1=vest; player_var is player var7 (helmets) or var11 (vests).
struct Unity302EquipmentRow {
    std::uint16_t item_id;
    std::uint8_t slot;
    std::uint16_t source_object;
    std::uint8_t player_var;
    float warmth, helmet, outerwear, vest, pants;
    bool accepts_battery;
    std::uint64_t event_uid;
};
inline constexpr std::size_t kUnity302EquipmentRowCount = 32;
inline constexpr Unity302EquipmentRow kUnity302EquipmentRows[] = {
    {278, 0, 1861, 36, 2.0f, 4.0f, 0.0f, 0.0f, 0.0f, false, 8412164013644874ULL},
    {279, 0, 2046, 37, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, true, 5916700850571350ULL},
    {280, 0, 2048, 38, 3.0f, 3.0f, 0.0f, 0.0f, 0.0f, true, 148662850111794ULL},
    {281, 0, 2049, 39, 3.0f, 3.0f, 0.0f, 0.0f, 0.0f, true, 3116244734085608ULL},
    {282, 0, 2050, 40, 3.0f, 7.0f, 0.0f, 0.0f, 0.0f, false, 0ULL},
    {283, 0, 2051, 41, 3.0f, 7.0f, 0.0f, 0.0f, 0.0f, false, 0ULL},
    {284, 0, 2052, 42, 3.0f, 7.0f, 0.0f, 0.0f, 0.0f, true, 5145933369090430ULL},
    {285, 0, 2053, 43, 3.0f, 7.0f, 0.0f, 0.0f, 0.0f, true, 0ULL},
    {286, 0, 2054, 44, 3.0f, 7.0f, 0.0f, 0.0f, 0.0f, true, 0ULL},
    {287, 0, 2055, 45, 3.0f, 7.0f, 0.0f, 0.0f, 0.0f, true, 0ULL},
    {288, 0, 2056, 46, 3.0f, 7.0f, 0.0f, 0.0f, 0.0f, true, 0ULL},
    {289, 0, 2057, 47, 3.0f, 7.0f, 0.0f, 0.0f, 0.0f, true, 0ULL},
    {290, 0, 2058, 48, 3.0f, 8.0f, 0.0f, 0.0f, 0.0f, false, 2899378799301552ULL},
    {291, 0, 2060, 49, 3.0f, 6.0f, 0.0f, 0.0f, 0.0f, false, 122667942290861ULL},
    {292, 0, 2061, 50, 3.0f, 6.0f, 0.0f, 0.0f, 0.0f, false, 7169990849133776ULL},
    {293, 0, 2068, 57, 3.0f, 7.0f, 0.0f, 0.0f, 0.0f, false, 8609983601100943ULL},
    {294, 0, 2069, 58, 3.0f, 7.0f, 0.0f, 0.0f, 0.0f, false, 716256909604883ULL},
    {295, 0, 2070, 59, 3.0f, 7.0f, 0.0f, 0.0f, 0.0f, false, 7897951937101062ULL},
    {296, 0, 2071, 60, 3.0f, 7.0f, 0.0f, 0.0f, 0.0f, false, 2402653147984092ULL},
    {297, 0, 2062, 51, 3.0f, 6.0f, 0.0f, 0.0f, 0.0f, true, 4235394314006292ULL},
    {298, 0, 2063, 52, 3.0f, 6.0f, 0.0f, 0.0f, 0.0f, true, 5931619327440551ULL},
    {299, 0, 2072, 61, 2.0f, 4.0f, 0.0f, 0.0f, 0.0f, false, 5646827766219044ULL},
    {416, 1, 2021, 17, 0.0f, 0.0f, 0.0f, 4.0f, 0.0f, false, 987833880348558ULL},
    {789, 0, 1429, 30, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, true, 413825157546858ULL},
    {791, 0, 1431, 31, 3.0f, 3.0f, 0.0f, 0.0f, 0.0f, true, 108288980352758ULL},
    {792, 0, 1432, 32, 3.0f, 3.0f, 0.0f, 0.0f, 0.0f, true, 109806687128585ULL},
    {875, 0, 2110, 62, 2.0f, 5.0f, 0.0f, 0.0f, 0.0f, false, 4504595365567216ULL},
    {876, 0, 2111, 63, 3.0f, 3.0f, 0.0f, 0.0f, 0.0f, false, 4488241067981613ULL},
    {1422, 0, 2064, 53, 3.0f, 6.0f, 0.0f, 0.0f, 0.0f, true, 3947000838898146ULL},
    {1423, 0, 2065, 54, 3.0f, 6.0f, 0.0f, 0.0f, 0.0f, true, 2958539885325682ULL},
    {1424, 0, 2066, 55, 3.0f, 6.0f, 0.0f, 0.0f, 0.0f, true, 2402508430157005ULL},
    {1425, 0, 2067, 56, 3.0f, 6.0f, 0.0f, 0.0f, 0.0f, true, 1143246187527771ULL},
};
} // namespace minidayz::items
