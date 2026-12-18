#include "minidayz/inventory_touch_layout.hpp"
#include <cassert>

int main(){
    using namespace minidayz::items::ui;
    static_assert(kPageSize==15);
    static_assert(kEquipment.size()==9);
    static_assert(kSlotSize==23);
    static_assert(kInventoryPanel.x==0 && kInventoryPanel.y==0 &&
                  kInventoryPanel.w==320 && kInventoryPanel.h==240);
    auto overlaps=[](Rect a,Rect b){
        return a.x<b.x+b.w && b.x<a.x+a.w &&
               a.y<b.y+b.h && b.y<a.y+a.h;
    };
    for(int i=0;i<static_cast<int>(kEquipment.size());++i){
        const auto r=kEquipment[static_cast<std::size_t>(i)];
        assert(kInventoryPanel.contains(r.x,r.y));
        assert(kInventoryPanel.contains(r.x+r.w-1,r.y+r.h-1));
        assert(equipment_at(r.x+r.w/2,r.y+r.h/2)==i);
        for(int j=i+1;j<static_cast<int>(kEquipment.size());++j)
            assert(!overlaps(r,kEquipment[static_cast<std::size_t>(j)]));
        for(auto cell:kInventoryCells) assert(!overlaps(r,cell));
    }
    for(int page=0;page<3;++page){
        for(int local=0;local<kPageSize;++local){
            const auto cell=inventory_cell(local,page);
            const int cx=cell.x+cell.w/2,cy=cell.y+cell.h/2;
            assert(inventory_at(cx,cy,page)==page*kPageSize+local);
            assert(equipment_at(cx,cy)==-1);
            assert(kInventoryPanel.contains(cell.x,cell.y));
            assert(kInventoryPanel.contains(cell.x+cell.w-1,cell.y+cell.h-1));
            for(int other=local+1;other<kPageSize;++other)
                assert(!overlaps(cell,inventory_cell(other,page)));
        }
    }
    // Original order: vest above coat, coat above pants, backpack below.
    assert(kEquipment[2].y<kEquipment[1].y);
    assert(kEquipment[1].y<kEquipment[3].y);
    assert(kEquipment[3].y<kEquipment[5].y);
    assert(kEquipment[7].h>kEquipment[7].w*2);
    assert(inventory_cell(6).y<inventory_cell(0).y);
    assert(inventory_cell(0).y<inventory_cell(3).y);
    assert(inventory_cell(3).y<inventory_cell(9).y);
    assert(inventory_at(0,0,0)==-1);
    assert(inventory_at(300,238,0)==-1);
    for(auto b:{kNavBag,kNavGuide,kNavPerks,kNavStorage,
                kNavPrevious,kNavNext}){
        assert(kInventoryPanel.contains(b.x,b.y));
        assert(kInventoryPanel.contains(b.x+b.w-1,b.y+b.h-1));
        for(auto cell:kInventoryCells) assert(!overlaps(b,cell));
        for(auto gear:kEquipment) assert(!overlaps(b,gear));
    }
    assert(kPerkPanel.contains(kPerkBuy.x,kPerkBuy.y));
    assert(kPerkPanel.contains(kPerkBuy.x+kPerkBuy.w-1,kPerkBuy.y+kPerkBuy.h-1));
    for(std::size_t i=0;i<kPerkCells.size();++i){
        const auto cell=kPerkCells[i];
        assert(kPerkPanel.contains(cell.x,cell.y));
        assert(kPerkPanel.contains(cell.x+cell.w-1,cell.y+cell.h-1));
        assert(perk_at(cell.x+cell.w/2,cell.y+cell.h/2)==static_cast<int>(i));
        assert(!overlaps(cell,kPerkBuy));
        for(std::size_t j=i+1;j<kPerkCells.size();++j)
            assert(!overlaps(cell,kPerkCells[j]));
    }
    for(auto cell:kPerkCells){
        for(auto b:{kNavBag,kNavGuide,kNavPerks,kNavStorage})
            assert(!overlaps(cell,b));
    }
    assert(kInventoryPanel.contains(kInfoPopup.x,kInfoPopup.y));
    assert(kInventoryPanel.contains(kInfoPopup.x+kInfoPopup.w-1,
                                   kInfoPopup.y+kInfoPopup.h-1));
    // Dragging a stack left of the grid drops it. Buttons in that pane
    // are excluded, and every grid/gear cell is outside the zone.
    assert(inventory_drop_zone(20,120));
    assert(inventory_drop_zone(kInventoryCells[0].x-1,10));
    assert(!inventory_drop_zone(kInventoryCells[0].x,120));
    assert(!inventory_drop_zone(kLiveNearbyPrevious.x+2,kLiveNearbyPrevious.y+2));
    assert(!inventory_drop_zone(kLiveNearbyNext.x+2,kLiveNearbyNext.y+2));
    assert(!inventory_drop_zone(-1,120));
    assert(!inventory_drop_zone(20,240));
    for(auto cell:kInventoryCells)
        assert(!inventory_drop_zone(cell.x+cell.w/2,cell.y+cell.h/2));
    for(auto gear:kEquipment)
        assert(!inventory_drop_zone(gear.x+gear.w/2,gear.y+gear.h/2));
    assert(!inventory_drop_zone(kNavPrevious.x+2,kNavPrevious.y+2));
    assert(!inventory_drop_zone(kNavNext.x+2,kNavNext.y+2));
    assert(!overlaps(kNavBag,kEquipment[5]));
    assert(!overlaps(kNavPerks,kEquipment[8]));
    assert(!overlaps(kNavStorage,kEquipment[8]));
    // HUD buttons keep the source t602 aspect and never touch.
    assert(kNavBag.x+kNavBag.w<=kNavGuide.x);
    assert(kNavGuide.x+kNavGuide.w<=kNavPerks.x);
    assert(kNavPerks.x+kNavPerks.w<=kNavStorage.x);
    assert(kNavPerks.w*32<=kNavPerks.h*29+3 &&
           kNavPerks.w*32>=kNavPerks.h*29-3);
    assert(live_nearby_row(kLiveNearbyRows-1).y+kNearby.h<kNavPerks.y);
    for (int row=0;row<kNearbyRows;++row) {
        const auto target=nearby_row(row);
        assert(target.contains(20,target.y+12));
        assert(!nearby_row(row+1).contains(20,target.y+12));
        assert(!kNearbyClose.contains(160,target.y+12));
    }
    // Live inventory hand slot and nearby rows are independent of bag slots.
    assert(kInventoryPanel.contains(kHandCell.x,kHandCell.y));
    assert(kInventoryPanel.contains(kHandCell.x+kHandCell.w-1,kHandCell.y+kHandCell.h-1));
    for(auto gear:kEquipment)assert(!overlaps(kHandCell,gear));
    for(auto cell:kInventoryCells)assert(!overlaps(kHandCell,cell));
    assert(kLiveNearbyTop>kPortrait.y+kPortrait.h-1);
    assert(kLiveNearbyRowStep>kNearby.h);
    for(int row=0;row<kLiveNearbyRows;++row){
        const auto rect=live_nearby_row(row);
        assert(kInventoryPanel.contains(rect.x,rect.y));
        assert(kInventoryPanel.contains(rect.x+rect.w-1,rect.y+rect.h-1));
        assert(rect.h==kNearby.h);
        assert(!overlaps(rect,kPortrait));
        for(auto gear:kEquipment)assert(!overlaps(rect,gear));
        for(auto cell:kInventoryCells)assert(!overlaps(rect,cell));
        assert(!overlaps(rect,kHandCell));
        assert(!overlaps(rect,kLiveNearbyPrevious));
        assert(!overlaps(rect,kLiveNearbyNext));
        if(row+1<kLiveNearbyRows)assert(!overlaps(rect,live_nearby_row(row+1)));
    }
    // Dual-column tent/stash uses 28x37 source-icon cells in a 30x40 grid;
    // taps in gutters or outside the visible storage pane must do nothing.
    for(int side=0;side<2;++side){
        for(int row=0;row<3;++row){
            for(int col=0;col<5;++col){
                const int left=(side==0?8:166)+col*30;
                const int top=99+row*40;
                const auto hit=storage_at(left+14,top+16);
                assert(hit.valid);
                assert(hit.carried==(side==0));
                assert(hit.local==row*5+col);
                assert(!storage_at(left+29,top+16).valid);
                assert(!storage_at(left+14,top+38).valid);
            }
        }
    }
    assert(!storage_at(0,110).valid);
    assert(!storage_at(159,110).valid);
    assert(!storage_at(164,110).valid);
    assert(!storage_at(316,110).valid);
    assert(!storage_at(8,98).valid);
    assert(!storage_at(8,219).valid);
    // Original GUI_drag ammo readout is Sprite624; its source bar is 35 px
    // tall and the count lines start 17 px below the top edge.
    static_assert(kAmmoReadoutObject==624);
    static_assert(kAmmoReadoutTextInset<kAmmoReadoutSourceHeight);
    assert(ammo_readout_text_inset(35.0f)==17.0f);
    assert(ammo_readout_text_inset(22.0f)>9.0f &&
           ammo_readout_text_inset(22.0f)<11.0f);
    // Every native bag cell is the exact projected original t6 instance.
    // The coordinates below are the decoded source values, spelled out here
    // so an edit to either side fails instead of drifting silently.
    struct SourceCell { int x, y; };
    constexpr SourceCell source_cells[]{
        {-2099,445},{-2038,445},{-1976,445},
        {-2102,574},{-2038,574},{-1976,574},
        {-2099,316},{-2037,316},{-1975,316},
        {-2098,706},{-2034,706},{-1972,706},
        {-1910,706},{-1848,706},{-1786,706}};
    static_assert(sizeof(source_cells)/sizeof(source_cells[0])==kInventoryCells.size());
    for(std::size_t i=0;i<kInventoryCells.size();++i){
        const auto want=project_rect(source_cells[i].x,source_cells[i].y,60,60);
        assert(kInventoryCells[i].x==want.x);
        assert(kInventoryCells[i].y==want.y);
        assert(kInventoryCells[i].w==want.w);
        assert(kInventoryCells[i].h==want.h);
    }
    // The 16th source cell (UID 4663) sits right of the last bag cell in the
    // backpack row. It is recorded only; the fixed 15-slot model ignores it.
    assert(kSourceExtraBagCell.y==kInventoryCells[14].y);
    assert(kSourceExtraBagCell.x>kInventoryCells[14].x);
    assert(inventory_at(kSourceExtraBagCell.x+2,kSourceExtraBagCell.y+2,0)==-1);
    for(auto cell:kInventoryCells)assert(!overlaps(cell,kSourceExtraBagCell));
    for(auto anchor:kInventoryCells)for(int rows=0;rows<=5;++rows){
        const auto popup=item_popup(anchor,rows);
        assert(popup.x>=94 && popup.x+popup.w<=320);
        assert(popup.y>=0 && popup.y+popup.h<=230);
        for(int row=0;row<=rows;++row){
            const auto hit=item_popup_row(popup,row);
            assert(popup.contains(hit.x,hit.y));
            assert(popup.contains(hit.x+hit.w-1,hit.y+hit.h-1));
            if(row<rows)assert(!hit.contains(hit.x,hit.y+hit.h));
        }
    }
}
