#include "minidayz/item_description.hpp"
#include "minidayz/generated/item_catalog.hpp"
#include <cassert>
#include <cstdint>
#include <cstring>
using namespace minidayz::items;
int main() {
    assert(kSourceItemDescriptionCount == 528);
    assert(kItemsWithoutSourceDescription == 20);
    for (std::size_t i = 0; i < kSourceItemDescriptionCount; ++i) {
        const auto& row = kSourceItemDescriptions[i];
        assert(row.description);
        // Raw localization text IDs are not item IDs: do not infer a mapping.
        if (i != 0)
            assert(kSourceItemDescriptions[i-1].item_id < row.item_id);
    }
    assert(kVerifiedItemDescriptionCount > 100);
    for (std::size_t i = 0; i < kVerifiedItemDescriptionCount; ++i) {
        const auto& row = kVerifiedItemDescriptions[i];
        assert(row.description);
        assert(source_item_description(row.item_id) == row.description);
        if (i > 0) assert(kVerifiedItemDescriptions[i-1].item_id < row.item_id);
        bool matching_raw = false;
        for (std::size_t j = 0; j < kSourceItemDescriptionCount; ++j) {
            if (kSourceItemDescriptions[j].item_id == row.source_text_id) {
                assert(kSourceItemDescriptions[j].description ==
                       row.description || std::strcmp(
                           kSourceItemDescriptions[j].description,
                           row.description) == 0);
                matching_raw = true;
                break;
            }
        }
        assert(matching_raw);
    }
    // These exact mismatches exist in the original root XML. Previously
    // treating the description ID as item ID showed NPC dialogue for a bow
    // and a gas-mask description for the Improvised Sling Bag.
    const char* bow = source_item_description(163);
    const char* bag = source_item_description(454);
    const char* tent = source_item_description(456);
    assert(bow && std::strstr(bow, "functional bow"));
    assert(bag && std::strstr(bag, "burlap bag"));
    assert(tent && std::strstr(tent, "civilian camping tent"));
    const char* scope=source_item_description(124);
    assert(scope && std::strstr(scope,"red laser beam"));
    const char* fried_eggs=source_item_description(724);
    assert(fried_eggs && std::strstr(fried_eggs,"fried egg"));
    for (std::uint16_t id=761;id<=776;++id) {
        const char* box=source_item_description(id);
        assert(box && std::strstr(box,"10 times"));
    }
    assert(kVerifiedItemDescriptionCount==401);
    for (const auto& item : kItemDefinitions) {
        if (item.name[0] && item.id!=66 && item.id!=67)
            assert(source_item_description(item.id));
    }
    assert(std::strstr(source_item_description(42),"field dressing"));
    assert(std::strstr(source_item_description(191),"Colt 4-way"));
    // Unity 3.0.2 new accessory descriptions from l_eng_new.xml.
    assert(std::strstr(source_item_description(1398),"looting corpses"));
    assert(std::strstr(source_item_description(1398),"Heat +3"));
    assert(std::strstr(source_item_description(1400),"Movement speed +15%"));
    assert(std::strstr(source_item_description(1401),"Ignores swamp slowdown"));
    assert(std::strstr(source_item_description(1411),"looting corpses"));
    assert(std::strstr(source_item_description(1412),"Movement speed +5%"));
    assert(std::strstr(source_item_description(1413),"Melee block chance +5%"));
    assert(std::strstr(source_item_description(1414),"Movement speed +10%"));
    assert(std::strstr(source_item_description(1415),"Heat +1"));
    assert(std::strstr(source_item_description(1416),"Melee crit chance +5%"));
    assert(std::strcmp(source_item_description(1402), "Food +15\nWater +20\n") == 0);
    assert(std::strcmp(source_item_description(1403), "Food +25\nWater +10\n") == 0);
    assert(std::strcmp(source_item_description(1404),
        "Food +0 to 40\nWater +0 to 20\nHealth -0 to 20\n") == 0);
    assert(std::strcmp(source_item_description(1405), "Food +15\nWater +10\n") == 0);
    assert(source_item_description(1399) == nullptr);
    assert(unity_302_item(1399) == nullptr);
    // Unity 3.0.2 bulk item additions: all 532 rows have names/descriptions;
    // title-grouped descriptions keep the right body text.
    assert(kUnity302ItemAdditionCount == 532);
    for (std::size_t i = 0; i < kUnity302ItemAdditionCount; ++i) {
        const auto& row = kUnity302ItemAdditions[i];
        assert(row.item_id != 1399);
        assert(row.name && row.name[0]);
        assert(row.description && row.description[0]);
        assert(source_item_description(row.item_id) == row.description);
        if (i > 0) assert(kUnity302ItemAdditions[i - 1].item_id < row.item_id);
    }
    assert(std::strstr(source_item_description(217), "Green Barrel"));
    assert(std::strstr(source_item_description(247), "SCAR-17"));
    assert(!std::strstr(source_item_description(247), "M92"));
    assert(std::strstr(source_item_description(789), "NVG P45"));
    assert(std::strstr(source_item_description(791), "Assault Helmet P45"));
    assert(std::strstr(source_item_description(1001), "Corroded fastening bolts"));
    assert(std::strstr(source_item_description(1417), "DryBag Backpack"));
    assert(std::strstr(source_item_description(1417), "Slots: +16 (2 pages)"));
    assert(std::strstr(source_item_description(1433), "olive-drab steel crate"));
    for (std::uint16_t id = 0; id <= 900; ++id) {
        const char* desc = source_item_description(id);
        if (desc) assert(std::strlen(desc) < 4096);
    }
    return 0;
}
