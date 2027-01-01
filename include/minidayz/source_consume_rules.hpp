#pragma once
#include <cstdint>
namespace minidayz::items {
// Extracted from the root Construct Game_events item_activate/item_activate2
// audio actions, PlayerCollision181.var21=1 and first Wait before var21=0.
// All three recordings play at -10 dB. Do not classify by guessed food type.
enum class SourceConsumeSound : std::uint8_t { soft, crunchy, drink, silent, whiskey, vitamins, nuko };
struct SourceConsumeRule {
    std::uint16_t item_id;
    bool secondary;
    SourceConsumeSound sound;
    float seconds;
    std::uint64_t event_uid;
};
inline constexpr SourceConsumeRule kSourceConsumeRules[]{
    {1,false,SourceConsumeSound::soft,2.0f,2423662454581986ULL},
    {2,false,SourceConsumeSound::soft,2.0f,9202542028411181ULL},
    {3,false,SourceConsumeSound::soft,2.0f,6875570626139952ULL},
    {4,false,SourceConsumeSound::crunchy,2.0f,7457466116889936ULL},
    {5,false,SourceConsumeSound::soft,2.0f,8438099836160493ULL},
    {6,false,SourceConsumeSound::soft,2.0f,2102276427313426ULL},
    {7,false,SourceConsumeSound::soft,2.0f,169464650120612ULL},
    {8,false,SourceConsumeSound::drink,2.0f,6190132969761093ULL},
    {9,false,SourceConsumeSound::drink,2.0f,9445752062606524ULL},
    {10,false,SourceConsumeSound::drink,2.0f,5615295536129311ULL},
    {25,false,SourceConsumeSound::whiskey,2.0f,823287800501128ULL},
    {28,false,SourceConsumeSound::silent,6.0f,284692480162693ULL},
    {27,false,SourceConsumeSound::soft,2.0f,668869836644454ULL},
    {29,false,SourceConsumeSound::vitamins,2.0f,2168555140666765ULL},
    {30,false,SourceConsumeSound::drink,2.0f,513278454363525ULL},
    {31,false,SourceConsumeSound::soft,2.0f,664292209374328ULL},
    {32,false,SourceConsumeSound::soft,2.0f,924310929639521ULL},
    {33,false,SourceConsumeSound::soft,2.0f,784806617951451ULL},
    {34,false,SourceConsumeSound::silent,3.0f,183674645158829ULL},
    {708,false,SourceConsumeSound::vitamins,2.0f,113118391751308ULL},
    {60,true,SourceConsumeSound::soft,3.0f,4545757416560946ULL},
    {61,false,SourceConsumeSound::soft,3.0f,6894560624278819ULL},
    {62,false,SourceConsumeSound::nuko,2.0f,184273689853649ULL},
    {63,false,SourceConsumeSound::drink,2.0f,435941792839578ULL},
    {71,true,SourceConsumeSound::soft,3.0f,8590054865603365ULL},
    {72,false,SourceConsumeSound::soft,3.0f,28572429057468ULL},
    {73,false,SourceConsumeSound::soft,2.0f,819211957383240ULL},
    {74,false,SourceConsumeSound::soft,2.0f,202180659420877ULL},
    {85,false,SourceConsumeSound::soft,3.0f,240443286380760ULL},
    {91,true,SourceConsumeSound::soft,3.0f,338487968440071ULL},
    {92,true,SourceConsumeSound::soft,3.0f,750015430803849ULL},
    {93,true,SourceConsumeSound::soft,3.0f,385491576294240ULL},
    {94,true,SourceConsumeSound::soft,3.0f,705361321206431ULL},
    {95,false,SourceConsumeSound::soft,3.0f,752991817793409ULL},
    {96,false,SourceConsumeSound::soft,3.0f,271171644921169ULL},
    {97,false,SourceConsumeSound::soft,1.0f,337447754208487ULL},
    {114,false,SourceConsumeSound::soft,2.0f,773969150320810ULL},
    {121,false,SourceConsumeSound::drink,2.0f,384662171285478ULL},
    {718,false,SourceConsumeSound::soft,1.0f,104959339701032ULL},
    {719,true,SourceConsumeSound::soft,3.0f,685781438356206ULL},
    {720,false,SourceConsumeSound::soft,3.0f,565909940566240ULL},
    {724,false,SourceConsumeSound::soft,2.0f,238711856603528ULL},
    {725,false,SourceConsumeSound::soft,4.0f,479904166108363ULL},
    {726,false,SourceConsumeSound::soft,3.0f,917490604215278ULL},
    {728,false,SourceConsumeSound::soft,2.0f,270299840095838ULL},
    {750,true,SourceConsumeSound::soft,3.0f,892501986510439ULL},
    {751,false,SourceConsumeSound::soft,3.0f,373541556816380ULL},
    {777,false,SourceConsumeSound::soft,2.0f,334030546074319ULL},
    {780,true,SourceConsumeSound::soft,3.0f,233896282709709ULL},
    {781,false,SourceConsumeSound::soft,3.0f,619477226779511ULL},
    {782,true,SourceConsumeSound::soft,3.0f,853483478000684ULL},
    {783,false,SourceConsumeSound::soft,3.0f,178173509683316ULL},
    {821,false,SourceConsumeSound::soft,2.0f,1139218753767709ULL},
    {822,false,SourceConsumeSound::soft,2.0f,5595532917100483ULL},
    {880,false,SourceConsumeSound::soft,2.0f,5453559302393981ULL},
    {881,false,SourceConsumeSound::soft,2.0f,4953349434146964ULL},
    {1402,false,SourceConsumeSound::soft,2.0f,950551353699945ULL},
    {1403,false,SourceConsumeSound::soft,2.0f,468535675962086ULL},
    {1404,false,SourceConsumeSound::soft,2.0f,649484275334448ULL},
    {1405,false,SourceConsumeSound::soft,2.0f,479563244425284ULL},
};
constexpr const SourceConsumeRule* source_consume_rule(std::uint16_t id) noexcept {
    for(const auto& row:kSourceConsumeRules)if(row.item_id==id)return &row;
    return nullptr;
}
constexpr const SourceConsumeRule* source_consume_rule(std::uint16_t id,bool secondary) noexcept {
    const auto* row=source_consume_rule(id);
    return row && row->secondary==secondary?row:nullptr;
}
} // namespace minidayz::items
