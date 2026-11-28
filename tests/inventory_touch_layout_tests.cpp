#include "minidayz/inventory_touch_layout.hpp"
#include <cassert>

int main(){
    using namespace minidayz::items::ui;
    static_assert(kPageSize==15);
    static_assert(kEquipment.size()==9);
    static_assert(kSlotSize==28);
    // Equipment hitboxes match the cards and leave room for status text.
    for(int i=0;i<static_cast<int>(kEquipment.size());++i){
        const auto& r=kEquipment[static_cast<std::size_t>(i)];
        assert(equipment_at(r.x+r.w/2,r.y+r.h/2)==i);
        assert(kEquipmentPanel.contains(r.x,r.y));
        assert(kEquipmentPanel.contains(r.x+r.w-1,r.y+r.h-1));
        for(int j=i+1;j<static_cast<int>(kEquipment.size());++j){
            const auto& b=kEquipment[static_cast<std::size_t>(j)];
            const bool overlap=r.x<b.x+b.w && b.x<r.x+r.w &&
                               r.y<b.y+b.h && b.y<r.y+r.h;
            assert(!overlap);
        }
    }
    // Each carried-storage cell uses the same square for input and drawing.
    for(int page=0;page<3;++page){
        for(int local=0;local<kPageSize;++local){
            const auto cell=inventory_cell(local,page);
            const int cx=cell.x+cell.w/2;
            const int cy=cell.y+cell.h/2;
            assert(inventory_at(cell.x+cell.w,cy,page)==-1);
            assert(inventory_at(cx,cy,page)==page*kPageSize+local);
            assert(equipment_at(cx,cy)==-1);
            assert(kStoragePanel.contains(cell.x,cell.y));
            assert(kStoragePanel.contains(cell.x+cell.w-1,cell.y+cell.h-1));
            assert(!kActions.contains(cx,cy));
        }
    }
    assert(equipment_at(59,65)==-1); // equipment card gutter
    assert(equipment_at(85,123)==7); // rifle is independent of melee
    assert(equipment_at(33,179)==8); // quick pistol
    assert(inventory_at(303,79,0)==5);
    assert(inventory_at(303,79,1)==-1);
    assert(inventory_at(137,165,0)==9);
    assert(inventory_at(137,165,1)==25);
    assert(inventory_at(248,123,0)==-1); // no carry slots in vest row
    assert(inventory_at(0,0,0)==-1);
    assert(inventory_at(305,222,0)==-1); // unused 16th tile
    assert(inventory_at(300,238,0)==-1);
    assert(kActions.y>=kStoragePanel.y+kStoragePanel.h);
    assert(kActions.y+kActions.h<=kPageNavigation.y);
    assert(action_at(32,209)==0);
    assert(action_at(96,209)==1);
    assert(action_at(160,209)==2);
    assert(action_at(224,209)==3);
    assert(action_at(288,209)==4);
    assert(action_at(160,160)==-1);
    assert(kPageNavigation.contains(12,230));
    assert(!kPageNavigation.contains(30,215));
    for (int row=0;row<kNearbyRows;++row) {
        const auto target=nearby_row(row);
        assert(target.contains(20,target.y+12));
        assert(!nearby_row(row+1).contains(20,target.y+12));
        assert(!kNearbyClose.contains(160,target.y+12));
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
}
