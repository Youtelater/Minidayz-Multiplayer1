# Unity update diff report

This report compares the root Construct source with a decoded Unity
project. It lists what changed and which repository files reference
the changed event UIDs. It does not port gameplay by itself.

- Old source: `data.deobfuscated.js` (`b5e15cfad3106b56`)
- Unity project: `../unity_apk/project_decoded.json` (`5973132d304b03a8`)

## Summary

| Item | Old | New | Added | Removed | Changed | Referenced changed |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Events | 19246 | 39383 | 20669 | 532 | 3557 | 392 |
| Objects | 1429 | 2163 | 734 | 0 | 188 | - |
| Event sheets | 6 | 162 | 156 | 0 | 2 | - |

- Event changes in their own conditions/actions: 2027
- Event changes only because children changed: 1530
- Changed events with no repository reference: 3165
- Added variables: 1365, changed variables: 8, removed variables: 0
- Changed layouts: 7, added layouts: 0, removed layouts: 0
- Added audio files: 180, changed: 0, removed: 0

## Ported files touched by this update

| File | Changed | Added | Removed | Sample changed UIDs |
| --- | ---: | ---: | ---: | --- |
| `source/main.cpp` | 53 | 0 | 0 | 140825177422390, 141155770583269, 152074196643812 |
| `include/minidayz/source_combat_extra.hpp` | 41 | 0 | 3 | 131065476074953, 135587282793853, 141155770583269 |
| `source/world.cpp` | 36 | 2 | 1 | 148779630202671, 185349761267888, 200534481265776 |
| `tests/test_source_combat_source.py` | 20 | 0 | 3 | 135587282793853, 174413933392514, 272857519327106 |
| `tools/stage2/trace_original_car_loot.py` | 22 | 0 | 0 | 147540547237867, 191794159726343, 226004896143721 |
| `include/minidayz/source_box_simple_drops.hpp` | 20 | 0 | 0 | 115783717796652, 389950912936355, 431779808776797 |
| `tests/world_system_tests.cpp` | 11 | 4 | 0 | 218522443826106, 353730214514351, 475915567392596 |
| `tools/stage1/audit_original_world_priority.py` | 14 | 0 | 0 | 243854400993751, 2738244684146745, 3772264929481614 |
| `tests/test_original_tree_health.py` | 13 | 0 | 0 | 1639594650416124, 2788700463962024, 3531921662641626 |
| `tools/stage1/audit_started_systems_parity.py` | 13 | 0 | 0 | 243854400993751, 3531921662641626, 3772264929481614 |
| `tools/stage1/trace_live_world_interactions.py` | 13 | 0 | 0 | 243854400993751, 1639594650416124, 2788700463962024 |
| `tests/test_original_vehicle_repair_source.py` | 12 | 0 | 0 | 116144756148743, 258380075383876, 283972755877413 |
| `tests/test_original_weapon_case_items_source.py` | 12 | 0 | 0 | 111168925991337, 489542117351180, 497146514004378 |
| `tools/stage1/audit_tree_hit_source.py` | 12 | 0 | 0 | 2738244684146745, 3531921662641626, 4043087112077636 |
| `tools/stage2/extract_item_behavior_trace.py` | 12 | 0 | 0 | 115345084350351, 337954396197555, 594580094599696 |
| `include/minidayz/source_npc_death.hpp` | 9 | 2 | 0 | 641091556461498, 678884448680612, 804007681414056 |
| `tests/test_original_throwable_and_adrenaline_source.py` | 11 | 0 | 0 | 140825177422390, 152074196643812, 291974957671046 |
| `tools/stage2/audit_source_wear.py` | 11 | 0 | 0 | 251602875520018, 337954396197555, 682686209618980 |
| `tools/stage2/validate_item_condition_trace.py` | 11 | 0 | 0 | 251602875520018, 337954396197555, 682686209618980 |
| `include/minidayz/source_dog_sack_items.hpp` | 10 | 0 | 0 | 117971375851853, 137464373450207, 226802731055607 |
| `tests/test_original_fishing_items_source.py` | 10 | 0 | 0 | 242175450357689, 298932265296237, 673515105243562 |
| `tests/test_original_radiation_source.py` | 9 | 0 | 1 | 174342964709830, 316200290612230, 367378369903919 |
| `tools/stage1/build_location_terrain_program.py` | 10 | 0 | 0 | 441502873929221, 482054460208135, 606434895649703 |
| `tests/test_original_dog_sack_items_source.py` | 9 | 0 | 0 | 117971375851853, 137464373450207, 226802731055607 |
| `tools/stage2/audit_perk_actions.py` | 9 | 0 | 0 | 118494092025457, 120764849871488, 265440217696674 |

Showing 25 of 181 files.

## Unreferenced backlog by sheet

