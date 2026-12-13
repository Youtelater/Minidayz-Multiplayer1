#pragma once
#include <cstdint>
#include <cstddef>
namespace minidayz::world_source {
// Generated from root data.deobfuscated.js object 349 sprite frame imagepoint 'in'.
// Never guess this point: it changes with door animation and open/closed frame.
struct SourceDoorPoint {
 std::uint16_t animation; std::uint32_t frame;
 float width,height,origin_x,origin_y,in_x,in_y;
 float solid_anchor_x{},solid_anchor_y{};
 bool metal; };
inline constexpr SourceDoorPoint kSourceDoorPoints[]={
 {0,0,22.0f,33.0f,0.0454545468f,0.0303030312f,0.5f,0.24242425f,0.5f,0.666666687f,false}, // white
 {0,1,22.0f,51.0f,0.0909090936f,0.0196078438f,0.5f,0.156862751f,0.5f,0.686274529f,false}, // white
 {1,0,17.0f,32.0f,0.0588235296f,0.03125f,0.588235319f,0.28125f,0.529411793f,0.625f,true}, // ga_brown
 {1,1,13.0f,46.0f,0.0769230798f,0.0217391308f,0.615384638f,0.195652172f,0.538461566f,0.695652187f,true}, // ga_brown
 {2,0,17.0f,32.0f,0.0588235296f,0.03125f,0.529411793f,0.3125f,0.529411793f,0.625f,true}, // ga_blue
 {2,1,13.0f,46.0f,0.0769230798f,0.0217391308f,0.538461566f,0.217391297f,0.538461566f,0.695652187f,true}, // ga_blue
 {3,0,16.0f,32.0f,0.0625f,0.03125f,0.5f,0.3125f,0.5f,0.6875f,false}, // brown1
 {3,1,16.0f,49.0f,0.125f,0.0204081628f,0.5f,0.20408164f,0.1875f,0.693877578f,false}, // brown1
 {4,0,20.0f,34.0f,0.0500000007f,0.0294117648f,0.5f,0.235294119f,0.5f,0.70588237f,false}, // brown2
 {4,1,20.0f,48.0f,0.100000001f,0.0416666679f,0.5f,0.166666672f,0.150000006f,0.6875f,false}, // brown2
 {5,0,22.0f,35.0f,0.0454545468f,0.0285714287f,0.5f,0.285714298f,0.5f,0.685714304f,false}, // brown3
 {5,1,22.0f,53.0f,0.0454545468f,0.0188679248f,0.5f,0.188679248f,0.13636364f,0.698113203f,false}, // brown3
 {6,0,29.0f,40.0f,0.0344827585f,0.0250000004f,0.517241359f,0.25f,0.517241359f,0.875f,false}, // city
 {6,1,40.0f,55.0f,0.0250000004f,0.0181818176f,0.524999976f,0.181818187f,0.5f,0.690909088f,false}, // city
 {7,0,25.0f,39.0f,0.0399999991f,0.025641026f,0.519999981f,0.256410271f,0.519999981f,0.717948735f,false}, // city2
 {7,1,19.0f,58.0f,0.0526315793f,0.0172413792f,0.526315808f,0.172413796f,0.526315808f,0.689655185f,false}, // city2
 {8,0,29.0f,36.0f,0.0344827585f,0.027777778f,0.517241359f,0.222222224f,0.517241359f,0.666666687f,false}, // city3
 {8,1,43.0f,50.0f,0.0232558139f,0.0199999996f,0.511627913f,0.159999996f,0.511627913f,0.699999988f,false}, // city3
 {9,0,20.0f,35.0f,0.0500000007f,0.0285714287f,0.5f,0.200000003f,0.5f,0.771428585f,false}, // shtab
 {9,1,20.0f,47.0f,0.0500000007f,0.0212765951f,0.5f,0.148936167f,0.150000006f,0.765957475f,false}, // shtab
 {10,0,63.0f,53.0f,0.0158730168f,0.0188679248f,0.507936537f,0.377358496f,0.492063493f,0.773584902f,true}, // firestation
 {10,1,82.0f,82.0f,0.0121951215f,0.0121951215f,0.5f,0.243902445f,0.5f,0.695121944f,true}, // firestation
 {11,0,38.0f,39.0f,0.0263157897f,0.025641026f,0.5f,0.384615391f,0.5f,0.641025662f,false}, // firestation2
 {11,1,38.0f,55.0f,0.0263157897f,0.0181818176f,0.5f,0.272727281f,0.5f,0.618181825f,false}, // firestation2
 {12,0,52.0f,68.0f,0.0f,0.176470593f,0.5f,0.661764681f,0.5f,0.838235319f,false}, // church
 {12,1,68.0f,84.0f,0.0294117648f,0.0833333358f,0.5f,0.476190478f,0.5f,0.833333313f,false}, // church
 {13,0,17.0f,29.0f,0.0f,0.0f,0.529411793f,0.344827592f,0.529411793f,0.655172408f,false}, // red2
 {13,1,21.0f,37.0f,0.142857149f,0.0f,0.523809552f,0.270270258f,0.523809552f,0.810810804f,false}, // red2
 {14,0,18.0f,32.0f,0.0f,0.0f,0.555555582f,0.34375f,0.555555582f,0.65625f,false}, // brick
 {14,1,4.0f,45.0f,0.5f,0.0f,0.5f,0.244444445f,0.5f,0.800000012f,false}, // brick
 {15,0,17.0f,30.0f,0.0f,0.0f,0.529411793f,0.333333343f,0.529411793f,0.666666687f,false}, // barrack
 {15,1,29.0f,49.0f,0.068965517f,0.0f,0.517241359f,0.20408164f,0.517241359f,0.795918345f,false}, // barrack
 {16,0,44.0f,39.0f,0.0f,0.0f,0.522727251f,0.333333343f,0.522727251f,0.666666687f,false}, // bar
 {16,1,44.0f,39.0f,0.0f,0.0f,0.522727251f,0.333333343f,0.522727251f,0.666666687f,false}, // bar
};
inline constexpr std::size_t kSourceDoorPointCount=sizeof(kSourceDoorPoints)/sizeof(kSourceDoorPoints[0]);
inline const SourceDoorPoint* source_door_point(std::uint16_t animation,std::uint32_t frame) noexcept {
 for(const auto& item:kSourceDoorPoints)if(item.animation==animation&&item.frame==frame)return &item;
 return nullptr;
}
} // namespace minidayz::world_source
namespace minidayz::world_source::door_solid348 {
inline constexpr std::uint16_t kObject=348;
inline constexpr std::uint32_t kClosedFrame=15;
inline constexpr float kWidth=22.0f;
inline constexpr float kHeight=6.0f;
inline constexpr float kOriginX=0.5f;
inline constexpr float kOriginY=0.5f;
inline constexpr float kDoorAngleOffsetDegrees=6.0f;
inline constexpr bool kHasExplicitPolygon=false;
inline constexpr float kPolygonXY[]={
 -0.5f,-0.5f,
 0.5f,-0.5f,
 0.5f,0.5f,
 -0.5f,0.5f,
};
inline constexpr std::size_t kPolygonPointCount=sizeof(kPolygonXY)/sizeof(float)/2;
} // namespace door_solid348
