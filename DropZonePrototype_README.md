# DropZonePrototype

Prototype battle-royale FPS for a single-player drop-phase test.

## Included now
- Unreal Engine project base with character movement, shooting, AI and HUD
- Weapon assets copied from `E:/Game/Pubg/3Dsung`
- Weapon manifest for AKM, AWM, Beryl M762, Kar98, M24 and M416
- `BattleRoyaleFinal.umap` is the only map used by the project
- One aircraft route, airborne player start, 20 airborne bots and ground navigation
- Houses with indoor loot locations and detailed M24 weapon meshes
- Footstep audio hooks and existing weapon/fire audio from the supplied project

## Asset locations
`Content/DropZone/Weapons/GLB`

The GLB files still need to be imported in Unreal Editor. Create one Blueprint pickup per weapon and assign the imported Static Mesh to the pickup and weapon visual.

## Run
Open `DropZonePrototype.uproject` with the installed Unreal Engine version and press Play. The project starts in `BattleRoyaleFinal`.

## Important limitation
This is a playable prototype foundation, not a complete PUBG-scale production. The current slice still needs a real parachute/drop input, an interactable inventory and pickup system, a shrinking safe zone, vehicles, replicated multiplayer, matchmaking, anti-cheat and final-quality environment/audio assets.

## Naming and rights
Use original names, maps, logos, sounds and art for a public release. Do not ship PUBG trademarks or copied proprietary assets.