| Sheet | Added | Removed | Changed |
| --- | ---: | ---: | ---: |
| `Game_events` | 12219 | 501 | 3049 |
| `Menu_Events` | 2363 | 19 | 113 |
| `MDZ_MP_players` | 555 | 0 | 0 |
| `MDZ_airfield` | 478 | 0 | 0 |
| `MDZ_companions` | 338 | 0 | 0 |
| `MDZ_round33` | 308 | 0 | 0 |
| `MDZ_MP_round17` | 261 | 0 | 0 |
| `MDZ_MP_host_world` | 223 | 0 | 0 |
| `MDZ_r70` | 215 | 0 | 0 |
| `MDZ_round34` | 188 | 0 | 0 |
| `MDZ_round51` | 174 | 0 | 0 |
| `MDZ_MP_bots` | 171 | 0 | 0 |
| `MDZ_r66` | 166 | 0 | 0 |
| `MDZ_MP_hud` | 156 | 0 | 0 |
| `MDZ_round31` | 149 | 0 | 0 |
| `MDZ_round29` | 148 | 0 | 0 |
| `MDZ_UI_kit` | 127 | 0 | 0 |
| `MDZ_MP_round8` | 107 | 0 | 0 |
| `MDZ_round27` | 104 | 0 | 0 |
| `MDZ_MP_round16` | 101 | 0 | 0 |
| `MDZ_MP_round6_menu` | 90 | 0 | 0 |
| `MDZ_fanger` | 88 | 0 | 0 |
| `MDZ_MP_ui_polish` | 87 | 0 | 0 |
| `MDZ_MP_round9` | 85 | 0 | 0 |
| `MDZ_round39_wide` | 74 | 0 | 0 |

Showing 25 of 141 sheets.

## Changed objects

| Object | Name | Added animations | Changed animations |
| ---: | --- | --- | --- |
| 1 | `t1` | - | items |
| 4 | `t4` | - | Default |
| 5 | `t5` | - | Default |
| 6 | `t6` | - | Default |
| 12 | `t12` | - | Default |
| 19 | `t19` | - | items |
| 22 | `t22` | - | Default |
| 24 | `t24` | - | items |
| 45 | `t45` | - | - |
| 52 | `t52` | - | - |
| 53 | `t53` | - | - |
| 54 | `t54` | - | - |
| 69 | `t69` | - | - |
| 74 | `t74` | - | - |
| 75 | `t75` | - | - |
| 79 | `t79` | - | - |
| 88 | `t88` | - | - |
| 112 | `t112` | - | - |
| 114 | `t114` | - | - |
| 115 | `t115` | - | - |
| 116 | `t116` | - | - |
| 117 | `t117` | - | - |
| 118 | `t118` | - | - |
| 119 | `t119` | - | - |
| 123 | `t123` | - | - |

Showing 25 of 188 objects.

## New event sheets

| Sheet | Events | Variables |
| --- | ---: | ---: |
| `MDZ_MP_admin_hud` | 2 | 0 |
| `MDZ_MP_beds` | 29 | 1 |
| `MDZ_MP_bots` | 171 | 0 |
| `MDZ_MP_character_button` | 2 | 1 |
| `MDZ_MP_damage` | 38 | 1 |
| `MDZ_MP_dedicated` | 6 | 1 |
| `MDZ_MP_doors` | 19 | 0 |
| `MDZ_MP_fires` | 11 | 0 |
| `MDZ_MP_host_world` | 223 | 0 |
| `MDZ_MP_hud` | 156 | 11 |
| `MDZ_MP_items` | 2 | 0 |
| `MDZ_MP_join_status` | 6 | 2 |
| `MDZ_MP_join_world` | 16 | 11 |
| `MDZ_MP_keep_globals` | 1 | 0 |
| `MDZ_MP_knockdowns` | 33 | 1 |
| `MDZ_MP_lobby` | 60 | 21 |
| `MDZ_MP_melee` | 21 | 7 |
| `MDZ_MP_names_map` | 33 | 0 |
| `MDZ_MP_noise` | 4 | 4 |
| `MDZ_MP_npc_around` | 3 | 0 |
| `MDZ_MP_npc_sight` | 0 | 1 |
| `MDZ_MP_npc_visuals` | 3 | 0 |
| `MDZ_MP_npcs` | 21 | 1 |
| `MDZ_MP_performance` | 0 | 4 |
| `MDZ_MP_plants` | 3 | 0 |

Showing 25 of 156 sheets.

## Use the full manifest

```sh
python3 tools/stage1/unity_update_pipeline.py \
  --new ../unity_apk/project_decoded.json \
  --json build/unity_update_diff.json \
  --report docs/UNITY_UPDATE_REPORT.md
```

Use `--check` to fail with exit code 1 when any change exists.
The JSON manifest has every changed event, variable, object, layout,
entry reference and owner group.
