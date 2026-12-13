#pragma once
#include <cstdint>
namespace minidayz::world_source {
// Exact root Game_events/create_map_element source category6; nested
// Mapgen508.var3=0, Body.SpawnAnotherObject(241) at Imagepoint1.
struct SourceCarWreckTrunk {
 std::uint8_t variant;std::uint16_t body_object;
 std::uint32_t frame;std::uint8_t image_point;const char* layer;
 std::uint64_t source_uid;float width,height,origin_x,origin_y;};
inline constexpr SourceCarWreckTrunk kSourceCarWreckTrunks[]={
 {1,213,0,1,"Sunset_Dawn",3348910809665438ULL,32.0f,32.0f,0.1875f,0.625f},
 {2,487,3,1,"Sunset_Dawn",5140779557439715ULL,34.0f,22.0f,0.5f,0.5f},
 {3,212,0,1,"Sunset_Dawn",1216270497859133ULL,32.0f,32.0f,0.1875f,0.625f},
 {4,483,3,1,"Sunset_Dawn",6378028321766005ULL,34.0f,22.0f,0.5f,0.5f},
 {5,214,0,1,"Sunset_Dawn",5393741490695409ULL,32.0f,32.0f,0.1875f,0.625f},
 {6,485,3,1,"Sunset_Dawn",9385242477249503ULL,34.0f,22.0f,0.5f,0.5f},
 {7,486,3,1,"Sunset_Dawn",3047595998914107ULL,34.0f,22.0f,0.5f,0.5f},
 {8,238,1,1,"Sunset_Dawn",4445610835323746ULL,35.0f,59.0f,0.314285725f,0.491525412f},
 {9,239,1,1,"Sunset_Dawn",1550501473755413ULL,35.0f,59.0f,0.314285725f,0.491525412f},
 {10,237,1,1,"Sunset_Dawn",5909133751104428ULL,35.0f,59.0f,0.314285725f,0.491525412f},
 {11,190,2,1,"Sunset_Dawn",896717355315397ULL,26.0f,29.0f,0.115384616f,0.620689631f},
 {12,484,4,1,"Sunset_Dawn",2704613852645839ULL,34.0f,22.0f,0.5f,0.5f},
 {15,859,5,1,"Sunset_Dawn",583599941202754ULL,23.0f,34.0f,0.913043499f,0.0588235296f},
 {16,860,5,1,"Sunset_Dawn",731886513583990ULL,23.0f,34.0f,0.913043499f,0.0588235296f},
 {17,861,5,1,"Sunset_Dawn",160867799518627ULL,23.0f,34.0f,0.913043499f,0.0588235296f},
};
} // namespace minidayz::world_source
