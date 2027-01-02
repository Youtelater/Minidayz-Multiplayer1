#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace minidayz::items::ui {

// Coordinates shared by the 320x240 inventory renderer and touch input.
struct Rect {
    int x{},y{},w{},h{};
    constexpr bool contains(int px,int py) const noexcept {
        return px>=x && px<x+w && py>=y && py<y+h;
    }
};
// Original GUI_layout, GUI background object 22, UID 4775:
// anchor (-1932,528), size 838x566, origin (0.5,292/566).
// Source layout occupies the entire 320x240 lower touchscreen. Apply
// the SAME edge-to-edge projection to art, slots and touch input.
// The original 838:566 aspect is adapted to 320:240 (no hidden margins).
inline constexpr int kSourceLeft=-2351;
inline constexpr int kSourceTop=236;
constexpr int project_x(int n) noexcept {return (n*320+419)/838;}
constexpr int project_y(int n) noexcept {return (n*240+283)/566;}
constexpr int project_length(int n) noexcept {return project_x(n);}
constexpr Rect project_rect(int x,int y,int w,int h) noexcept {
    const int left=project_x(x-kSourceLeft),top=project_y(y-kSourceTop);
    return {left,top,project_x(x+w-kSourceLeft)-left,
                     project_y(y+h-kSourceTop)-top};
}
inline constexpr Rect kInventoryPanel=project_rect(-2351,236,838,566);
inline constexpr std::array<Rect,9> kEquipment{{
    project_rect(-1879,269,71,81),   // Rust_layer object 5, UID 3110 helmet
    project_rect(-2100,385,56,56),   // object 9, UID 3112 outerwear
    project_rect(-2100,257,56,56),   // object 12, UID 3109 vest
    project_rect(-2100,514,56,56),   // object 13, UID 3104 pants
    project_rect(-1884,529,82,100),  // object 19, UID 3105 melee
    project_rect(-2096,648,56,56),   // object 4, UID 3111 backpack
    project_rect(-1635,273,64,64),   // 3DS adapter: t1150 shares the pistol's source anchor
    project_rect(-1747,376,79,242),  // object 1, UID 3106 firearm, rotated -pi/2
    project_rect(-1744,273,66,46)    // object 24, UID 1048 pistol
}};
// Original GUI layer card objects 496, 502, 503 and 504 (UIDs 8809,
// 8822, 8823, 8824). These surround the matching Rust_layer slots.
inline constexpr std::array<Rect,4> kClothingCards{{
    project_rect(-2099,256,182,124), // vest
    project_rect(-2099,388,182,124), // outerwear
    project_rect(-2099,516,182,124), // pants
    project_rect(-2097,646,432,124)  // backpack
}};
// The root GUI_layout Rust_layer holds one spare t6 cell beyond the base
// bag: UID 4663 at source (-1724,706), the seventh cell of the bag row
// inside card 504 (-2097,646,432,124). The source base capacity is 15 and
// the visible grid is 9 cells plus 6 in that row, so the seventh cell is
// not a base slot. Backpack and satchel extra slots arrive through the bag
// page model. Recorded for reference; never drawn or hit-tested.
inline constexpr Rect kSourceExtraBagCell=project_rect(-1724,706,60,60);
inline constexpr int kPageSize=15;
inline constexpr int kSlotSize=project_length(60);
// Original GUI_drag ammo readout: Sprite624 (UID 730 and 951) is the one-pixel
// original bar that the source stretches to 128x35 and 122x35, with the two
// count lines drawn 17 px below its top edge. The native readout keeps its
// 3DS height but uses the original bar art and the source text inset.
inline constexpr std::uint16_t kAmmoReadoutObject=624;
inline constexpr int kAmmoReadoutSourceHeight=35;
inline constexpr int kAmmoReadoutTextInset=17;
constexpr float ammo_readout_text_inset(float height) noexcept {
    return height*static_cast<float>(kAmmoReadoutTextInset)/
        static_cast<float>(kAmmoReadoutSourceHeight);
}
// Source object 6 slots in Rust_layer. Native save indices are kept
// unchanged: outerwear 0..2, pants 3..5, vest 6..8, carry 9..14.
// Extended storage still uses the same physical targets on a bag page.
inline constexpr std::array<Rect,kPageSize> kInventoryCells{{
    project_rect(-2099,445,60,60), // UID 4660
    project_rect(-2038,445,60,60), // UID 4661
    project_rect(-1976,445,60,60), // UID 4664
    project_rect(-2102,574,60,60), // UID 3107
    project_rect(-2038,574,60,60), // UID 3113
    project_rect(-1976,574,60,60), // UID 3108
    project_rect(-2099,316,60,60), // UID 3126
    project_rect(-2037,316,60,60), // UID 4659
    project_rect(-1975,316,60,60), // UID 4665
    project_rect(-2098,706,60,60), // UID 3114
    project_rect(-2034,706,60,60), // UID 3116
    project_rect(-1972,706,60,60), // UID 3118
    project_rect(-1910,706,60,60), // UID 3115
    project_rect(-1848,706,60,60), // UID 3117
    project_rect(-1786,706,60,60)  // UID 3119
}};
// t537 pickpile panel, UID 1884 (108x33 image, 216x66 instance): the
// projected row is 83x28 at (11,9) inside the source bag panel.
inline constexpr Rect kNearby=project_rect(-2322,258,216,66);
// Original portrait block t739 (78x106 at source 0,0) at the uniform
// 1024x768 -> 320x240 scale 0.3125 is 24.375x33.125. The full-bleed
// 320x240 bag panel moves source panel content up into this block, so
// the live pickpile list starts below it instead of covering the face.
inline constexpr Rect kPortrait{0,0,25,34};
// Original HUD buttons 497 (bag), 288 (guide/notebook), 602 (skin face ->
// perks) and 512 (interact, shown only next to a deployed tent/stash).
// They sit in the unused lower-right background border, over no source slot.
inline constexpr Rect kNavBag{240,220,18,18};
inline constexpr Rect kNavGuide{259,226,20,13};
// t602 is 29x32; 20x22 keeps the source aspect instead of squashing it.
inline constexpr Rect kNavPerks{279,216,20,22};
inline constexpr Rect kNavStorage{299,220,18,18};
inline constexpr Rect kNavPrevious{2,218,18,18};
inline constexpr Rect kNavNext{22,218,18,18};
// Compass HUD icon touch stand-in. The original top-screen HUD icon opens
// the "Remove compass" submenu when tapped; the 3DS touchscreen is the
// bottom screen, so the compass button sits beside the other HUD buttons.
inline constexpr Rect kNavCompass{220,220,18,18};
// Decoded submenu row label; simple labeled rectangle when source art is absent.
inline constexpr Rect kCompassRemovePopup{211,196,105,20};
// Original Info_popup t914 (400x500) centered on the 320x240 display.
// Title at 0.175, icon at 0.40 and description at 0.60 from source imagepoints.
inline constexpr Rect kInfoPopup{80,20,160,200};
// Original Perks and stats menu: t660 bg_rust 800x400 at device mid and
// the 16 t551 icons at source imagepoint positions (90px, 95px pitch).
inline constexpr Rect kPerkPanel{35,58,250,125};
inline constexpr Rect kPerkBuy{248,139,30,37};
inline constexpr std::array<Rect,16> kPerkCells{{
    {101,106,28,28}, // frame 0
    {131,106,28,28}, // frame 1
    {72,76,28,28},   // frame 2
    {101,76,28,28},  // frame 3
    {131,76,28,28},  // frame 4
    {161,76,28,28},  // frame 5
    {190,106,28,28}, // frame 6
    {250,76,28,28},  // frame 7
    {42,106,28,28},  // frame 8
    {72,106,28,28},  // frame 9
    {161,106,28,28}, // frame 10
    {250,106,28,28}, // frame 11
    {220,76,28,28},  // frame 12
    {42,76,28,28},   // frame 13
    {190,76,28,28},  // frame 14
    {220,106,28,28}  // frame 15
}};
constexpr int perk_at(int x,int y) noexcept {
    for(std::size_t i=0;i<kPerkCells.size();++i)
        if(kPerkCells[i].contains(x,y))return static_cast<int>(i);
    return -1;
}
inline constexpr std::array<Rect,4> kEmptyCovers{{
    project_rect(-2051,270,82,88), // t628 vest UID 734
    project_rect(-2061,400,100,96), // outerwear UID 736
    project_rect(-2065,526,94,98), // pants UID 739
    project_rect(-1927,662,98,98) // backpack UID 740
}};

