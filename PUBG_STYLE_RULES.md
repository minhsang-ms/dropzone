# Battle royale loop

This prototype now follows the main match order described by PUBG's official overview.

1. The player and bots start above the island on the transport route.
2. Space deploys the parachute early. The chute also opens automatically near the ground.
3. The player lands empty-handed and searches buildings for physical loot markers.
4. E while looking at a gun marker equips the imported M416 model.
5. V switches between first-person and third-person cameras.
6. Bots descend into the island and become active on the ground.
7. The blue zone gives damage outside the circle and shrinks after the landing window.
8. The match continues in the same map until the remaining survivors are eliminated.

## Current test controls

- WASD moves
- Mouse looks
- Left mouse fires after a weapon is collected
- Space deploys the parachute during the drop
- E collects a gun marker
- V toggles FPP and TPP
- Number keys follow the existing weapon slots

## Map layout

The generated level is an original island blockout with a north harbor, hill town,
central farm, east city, southeast town, west port, military island, main roads,
coastal roads and a bridge. It is inspired by the pacing and geography of Erangel,
but it does not copy PUBG's proprietary map data or assets.

## Known prototype limits

The next systems for a production-quality game are a full inventory, armor and
healing items, drivable vehicles, doors, a visible parachute mesh, a minimap and
replicated multiplayer. The current version is a playable single-player test with
bots and an original blockout map.
