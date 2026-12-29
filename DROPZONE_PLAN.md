# DropZonePrototype implementation plan

## Vertical slice target
- 1 playable FPS character
- 6 weapon pickups from the provided GLB files
- shooting, reload, ADS, recoil and damage
- loot pickup loop
- shrinking safe-zone actor using the existing DamageZone foundation
- elimination and last-player-standing win condition
- single-player bot test first, then replicated multiplayer

## First test map
Use `Content/Maps/BattleRoyaleFinal.umap`. It is a clean battle-royale blockout with houses, indoor loot locations, an aircraft route and navigation data. The old Arena maps are no longer part of the project startup flow.

## Unreal setup
1. Open `DropZonePrototype.uproject` in UE5.
2. Enable the Python Editor Script Plugin and glTF/GLB importer if prompted.
3. Run `Scripts/Import_DropZone_Weapons.py` from the Output Log Python console.
4. Create pickup Blueprints from the existing weapon/item classes.
5. Test in standalone first. Add server replication only after the single-player loop works.

## Out of scope for the first playable build
A 100-player production server, matchmaking, anti-cheat, airplane drop, vehicles, full inventory UI and a PUBG-sized world need separate milestones.