constexpr int equipment_at(int x,int y) noexcept {
    for(std::size_t i=0;i<kEquipment.size();++i)
        if(kEquipment[i].contains(x,y))return static_cast<int>(i);
    return -1;
}
constexpr Rect inventory_cell(int local, std::size_t page = 0) noexcept {
    (void)page;
    if (local < 0 || local >= kPageSize) return {};
    return kInventoryCells[static_cast<std::size_t>(local)];
}
constexpr int inventory_at(int x,int y,std::size_t page) noexcept {
    for(int local=0;local<kPageSize;++local)
        if(inventory_cell(local,page).contains(x,y))
            return static_cast<int>(page*kPageSize)+local;
    return -1;
}
// Source submenu t648 is the dark title bar and t292 the parchment action
// rows. Keep each row large enough for a 3DS stylus tap.

// touch rows within the inventory pane, leaving the nearby list accessible.
inline constexpr int kItemPopupRowHeight=20;
constexpr Rect item_popup(Rect anchor,int rows) noexcept {
    constexpr int width=126;
    const int height=(rows+1)*kItemPopupRowHeight;
    int x=anchor.x+anchor.w/2;
    if(x+width>320)x=320-width;
    if(x<94)x=94;
    int y=anchor.y-kItemPopupRowHeight;
    if(y+height>230)y=230-height;
    if(y<0)y=0;
    return {x,y,width,height};
}
constexpr Rect item_popup_row(Rect popup,int row) noexcept {
    return {popup.x,popup.y+row*kItemPopupRowHeight,popup.w,kItemPopupRowHeight};
}
// The actual source free hand slot, Rust_layer t6 UID 152.
inline constexpr Rect kHandCell=project_rect(-1873,420,60,60);
inline constexpr int kVisibleBagSlots=6;
// Source t628 equipped-card frames 7/8/9, projected into their source
// background compartments. Keep icon and status inside the parchment.
constexpr Rect special_gear_cover(std::size_t gear) noexcept {
    return gear==0?project_rect(-1917,256,136,124):
           gear==4?project_rect(-1917,516,136,124):
           gear==7?project_rect(-1781,376,114,264):
                   project_rect(-1781,256,114,120);
}
inline constexpr int kLiveNearbyRows=5;
// Source t537 rows (83x28) with a 1px gap, placed below kPortrait.
inline constexpr int kLiveNearbyTop=36;
inline constexpr int kLiveNearbyRowStep=kNearby.h+1;
constexpr Rect live_nearby_row(int row) noexcept {
    return {kNearby.x,kLiveNearbyTop+row*kLiveNearbyRowStep,
            kNearby.w,kNearby.h};
}
inline constexpr Rect kLiveNearbyPrevious{11,183,40,14};
inline constexpr Rect kLiveNearbyNext{54,183,40,14};
// Drag an inventory stack left of the item grid and release it to drop the
// stack at the survivor's feet. Navigation buttons stay outside the zone.
constexpr bool inventory_drop_zone(int x,int y) noexcept {
    return x>=0 && x<kInventoryCells[0].x && y>=0 && y<226 &&
           !kNavPrevious.contains(x,y) &&
           !kNavNext.contains(x,y) &&
           !kLiveNearbyPrevious.contains(x,y) &&
           !kLiveNearbyNext.contains(x,y);
}
inline constexpr int kNearbyRows=6;
inline constexpr Rect kNearbyPrevious{12,209,80,22};
inline constexpr Rect kNearbyClose{120,209,80,22};
inline constexpr Rect kNearbyNext{228,209,80,22};
constexpr Rect nearby_row(int index) noexcept {
    return {12,34+index*27,296,25};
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
