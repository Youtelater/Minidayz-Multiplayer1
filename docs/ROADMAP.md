# MiniDAYZ 3DS — Official Development Roadmap

This is the user's official roadmap and development order (December 13, 2026).
Do not create, rename, split or reorganize steps without the user's approval.

Current stage: **Step 4A and Step 4B**. Do not advance to Step 5 without approval.

## Step 1 — World generation

- Original procedural map generation and world seeds.
- Roads, buildings, hospitals, gas stations, bunkers and bridges.
- Original terrain, vegetation and vehicle placement.
- Loot generation and spawn locations.

## Step 2 — World interactions

- Building, tree and object collisions.
- Doors, interiors and roof visibility.
- Tree chopping and environmental interactions.
- Original map and player marker.
- Transportation between maps.
- World rendering and object layering.

## Step 3 — NPCs and animals

- Original NPC and animal definitions.
- Zombies, survivors, bandits and wildlife.
- Original spawn locations, conditions and probabilities.
- NPC sprites and basic movement.

## Step 4A — Player and survival

- Player movement, speed and animations.
- Health, hunger, thirst and temperature.
- Bleeding, infection, radiation and chemical protection.
- Day/night cycle, weather and sleeping.
- Player statistics and perks.
- Base inventory and equipment system.

## Step 4B — Items and inventory

- All original items, names, icons and descriptions.
- Original inventory interface adapted to the 3DS touchscreen.
- Equipment, clothing, backpacks and character portrait.
- Item pickup, dropping, stacking and storage.
- Crafting, repairs and durability.
- Food, drinks, medicine and specialized item actions.
- Original item sounds and animations.
- Correct item effects and equipment bonuses.

There is no Step 4C. Everything previously classified as 4C belongs to 4A or 4B.

## Step 5 — Combat

- Melee and firearm mechanics.
- Aiming, shooting and reloading.
- Ammunition and attachments.
- Original combat damage calculations.
- Throwables, explosions and combat effects.
- Combat-related sounds and animations.

## Step 6 — Advanced NPC behavior

- Enemy detection and targeting.
- Original NPC intelligence.
- Pursuit, attacks, fleeing and dodging.
- NPC combat interactions.

## Step 7 — Advanced environmental effects

- Dynamic lighting.
- Campfires and flashlights.
- Night vision.
- Original particle and environmental effects.

## Step 8 — Save system and progression

- Complete save/load verification.
- Achievements and progression.
- Persistent player, inventory and world states.

## Step 9 — Multiplayer

- Original multiplayer menu and interface.
- Server and session architecture; hosting and joining games.
- World seed synchronization.
- Synchronize player movement, equipment and animations.
- Shared loot, inventory transactions and world interactions.
- Synchronize NPCs, weather and environmental state.
- Multiplayer combat and player damage.
- Player connections, disconnections and reconnections.
- Compatibility between Nintendo 3DS systems.
- Network performance, synchronization and stability testing.

Use the original mp_menu.js, mp_player.js, mp_worldseed.js and other relevant
original multiplayer source as the authority. Document necessary Nintendo 3DS
networking adaptations separately from original gameplay rules. Verify
multiplayer before public release.

## Step 10 — Optimization

- Frame rate improvements.
- Memory management.
- Input latency.
- Audio and texture performance.

## Step 11 — Final verification

- Complete original-source parity audit.
- Emulator testing.
- Physical Nintendo 3DS testing.
- Fix all remaining bugs.

## Step 12 — Public release

- Final packaging and distribution.

## Mandatory development rules

- We are currently completing Step 4A and 4B.
- Do not advance to Step 5 without approval.
- Use the original data.deobfuscated.js, c2runtime.js, mp_js files and original
  assets as the gameplay authority.
- Never invent gameplay mechanics, values or substitute artwork.
- Examine complete original event hierarchies, including parent conditions and
  nested actions.
- Preserve the top-screen world and bottom-screen touch inventory.
- Update `docs/IMPLEMENTATION_VERIFICATION_TRACKER.md` after every change.
- Maintain one progress tracker and one consistent development roadmap.
- Commit and push changes to `main`.
- Check GitHub Actions and fix build or regression errors.
- Never mark unverified features as fully complete.
- Preserve existing working implementations and avoid repeating completed tasks.
- Complete the current steps before expanding the project scope.
