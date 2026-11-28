#pragma once
#include <array>
#include <cstddef>

namespace minidayz::items::ui {

// Coordinates shared by the 320x240 inventory renderer and touch input.
struct Rect {
    int x{},y{},w{},h{};
    constexpr bool contains(int px,int py) const noexcept {
        return px>=x && px<x+w && py>=y && py<y+h;
    }
};
inline constexpr std::array<Rect,9> kEquipment{{
    {9,55,49,25},     // head
    {61,55,49,25},    // coat
    {9,83,49,25},     // vest
    {61,83,49,25},    // pants
    {9,111,49,25},    // hands
    {9,139,49,25},    // backpack
    {61,139,49,25},   // satchel
    {61,111,49,25},   // firearm
    {9,167,49,25}     // quick pistol
}};
inline constexpr int kPageSize=15;
inline constexpr Rect kEquipmentPanel{6,43,107,152};
inline constexpr Rect kStoragePanel{117,43,197,152};
inline constexpr int kSlotSize=28;
inline constexpr Rect kActions{0,198,320,22};
inline constexpr Rect kPageNavigation{9,225,302,14};

constexpr int equipment_at(int x,int y) noexcept {
    for(std::size_t i=0;i<kEquipment.size();++i)
        if(kEquipment[i].contains(x,y))return static_cast<int>(i);
    return -1;
}
// Keep stable inventory indices so old saves and drag transactions use
// the same slots regardless of the displayed storage group.
constexpr Rect inventory_cell(int local, std::size_t page = 0) noexcept {
    if (local < 0 || local >= kPageSize) return {};
    if (page != 0)
        return {125+(local%5)*37, 68+(local/5)*42, kSlotSize,kSlotSize};
    // Keep the three clothing groups contiguous in the model. The six
    // general carry slots share the bottom row.
    if (local < 6)
        return {123+local*31,68,kSlotSize,kSlotSize};
    if (local < 9)
        return {123+(local-6)*31,110,kSlotSize,kSlotSize};
    return {123+(local-9)*31,154,kSlotSize,kSlotSize};
}

constexpr int inventory_at(int x,int y,std::size_t page) noexcept {
    for(int local=0;local<kPageSize;++local)
        if(inventory_cell(local,page).contains(x,y))
            return static_cast<int>(page*kPageSize)+local;
    return -1;
}
inline constexpr int kNearbyRows=6;
inline constexpr Rect kNearbyPrevious{12,209,80,22};
inline constexpr Rect kNearbyClose{120,209,80,22};
inline constexpr Rect kNearbyNext{228,209,80,22};
constexpr Rect nearby_row(int index) noexcept {
    return {12,34+index*27,296,25};
}

constexpr int action_at(int x,int y) noexcept {
    return kActions.contains(x,y) ? x/64 : -1;
}

// Tent / Supplies Stash is a different 5x3 dual-pane inventory.
// Its touch hitboxes must match the exact painted cells and ignore the
// 2px horizontal/3px vertical gutters, not round outside taps into slot 0.
struct StorageTouch {
    bool valid{};
    bool carried{};
    int local{-1};
};
constexpr StorageTouch storage_at(int px,int py) noexcept {
    if(py<99 || py>=219)return {};
    const int row=(py-99)/40;
    if(row<0 || row>=3 || (py-99)%40>=37)return {};
    for(int side=0;side<2;++side){
        const int left=side==0?8:166;
        if(px<left || px>=left+150)continue;
        const int col=(px-left)/30;
        if(col>=5 || (px-left)%30>=28)continue;
        return {true,side==0,row*5+col};
    }
    return {};
}

} // namespace minidayz::items::ui
