#include "minidayz/generated/menu_source_catalog.hpp"
#include <cassert>
#include <cstring>
int main(){
    using namespace minidayz::menu;
    static_assert(kSourceAchievementCount==34);
    static_assert(kSourceUnlockCount==12);
    for(std::size_t i=0;i<kSourceAchievementCount;++i){
        assert(kSourceAchievements[i].localization_id==101+i);
        assert(kSourceAchievements[i].name[0]!=0);
        assert(kSourceAchievements[i].description[0]!=0);
    }
    for(std::size_t i=0;i<kSourceUnlockCount;++i){
        assert(kSourceUnlocks[i].localization_id==
               (i<9?71+i:140+i-9));
        assert(kSourceUnlocks[i].name[0]!=0);
        assert(std::strstr(kSourceUnlocks[i].description,"Unlock Requirement")!=nullptr);
    }
    assert(kSourceAchievements[33].localization_id==134);
    assert(std::strcmp(kSourceAchievements[33].name,"You Shall Die")==0);
    assert(std::strstr(kSourceAchievements[33].description,
                       "Yamato's Judgement")!=nullptr);
    static_assert(kSourceWeaponUnlockCount==7);
    constexpr unsigned expected[]={392,393,394,416,418,420,1463};
    for(std::size_t i=0;i<kSourceWeaponUnlockCount;++i){
        assert(kSourceWeaponUnlocks[i].localization_id==expected[i]);
        assert(kSourceWeaponUnlocks[i].name[0]!=0);
        assert(std::strstr(kSourceWeaponUnlocks[i].description,
                           "Unlock Requirement")!=nullptr);
    }
    assert(std::strcmp(kSourceWeaponUnlocks[6].name,"OSV-96")==0);
    assert(std::strstr(kSourceWeaponUnlocks[6].description,
                       "Kill The Tank 20 times with bolt-action rifles")!=nullptr);
    assert(std::strstr(kSourceWeaponUnlocks[6].description,
                       "Legendary")!=nullptr);
    assert(std::strcmp(kSourceUnityVersionLabel,"MDZ+ v3.0.2")==0);
    assert(std::strstr(kSourceUnityCredits,"Expansion Edition")!=nullptr);
    assert(std::strstr(kSourceUnityCredits,"Bohemia Interactive")!=nullptr);
    assert(std::strstr(kSourceNewGamePerksHint,"difficulty")!=nullptr);
}
