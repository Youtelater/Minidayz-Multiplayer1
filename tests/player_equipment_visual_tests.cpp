#include "minidayz/player_equipment_visual.hpp"
#include <cassert>
#include <cstddef>
#include <utility>

int main(){
    using namespace minidayz::stage1;
    for(std::size_t index=0;index<kOriginalWearableVisualCount;++index){
        const auto& row=kOriginalWearableVisuals[index];
        assert(row.item>0 && row.object>0);
        if(index>0) assert(row.item>kOriginalWearableVisuals[index-1].item);
        assert(original_equipment_visual(row.item)==&row);
        const auto clothing=original_equipment_pose(&row,false,false);
        const auto movement=original_equipment_pose(&row,true,false);
        const auto weapon=original_equipment_pose(&row,false,true);
        // Source extraction records an entire four-direction family for
        // each advertised pose, never a single incomplete direction.
        if(row.animations & 1u)assert(clothing);
        if(row.animations & 2u)assert(movement);
        if(row.animations & ~3u)assert(weapon);
    }
    // The worn overlay is independent of the GUI frame/state index.
    for(const auto& pair : {std::pair<unsigned,unsigned>{250,61},{256,72},
                          {353,66},{356,49},{357,63}}){
        const auto* visual=original_equipment_visual(pair.first);
        assert(visual && visual->object==pair.second);
    }
    assert(original_equipment_visual(65535u)==nullptr);
    assert(original_equipment_pose(nullptr,false,false)==nullptr);
}
