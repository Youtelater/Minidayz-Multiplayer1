#include "minidayz/source_combat.hpp"
#include "minidayz/source_combat_sounds.hpp"
#include "minidayz/source_reload.hpp"
#include "minidayz/source_weapon_attachment.hpp"
#include "minidayz/source_face_shield.hpp"

#include <cassert>
#include <cmath>
#include <cstring>

using namespace minidayz::items;

namespace {
bool near(float a, float b) { return std::fabs(a - b) < 0.0005f; }
bool same(const char* a, const char* b) {
    return a && b && std::strcmp(a, b) == 0;
}
}

int main() {
    // Decoded Unity 3.0.2 firearm stats (items 850-879).
    const auto* s850 = source_firearm_stats_302(850);
    assert(s850 && s850->damage_min == 79 && s850->damage_max == 131);
    assert(s850->spread_max == 25 && near(s850->spread_min, 3));
    assert(near(s850->aim_speed_x10, 15) && near(s850->recoil_x10, 130));
    assert(near(s850->run_penalty_x10, 50) && s850->wear_hundredths == 30);
    assert(s850->shot_delay_ms == 400);
    const auto* s852 = source_firearm_stats_302(852);
    assert(s852 && s852->damage_min == 26 && s852->damage_max == 44);
    assert(s852->spread_max == 25 && near(s852->spread_min, 3.5f));
    assert(near(s852->aim_speed_x10, 17.5f) && near(s852->recoil_x10, 30));
    assert(near(s852->run_penalty_x10, 25) && s852->wear_hundredths == 20);
    assert(s852->shot_delay_ms == 110);
    const auto* s856 = source_firearm_stats_302(856);
    assert(s856 && s856->damage_min == 225 && s856->damage_max == 375);
    assert(near(s856->aim_speed_x10, 10) && near(s856->recoil_x10, 200));
    assert(s856->shot_delay_ms == 1000);
    const auto* s861 = source_firearm_stats_302(861);
    assert(s861 && s861->damage_min == 22 && s861->damage_max == 38);
    assert(s861->spread_max == 30 && s861->spread_min == 15);
    assert(s861->shot_delay_ms == 700);
    const auto* s863 = source_firearm_stats_302(863);
    assert(s863 && s863->damage_min == 30 && s863->damage_max == 50);
    assert(s863->spread_min == 5 && s863->wear_hundredths == 15);
    assert(s863->shot_delay_ms == 130);
    const auto* s878 = source_firearm_stats_302(878);
    assert(s878 && s878->damage_min == 26 && s878->damage_max == 44);
    assert(near(s878->recoil_x10, 40) && s878->shot_delay_ms == 100);
    const auto* s247 = source_firearm_stats_302(247);
    assert(s247 && s247->damage_min == 54 && s247->damage_max == 90);
    assert(s247->spread_max == 16 && s247->spread_min == 3);
    assert(near(s247->aim_speed_x10, 20) && near(s247->recoil_x10, 40));
    assert(near(s247->run_penalty_x10, 15) && s247->wear_hundredths == 15);
    assert(s247->shot_delay_ms == 100);
    const auto* s248 = source_firearm_stats_302(248);
    assert(s248 && s248->damage_min == 54 && s248->shot_delay_ms == 100);
    const auto* s249 = source_firearm_stats_302(249);
    assert(s249 && s249->damage_max == 90 && s249->spread_max == 16);
    assert(s249->shot_delay_ms == 0);
    const auto* s1410 = source_firearm_stats_302(1410);
    assert(s1410 && s1410->damage_min == 18 && s1410->damage_max == 30);
    assert(s1410->spread_max == 20 && s1410->spread_min == 10);
    assert(near(s1410->aim_speed_x10, 30) && near(s1410->recoil_x10, 20));
    assert(s1410->run_penalty_x10 == 0 && s1410->wear_hundredths == 20);
    assert(s1410->shot_delay_ms == 60);
    assert(source_firearm_stats_302(151) == source_firearm_stats(151));
    assert(!source_firearm_stats_302(868));
    assert(!source_firearm_stats_302(854));

    // New aim rows and bindings; Unity rows 64/65 and 72 override the
    // descriptions (856/857 recovery 1.5 vs Aim Speed 1; 864 max 20 vs 25).
    SourceAimParameters p{};
    assert(source_aim_parameters(false, 60, {}, p));
    assert(near(p.maximum, 25) && near(p.resting, 3) &&
           near(p.recovery, 1.5f) && near(p.per_shot, 13) &&
           near(p.moving, 5));
    assert(source_aim_parameters(false, 62, {}, p));
    assert(near(p.resting, 3.5f) && near(p.recovery, 1.75f) &&
           near(p.per_shot, 3) && near(p.moving, 2.5f));
    assert(source_aim_parameters(false, 64, {}, p));
    assert(near(p.recovery, 1.5f) && near(p.per_shot, 20));
    assert(source_aim_parameters(false, 69, {}, p));
    assert(near(p.maximum, 30) && near(p.resting, 15) &&
           near(p.per_shot, 20));
    assert(source_aim_parameters(false, 70, {}, p));
    assert(near(p.maximum, 25) && near(p.resting, 4) &&
           near(p.per_shot, 3) && near(p.moving, 2));
    assert(source_aim_parameters(false, 72, {}, p));
    assert(near(p.maximum, 20) && near(p.resting, 4) &&
           near(p.per_shot, 6));
    assert(source_aim_parameters(false, 75, {}, p));
    assert(near(p.resting, 5) && near(p.per_shot, 4));
    assert(source_aim_parameters(false, 76, {}, p));
    assert(near(p.resting, 5) && near(p.per_shot, 4));
    assert(source_aim_parameters(false, 77, {}, p));
    assert(near(p.maximum, 16) && near(p.resting, 3) &&
           near(p.recovery, 2) && near(p.per_shot, 4) && near(p.moving, 1.5f));
    assert(source_aim_parameters(false, 79, {}, p));
    assert(near(p.maximum, 16) && near(p.per_shot, 4));
    assert(source_aim_parameters(true, 80, {}, p));
    assert(near(p.maximum, 20) && near(p.resting, 10) &&
           near(p.recovery, 3) && near(p.per_shot, 2) && near(p.moving, 0));
    assert(!source_aim_parameters(false, 59, {}, p));

    auto aim850 = source_combat_aim_for(850, false, {});
    assert(aim850.source_table_row && near(aim850.parameters.maximum, 25));
    auto aim856 = source_combat_aim_for(856, false, {});
    assert(aim856.source_table_row &&
           near(aim856.parameters.recovery, 1.5f));
    auto aim864 = source_combat_aim_for(864, false, {});
    assert(aim864.source_table_row &&
           near(aim864.parameters.maximum, 20));
    auto aim862 = source_combat_aim_for(862, false, {});
    assert(aim862.source_table_row && near(aim862.parameters.resting, 4));
    auto aim861 = source_combat_aim_for(861, false, {});
    assert(aim861.source_table_row && near(aim861.parameters.maximum, 30));
    auto aim247 = source_combat_aim_for(247, false, {});
    assert(aim247.source_table_row && near(aim247.parameters.maximum, 16));
    auto aim1410 = source_combat_aim_for(1410, true, {});
    assert(aim1410.source_table_row && near(aim1410.parameters.maximum, 20) &&
           near(aim1410.parameters.resting, 10));
    auto clamped = source_combat_aim_for(850, false, {12, 0, 0, false});
    assert(clamped.source_table_row && clamped.parameters.resting == 0.0f);

    // Unity 3.0.2 aim modifiers: var17 9..14, var20 11..26 branches.
    assert(source_aim_parameters(false, 60, {9, 0, 0, false}, p));
    assert(near(p.resting, 1));
    assert(source_aim_parameters(false, 60, {11, 0, 0, false}, p));
    assert(near(p.resting, 2) && near(p.recovery, 1.5f * 1.1f));
    assert(source_aim_parameters(false, 60, {12, 0, 0, false}, p));
    assert(near(p.resting, -1));
    assert(source_aim_parameters(false, 60, {14, 0, 0, false}, p));
    assert(near(p.resting, 0));
    assert(source_aim_parameters(false, 60, {0, 0, 17, false}, p));
    assert(near(p.per_shot, 13 * 0.7f * 0.93f));
    assert(near(p.recovery, 1.5f * 1.3f) && near(p.maximum, 25));
    assert(source_aim_parameters(false, 60, {0, 0, 15, false}, p));
    assert(near(p.per_shot, 13 * 0.7f) &&
           near(p.maximum, 25 * 0.9f) &&
           near(p.recovery, 1.5f * 1.3f));
    assert(source_aim_parameters(false, 60, {0, 0, 13, false}, p));
    assert(near(p.recovery, 1.5f * 1.3f * 1.15f) &&
           near(p.maximum, 25));
    assert(source_aim_parameters(false, 60, {0, 0, 11, false}, p));
    assert(near(p.moving, 5 * 0.8f) && near(p.per_shot, 13 * 0.7f) &&
           near(p.recovery, 1.5f * 1.3f));
    assert(source_aim_parameters(false, 60, {0, 0, 26, false}, p));
    assert(near(p.per_shot, 13 * 0.7f) &&
           near(p.maximum, 25 * 0.9f) &&
           near(p.recovery, 1.5f));
    assert(source_aim_parameters(false, 60, {0, 0, 0, true}, p));
    assert(near(p.per_shot, 13 * 0.2f));
    assert(source_aim_parameters(true, 1, {0, 1, 0, false}, p));
    assert(near(p.resting, 4) && near(p.recovery, 4));
    assert(!source_aim_parameters(true, 19, {}, p));

    // Ballistics: new rows, changed 187 damage 75, old rows unchanged.
    const auto* b850 = source_ballistics_302(850, 0);
    assert(b850 && b850->bullet == 188 && b850->damage == 105 &&
           b850->speed == 1000 && b850->pellets == 1 &&
           b850->hs_class == 3 && b850->headshot_at_rest &&
           !b850->var9_rest_neg1);
    const auto* b851 = source_ballistics_302(851, 0);
    assert(b851 && b851->bullet == 227 && b851->damage == 30 &&
           b851->speed == 700 && b851->pellets == 6 &&
           !b851->headshot_at_rest);
    const auto* b852 = source_ballistics_302(852, 0);
    assert(b852 && b852->bullet == 2080 && b852->damage == 38 &&
           b852->speed == 900);
    const auto* b856 = source_ballistics_302(856, 0);
    assert(b856 && b856->bullet == 1370 && b856->damage == 340);
    const auto* b858 = source_ballistics_302(858, 0);
    assert(b858 && b858->bullet == 884 && b858->damage == 115);
    const auto* b861 = source_ballistics_302(861, 0);
    assert(b861 && b861->bullet == 227 && b861->damage == 30 &&
           b861->pellets == 5 && b861->var9_rest_neg1 &&
           !b861->headshot_at_rest);
    const auto* b862 = source_ballistics_302(862, 0);
    assert(b862 && b862->bullet == 192 && b862->damage == 30);
    const auto* b863 = source_ballistics_302(863, 0);
    assert(b863 && b863->bullet == 244 && b863->damage == 40);
    const auto* b864 = source_ballistics_302(864, 0);
    assert(b864 && b864->bullet == 771 && b864->damage == 72);
    const auto* b878 = source_ballistics_302(878, 0);
    assert(b878 && b878->bullet == 243 && b878->damage == 35);
    assert(source_ballistics_302(879, 0)->damage == 35);
    for (std::uint16_t item : {247, 248, 249}) {
        const auto* row = source_ballistics_302(item, 0);
        assert(row && row->bullet == 771 && row->damage == 72 &&
               row->speed == 800 && row->pellets == 1 &&
               row->headshot_at_rest && !row->var9_rest_neg1);
    }
    const auto* b1410 = source_ballistics_302(1410, 0);
    assert(b1410 && b1410->bullet == 259 && b1410->damage == 24 &&
           b1410->speed == 700 && b1410->pellets == 1 &&
           b1410->headshot_at_rest);
    assert(source_ballistics_302(187, 0)->damage == 75);
    assert(source_ballistics_302(155, 0)->damage ==
           source_ballistics(155, 0)->damage);
    assert(!source_ballistics_302(999, 0));

    // Scope bonuses: additions, unchanged old rows and 12 removed rows.
    assert(source_scope_headshot_bonus_302(850, 1, 0) == 5);
    assert(source_scope_headshot_bonus_302(850, 4, 0) == 15);
    assert(source_scope_headshot_bonus_302(850, 6, 0) == 12);
    assert(source_scope_headshot_bonus_302(850, 14, 0) == 25);
    assert(source_scope_headshot_bonus_302(850, 5, 0) == 0);
    assert(source_scope_headshot_bonus_302(858, 0, 0) == 10);
    assert(source_scope_headshot_bonus_302(858, 5, 0) == 35);
    assert(source_scope_headshot_bonus_302(858, 12, 0) == 40);
    assert(source_scope_headshot_bonus_302(858, 14, 0) == 35);
    assert(source_scope_headshot_bonus_302(176, 0, 1) == 10);
    assert(source_scope_headshot_bonus_302(185, 4, 0) == 15);
    assert(source_scope_headshot_bonus_302(185, 5, 0) == 0);
    assert(source_scope_headshot_bonus_302(240, 4, 0) == 15);
    assert(source_scope_headshot_bonus_302(240, 5, 0) == 0);
    for (std::uint16_t item : {247, 248, 249}) {
        assert(source_scope_headshot_bonus_302(item, 1, 0) == 5);
        assert(source_scope_headshot_bonus_302(item, 5, 0) == 25);
        assert(source_scope_headshot_bonus_302(item, 12, 0) == 30);
        assert(source_scope_headshot_bonus_302(item, 13, 0) == 30);
    }
    assert(source_scope_headshot_bonus_302(1410, 1, 0) == 0);

    // Range rules: long-range 600 base for 850/856-860, new scope values.
    assert(near(source_bullet_range_px_302(850, false, 0), 640));
    assert(near(source_bullet_range_px_302(856, false, 0), 640));
    assert(near(source_bullet_range_px_302(857, false, 0), 640));
    assert(near(source_bullet_range_px_302(858, false, 0), 640));
    assert(near(source_bullet_range_px_302(859, false, 0), 640));
    assert(near(source_bullet_range_px_302(860, false, 0), 640));
    assert(near(source_bullet_range_px_302(851, false, 0), 440));
    assert(near(source_bullet_range_px_302(861, false, 0), 440));
    assert(near(source_bullet_range_px_302(862, false, 0), 440));
    assert(near(source_bullet_range_px_302(850, false, 14), 940));
    assert(near(source_bullet_range_px_302(850, false, 5), 940));
    assert(near(source_bullet_range_px_302(858, false, 12), 1090));
    assert(near(source_bullet_range_px_302(858, false, 13), 1090));
    assert(near(source_bullet_range_px_302(862, false, 14), 640));
    assert(near(source_bullet_range_px_302(850, false, 6), 700));
    assert(near(source_bullet_range_px_302(850, false, 10), 760));
    assert(near(source_bullet_range_px_302(177, false, 10), 520));
    assert(near(source_bullet_range_px_302(177, false, 4), 520));
    assert(near(source_bullet_range_px_302(199, false, 2), 520));
    assert(near(source_bullet_range_px_302(199, false, 3), 520));
    assert(near(source_bullet_range_px_302(177, false, 1), 440));
    assert(near(source_bullet_range_px_302(244, true, 0), 440));
    assert(near(source_bullet_range_px_302(249, false, 0), 640));
    assert(near(source_bullet_range_px_302(247, false, 0), 440));
    assert(near(source_bullet_range_px_302(248, false, 0), 440));
    assert(near(source_bullet_range_px_302(1410, true, 0), 440));

    // Reload rows, dynamic AA-12 capacity and loaded-ammo validation.
    const auto* r850 = source_reload_rule(850, 138);
    assert(r850 && r850->capacity == 20 && r850->family == 2);
    assert(near(source_reload_seconds(*r850, 3), 1.75f));
    assert(near(source_reload_seconds(*r850, 0), 2.5f));
    const auto* r851 = source_reload_rule(851, 17);
    assert(r851 && r851->capacity == 8 && r851->family == 1);
    assert(source_reload_capacity(*r851, 4) == 20);
    assert(source_reload_capacity(*r851, 3) == 8);
    assert(source_reload_max_capacity(*r851) == 20);
    assert(near(source_reload_seconds(*r851, 3), 2.0f));
    assert(near(source_reload_seconds(*r851, 0), 4.0f));
    assert(source_reload_rule(852, 854)->capacity == 30);
    assert(source_reload_rule(853, 854)->capacity == 30);
    assert(source_reload_rule(856, 104)->capacity == 10 &&
           source_reload_rule(856, 104)->family == 7);
    assert(source_reload_rule(857, 104)->capacity == 5);
    assert(source_reload_rule(858, 855)->capacity == 5 &&
           source_reload_rule(858, 855)->family == 6);
    assert(source_reload_rule(859, 855)->capacity == 5);
    assert(source_reload_rule(860, 855)->capacity == 5);
    assert(!source_reload_rule(861, 17) && !source_reload_rule(861, 138));
    assert(source_reload_rule(862, 11)->capacity == 30);
    assert(source_reload_rule(863, 14)->capacity == 30);
    assert(source_reload_rule(864, 138)->capacity == 20);
    assert(source_reload_rule(865, 14)->capacity == 75);
    assert(source_reload_rule(877, 11)->capacity == 100);
    assert(source_reload_rule(878, 15)->capacity == 30);
    assert(source_reload_rule(879, 15)->capacity == 95);
    const auto* r247 = source_reload_rule(247, 138);
    assert(r247 && r247->capacity == 25 && r247->family == 2);
    assert(near(source_reload_seconds(*r247, 3), 1.5f));
    assert(near(source_reload_seconds(*r247, 0), 2.2f));
    const auto* r248 = source_reload_rule(248, 138);
    assert(r248 && r248->capacity == 20 && near(r248->fast_seconds, 1.5f));
    const auto* r249 = source_reload_rule(249, 138);
    assert(r249 && r249->capacity == 20 && near(r249->seconds, 2.2f));
    const auto* r1410 = source_reload_rule(1410, 100);
    assert(r1410 && r1410->capacity == 20 && r1410->family == 0 &&
           r1410->fast_var19 == 0 && near(r1410->seconds, 2.0f));
    assert(valid_loaded_ammo({17, 8}, 851));
    assert(valid_loaded_ammo({17, 20}, 851));
    assert(!valid_loaded_ammo({17, 21}, 851));
    assert(valid_loaded_ammo({854, 30}, 852));
    assert(!valid_loaded_ammo({854, 31}, 852));
    assert(valid_loaded_ammo({14, 75}, 865));
    assert(!valid_loaded_ammo({14, 76}, 865));
    assert(!valid_loaded_ammo({17, 8}, 861));

    // Attachments: new weapons, suppressors, 704 belt and removed old rows.
    const auto* a850 = source_attachment_rule(76, 850, false);
    assert(a850 && a850->variable == 17 && a850->value == 1);
    assert(source_attachment_rule(124, 850, false)->variable == 20);
    assert(source_attachment_rule(127, 850, false)->variable == 18);
    assert(source_attachment_rule(128, 850, false)->value == 6);
    assert(source_attachment_rule(146, 850, false)->value == 7);
    assert(source_attached_item(850, false, 17, 1) == 76);
    assert(source_attached_item(850, false, 17, 4) == 79);
    assert(source_attached_item(850, false, 18, 5) == 127);
    const auto* a704 = source_attachment_rule(704, 851, false);
    assert(a704 && a704->variable == 19 && a704->value == 4);
    assert(source_attached_item(851, false, 19, 4) == 704);
    const auto* a866 = source_attachment_rule(866, 863, false);
    assert(a866 && a866->variable == 18 && a866->value == 4);
    assert(source_attached_item(159, false, 18, 4) == 866);
    assert(source_attached_item(194, false, 18, 4) == 866);
    assert(source_attached_item(863, false, 18, 4) == 866);
    assert(source_attached_item(865, false, 18, 4) == 866);
    const auto* a867 = source_attachment_rule(867, 858, false);
    assert(a867 && a867->variable == 18 && a867->value == 12);
    assert(source_attached_item(858, false, 18, 12) == 867);
    assert(source_attached_item(859, false, 18, 12) == 867);
    assert(source_attached_item(860, false, 18, 12) == 867);
    assert(source_attached_item(157, false, 17, 2) == 77);
    assert(!source_attachment_rule(98, 156, false));
    assert(!source_attachment_rule(98, 157, false));
    assert(!source_attachment_rule(98, 242, false));
    assert(source_attachment_rule(98, 158, false)->value == 5);
    assert(source_attachment_rule(98, 247, false)->value == 5);
    assert(source_attached_item(248, false, 17, 9) == 809);
    assert(source_attached_item(247, false, 17, 10) == 810);
    assert(source_attached_item(249, false, 17, 11) == 811);
    assert(source_attached_item(857, false, 17, 12) == 818);
    assert(source_attached_item(858, false, 17, 13) == 819);
    assert(source_attached_item(878, false, 17, 14) == 1395);
    assert(!source_attachment_rule(1395, 850, false));
    assert(source_attached_item(159, false, 20, 11) == 797);
    assert(!source_attached_item(158, false, 20, 11));
    assert(source_attached_item(247, false, 20, 12) == 798);
    assert(source_attached_item(864, false, 20, 12) == 798);
    assert(source_attached_item(159, false, 20, 26) == 815);
    assert(source_attached_item(159, false, 20, 23) == 812);
    assert(source_attached_item(248, false, 18, 8) == 816);
    assert(source_attached_item(248, false, 22, 1) == 817);
    assert(!source_attached_item(247, false, 22, 1));
    assert(source_attached_item(249, false, 23, 1) == 820);
    assert(!source_attached_item(248, false, 23, 1));
    assert(source_attached_item(247, false, 18, 11) == 1397);
    assert(source_attached_item(864, false, 18, 11) == 1397);
    assert(source_attached_item(159, false, 18, 9) == 1406);
    assert(source_attached_item(158, false, 18, 10) == 1407);
    assert(!source_attachment_rule(1395, 850, false));

    // Firing sound names and silencer conditions for the new weapons.
    assert(same(source_firearm_sound_name(850, false, 0), "svd_single_0"));
    assert(same(source_firearm_sound_name(850, false, 1, 0), "svd_single_1"));
    assert(same(source_firearm_sound_name(850, false, 0, 4), "ak_silent_2"));
    assert(same(source_firearm_sound_name(850, false, 0, 9), "svd_single_0"));
    assert(same(source_firearm_sound_name(851, false, 0, 4), "saiga12"));
    assert(same(source_firearm_sound_name(852, false, 0), "qbz95"));
    assert(same(source_firearm_sound_name(852, false, 0, 2), "m4_silent_2"));
    assert(same(source_firearm_sound_name(852, false, 0, 5), "m4_silent_2"));
    assert(!source_firearm_sound_name(852, false, 0, 1));
    assert(same(source_firearm_sound_name(856, false, 0, 0), "ovg"));
    assert(same(source_firearm_sound_name(857, false, 0, 5), "ovg"));
    assert(same(source_firearm_sound_name(858, false, 0, 0), "sv98_shot_1"));
    assert(same(source_firearm_sound_name(858, false, 0, 12),
                "sv98_shot_1_suppressed"));
    assert(same(source_firearm_sound_name(858, false, 1, 12),
                "sv98_shot_2_suppressed"));
    assert(same(source_firearm_sound_name(859, false, 0, 12),
                "sv98_shot_1_suppressed"));
    assert(same(source_firearm_sound_name(861, false, 0), "remington_1"));
    assert(same(source_firearm_sound_name(861, false, 1), "remington_2"));
    assert(same(source_firearm_sound_name(862, false, 0), "m4_single_2"));
    assert(same(source_firearm_sound_name(862, false, 1), "m4_single_1"));
    assert(same(source_firearm_sound_name(862, false, 0, 5), "m4_silent_1"));
    assert(same(source_firearm_sound_name(877, false, 0, 5), "m4_silent_1"));
    assert(same(source_firearm_sound_name(863, false, 0, 4), "ak_silent_1"));
    assert(same(source_firearm_sound_name(865, false, 0, 5), "ak_silent_1"));
    assert(same(source_firearm_sound_name(864, false, 0), "fn_fal_single_1"));
    assert(same(source_firearm_sound_name(864, false, 1, 5), "m4_silent_2"));
    assert(same(source_firearm_sound_name(878, false, 0), "ak74_1"));
    assert(same(source_firearm_sound_name(878, false, 0, 1), "ak_silent_1"));
    assert(same(source_firearm_sound_name(879, false, 0, 5), "ak_silent_1"));
    assert(same(source_firearm_sound_name(247, false, 0, 0), "scar_shot_1"));
    assert(same(source_firearm_sound_name(247, false, 3, 0), "scar_shot_4"));
    assert(same(source_firearm_sound_name(247, false, 0, 5), "scar_sup_1"));
    assert(same(source_firearm_sound_name(247, false, 0, 7), "scar_sup_1"));
    assert(same(source_firearm_sound_name(247, false, 0, 8), "scar_sup_1"));
    assert(same(source_firearm_sound_name(247, false, 0, 9), "scar_shot_1"));
    assert(same(source_firearm_sound_name(247, false, 0, 10), "scar_shot_1"));
    assert(!source_firearm_sound_name(247, false, 0, 6));
    assert(same(source_firearm_sound_name(248, false, 0, 0), "spear_shot_1"));
    assert(same(source_firearm_sound_name(248, false, 0, 5), "spear_sup_1"));
    assert(same(source_firearm_sound_name(249, false, 0, 0), "fn_fal_single_1"));
    assert(same(source_firearm_sound_name(249, false, 0, 5),
                "m70_suppressed_shot0"));
    assert(same(source_firearm_sound_name(1410, true, 0, 0), "mac10_1"));
    assert(same(source_firearm_sound_name(1410, true, 1, 0), "mac10_2"));
    assert(same(source_firearm_sound_name(1410, true, 0, 1), "m4_silent_2"));
    assert(same(source_firearm_sound_name(151, false, 1), "fnx_2"));

    const auto* melee219 = source_melee_stats_302(219);
    assert(melee219 && melee219->damage_min == 63 &&
           melee219->damage_max == 106 && melee219->crit_percent == 35 &&
           melee219->block_percent == 25 &&
           melee219->attack_speed_ms == 1000);
    const auto* bayonet1406 = source_melee_stats_302(1406);
    assert(bayonet1406 && bayonet1406->damage_min == 30 &&
           bayonet1406->damage_max == 50 &&
           bayonet1406->crit_percent == 25 &&
           bayonet1406->block_percent == 10 &&
           bayonet1406->attack_speed_ms == 800);
    assert(source_melee_stats_302(1407));
    assert(source_melee_stats_302(42) == source_melee_stats(42));

    // Batch 14: weapon var22/var23, Harris bipod aim modifiers and bayonets.
    auto aim249 = source_combat_aim_for(249, false, {});
    SourceAimModifiers harris{};
    harris.harris_bipod = true;
    auto aim249_harris = source_combat_aim_for(249, false, harris);
    assert(near(aim249_harris.parameters.maximum,
               aim249.parameters.maximum * 0.85f));
    assert(near(aim249_harris.parameters.resting,
               aim249.parameters.resting - 2.0f));
    assert(near(aim249_harris.parameters.recovery,
               aim249.parameters.recovery * 1.3f));
    assert(near(aim249_harris.parameters.per_shot,
               aim249.parameters.per_shot * 0.45f));
    assert(harris.harris_bipod);

    WeaponItemState extended{};
    extended.var22 = 1;
    extended.loaded = {138, 50};
    assert(valid_weapon_item_state(extended, 248, 1, false));
    assert(source_apply_weapon_capacity(248, extended, 20) == 50);
    extended.var22 = 0;
    assert(valid_weapon_item_state(extended, 248, 1, false));
    assert(source_apply_weapon_capacity(248, extended, 20) == 20);
    extended.var22 = 2;
    assert(!valid_weapon_item_state(extended, 248, 1, false));
    WeaponItemState bipod{};
    bipod.var23 = 1;
    assert(valid_weapon_item_state(bipod, 249, 1, false));
    assert(!valid_weapon_item_state(bipod, 248, 1, false));
    bipod.var23 = 2;
    assert(!valid_weapon_item_state(bipod, 249, 1, false));
    WeaponItemState bayonet{};
    bayonet.silencer = 9;
    bayonet.var23 = 100;
    assert(source_bayonet_attached(bayonet.silencer));
    assert(source_bayonet_melee_item(bayonet.silencer) == 1406);
    assert(valid_weapon_item_state(bayonet, 159, 1, false));
    bayonet.var23 = 101;
    assert(!valid_weapon_item_state(bayonet, 159, 1, false));
    bayonet.var23 = 2;
    auto swing = source_swing_bayonet(bayonet, false);
    assert(swing == SourceBayonetSwing::used && bayonet.var23 == 1 &&
           bayonet.silencer == 9);
    swing = source_swing_bayonet(bayonet, false);
    assert(swing == SourceBayonetSwing::broke && bayonet.var23 == 0 &&
           bayonet.silencer == 0);
    bayonet.silencer = 10;
    bayonet.var23 = 5;
    assert(source_bayonet_melee_item(bayonet.silencer) == 1407);
    assert(source_swing_bayonet(bayonet, true) == SourceBayonetSwing::used &&
           bayonet.var23 == 5);
    assert(!source_bayonet_attached(0));

    assert(source_face_shield_upgrade(1426, 49) == 293);
    assert(source_face_shield_upgrade(1426, 50) == 294);
    assert(source_face_shield_upgrade(1427, 49) == 295);
    assert(source_face_shield_upgrade(1427, 50) == 296);
    assert(source_face_shield_upgrade(1426, 51) == 0);
    assert(source_face_shield_upgrade(1427, 57) == 0);
    assert(!source_face_shield_upgrade(1425, 49));
    assert(source_face_shield_item(1426) && source_face_shield_item(1427));
    assert(!source_face_shield_item(1425));

    return 0;
}
