#pragma once

#include <cstdint>
#include "minidayz/generated/unity_302_weapon_catalog.hpp"

namespace minidayz::items {

// Firing-event WAV names for every original firearm catalog item.
// Filenames are lowercase to match the packaged romfs:/wav files.
// 230/234 (Milkor MGL / M79) and 243 (Flamethrower) use their own
// gl_shot / flamethrower paths and return nullptr here.
constexpr const char* source_firearm_sound_name(
        std::uint16_t item,bool quick,std::uint32_t draw,
        std::uint8_t silencer=0) noexcept {
    (void)quick;
    // Quick-pistol alias IDs 730-746 resolve to the same source items.
    switch(item) {
    case 730: item=151; break;
    case 731: item=152; break;
    case 732: item=153; break;
    case 733: item=165; break;
    case 734: item=170; break;
    case 735: item=171; break;
    case 736: item=172; break;
    case 737: item=176; break;
    case 738: item=180; break;
    case 739: item=181; break;
    case 740: item=182; break;
    case 741: item=189; break;
    case 742: item=234; break;
    case 743: item=235; break;
    case 744: item=236; break;
    case 745: item=179; break;
    case 746: item=239; break;
    default: break;
    }
    switch(item) {
    case 151: { constexpr const char* s[]={"fnx_1","fnx_2"}; return s[draw&1u]; }
    case 152: case 176: { constexpr const char* s[]={"colt_1","colt_2"}; return s[draw&1u]; }
    case 153: return "magnum_single_1";
    case 154: case 171: { constexpr const char* s[]={"izh_1","izh_2"}; return s[draw&1u]; }
    case 155: { constexpr const char* s[]={"remington_1","remington_2"}; return s[draw&1u]; }
    case 156: case 172: case 195: case 231: case 235: case 236:
    case 244: case 785: { constexpr const char* s[]={"mosin_1","mosin_2","mosin_3"}; return s[draw%3u]; }
    case 157: { constexpr const char* s[]={"sks_close_0","sks_close_1"}; return s[draw&1u]; }
    case 158: case 193: { constexpr const char* s[]={"m4_single_2","m4_single_1"}; return s[draw&1u]; }
    case 159: case 194: return "akm_5";
    case 160: { constexpr const char* s[]={"ak74_1","ak74_2","ak74_3"}; return s[draw%3u]; }
    case 161: case 238: return "ak74_3";
    case 162: return "l85";
    case 163: case 164: return "bow_1";
    case 165: { constexpr const char* s[]={"amph_1","amph_2"}; return s[draw&1u]; }
    case 166: return "sporter_22";
    case 167: case 180: return "repeater";
    case 168: { constexpr const char* s[]={"svd_single_0","svd_single_1"}; return s[draw&1u]; }
    case 169: { constexpr const char* s[]={"mp5k_single_0","mp5k_single_1"}; return s[draw&1u]; }
    case 170: { constexpr const char* s[]={"glock19_single_1","glock19_single_2"}; return s[draw&1u]; }
    case 173: { constexpr const char* s[]={"ump45_single_1","ump45_single_2"}; return s[draw&1u]; }
    case 174: case 197: return "akm_3";
    case 175: { constexpr const char* s[]={"fn_fal_single_1","fn_fal_single_2"}; return s[draw&1u]; }
    case 177: case 199: { constexpr const char* s[]={"steyraug_shot_0","steyraug_shot_1"}; return s[draw&1u]; }
    case 178: case 196: return "saiga12";
    case 179: case 239: { constexpr const char* s[]={"mac10_1","mac10_2"}; return s[draw&1u]; }
    case 181: return "pm_shot";
    case 182: { constexpr const char* s[]={"pb_shot_1","pb_shot_2"}; return s[draw&1u]; }
    case 183: return "bizon_shot_1";
    case 184: { constexpr const char* s[]={"groza_shot_1","groza_shot_2"}; return s[draw&1u]; }
    case 185: case 240: return "vss_shot_3";
    case 186: return "sv98_shot_1";
    case 187: return "madsen_shot";
    case 188: return "an_shot_1";
    case 189: { constexpr const char* s[]={"deagel_1","deagel_2"}; return s[draw&1u]; }
    case 190: return "chigur_shot";
    case 191: case 198: case 232: { constexpr const char* s[]={"m16_shot1","m16_shot2"}; return s[draw&1u]; }
    case 192: { constexpr const char* s[]={"vector_1","vector_2","vector_3"}; return s[draw%3u]; }
    case 233: { constexpr const char* s[]={"m4_single_1","m4_single_2"}; return s[draw&1u]; }
    case 237: return "ak74_1";
    case 241: { constexpr const char* s[]={"m4_single_1","m4_single_2"}; return s[draw&1u]; }
    case 242: return "ovg";
    case 245: return "m134";
    case 246: return "pkm";
    default: return unity_302_firearm_sound_name(item,silencer,draw);
    }
}

} // namespace minidayz::items
