# Hierarchical Multi-Scale Procedural Generation Specification

## Purpose
Defines the composable deterministic C11 and Lua 5.1 procedural generation suite (`eng_gen`, `lua/eng/gen.lua`, `eng.gen.*`) spanning cosmology (`Omniverse` to `Moons`), 4-tier planetary geology (`fast` to 4.5-Gyr protoplanet evolution), lazy chunk streaming, realistic and fantastical biology, civilization history simulation, walkable furnished buildings and vehicles, 4-genre weapons/armor/utilities, combinatorial magic, and property-tag crafting.

## Requirements

### Requirement: Coordinate-Hashed Seed DAG and Context-Optional Composability
Every generator in `eng_gen` SHALL accept an explicit 64-bit seed and optional parent context so it works identically in isolation or chained top-down, and child seeds SHALL derive via 64-bit coordinate/domain hashing (`eng_seed_derive`, `eng_seed_coord3`) for order-independent `O(1)` lazy evaluation.

#### Scenario: Order-independent lazy sector lookup
- **WHEN** `eng.gen.galaxy_sector(gal, 12, -3, 4)` is queried directly or after querying other sectors
- **THEN** the returned stars, coordinates, and derived child seeds are bit-identical

### Requirement: Hierarchical Cosmology from Omniverse to Moons and Asteroid Belts
The engine SHALL generate deterministic `Omniverse`, `Multiverse`, `Universe` (physics and `arcane_flux` constants), `Galaxy` (morphology and lazy 3D parsec sectors), and `Star System` hierarchies with spectral stars (`O`–`M`, giants, dwarfs, neutron stars, black holes), habitable zones, frost lines, asteroid belts, planets, rings, and tidally heated moons.

#### Scenario: Stellar habitable zone and blackbody color consistency
- **WHEN** `eng.gen.star_system({ seed = 42 })` generates a main-sequence star and orbiting planets
- **THEN** star luminosity, habitable zone bounds, frost line, planet equilibrium temperature, and RGB tint follow physical scaling laws

### Requirement: Four-Tier Planetary Geography, Subterranean Strata, and Lazy Chunk Streaming
`eng_gen_planet_create` SHALL support four selectable fidelity tiers (`0=fast`, `1=climatic` plates and Coriolis rain shadows, `2=hydrological` Priority-Flood and D8 rivers/lakes, `3=geological` 4.5-Gyr protoplanet accretion, dynamo, greenhouse, oxygenation, and erosion), subterranean rock/ore strata, seasonal climate/tide queries, and seamless lazy terrain chunks.

#### Scenario: Tier 3 protoplanet simulation and lazy chunk generation
- **WHEN** a planet is generated at `tier = "geological"` and adjacent chunks `(0, 0)` and `(1, 0)` are built via `eng.gen.planet_chunk`
- **THEN** boundary elevations stitch cleanly without seams and samples expose elevation, rainfall, river flux, biome, rock type, and ore deposits

### Requirement: Biologically Accurate and Fantastical Flora and Fauna
`eng_gen_species` SHALL derive creature and flora traits from local gravity, stellar spectrum, temperature, and moisture while supporting `fantasy` in `[0.0, 1.0]` for mythical creatures and flora (winged dragons, elemental glands, buoyant sky-leviathans, crystal/fungal life) with harvestable materials and extended rigged 3D/flora meshes.

#### Scenario: Star-spectrum photopigments and fantastical elemental beast
- **WHEN** flora is generated under an M-dwarf versus G-star, and fauna is generated with `fantasy = 0.9`
- **THEN** flora pigments shift to darker wavelengths under cooler stars and high-fantasy fauna can manifest wings, horns, and elemental glands

### Requirement: Civilization History, Human Behaviour, Conlangs, and Quests
`eng_gen_history_simulate` SHALL simulate multi-century civilization histories driven by geography (rivers, harbors, ores) and ruler behavioural traits (`ambition`, `honor`, `empathy`, `zeal`, `curiosity`), producing polities, dynasties, emperors, wars, treaties, religions, schisms, ruins, phonotactic conlang names, heraldry, artifacts, and playable quests.

#### Scenario: Multi-century deterministic history generation
- **WHEN** `eng.gen.history({ seed = 77, planet = world, years = 500 })` runs
- **THEN** it produces reproducible polities, settlements, rulers, religions, historical events, ruins, and history-backed quests

### Requirement: Settlements, Multi-Story Buildings, and Vehicles with Walkable Interiors
The engine SHALL generate structural plans and 3D scene builders for settlements (`camp`, `village`, `walled_town`, `castle_town`, `city`, `spaceport`), multi-story buildings (`cottage`, `tavern`, `smithy`, `temple`, `watchtower`, `manor`, `castle`, `bunker`, `skyscraper`, `space_station`), and vehicles (`cart`, `car`, `train`, `sailing_ship`, `submarine`, `prop_plane`, `vtol`, `mech`, `spaceship`) with BFS-verified walkable furnished interiors (`inline` or `pocket`).

#### Scenario: BFS-verified castle and spaceship interior walkability
- **WHEN** `eng.gen.building_plan("castle", { seed = 42 })` and `eng.gen.vehicle_plan("spaceship", { seed = 9 })` are generated
- **THEN** every interior room is reachable from the exterior entrance (`all_rooms_reachable == true`) with non-blocking furniture and lights

### Requirement: Four-Genre Weapons, Layered Armor, Utilities, Combinatorial Magic, and Crafting
The engine SHALL generate modular `fantasy`, `makeshift`, `contemporary`, and `sci_fi` weapons (with composite 3D meshes and physical stats), 8-channel layered armor/exosuits, utilities/gadgets, combinatorial spells (`delivery x essence x modifiers`) executable against `eng_sim` and `eng_physics`, material-tag crafting and salvage, tech trees, status effects, loot tables, and dynamic merchant pricing.

#### Scenario: Material-inherited crafting, salvage, and live spell execution
- **WHEN** a weapon is crafted from physical materials, salvaged into parts, and a `voltaic` spell is cast via `eng.gen.cast_spell`
- **THEN** weapon stats reflect input material density and hardness, salvage recovers constituent parts, and the spell excites `eng_sim` cells and `eng_physics` bodies

### Requirement: Ten-Style Three-Tier Procedural Humans with Sculpted Faces, Body Morphs, Clothing, Hair, and Caricature
`eng_gen_human` and `eng.gen.human` / `eng.gen.spawn_human` SHALL generate deterministically rigged 20-bone humans across ten artistic styles (`realistic_lowres`, `caricature`, `ps1_retro`, `faceted_crystal`, `heroic_comic`, `chibi_tactics`, `noir_angular`, `tabletop_mini`, `anime_cel`, `wooden_mannequin`) and three polygon detail tiers (`low`, `medium`, `high` — 30 style×detail combinations scaling circumferential slices, Catmull-Rom ring subdivision, and atlas resolution from 64–128px up to 256–512px) with sculpted 3D faces (eyes with sclera/iris/pupil/eyelashes, arched brows, nose, and expression-shaped lips) on all styles and tiers, male/female/fit/fat body morphs, conformant hair and clothing (including swimwear `bikini_top` / `bikini_bottom`), an orthogonal caricature amplifier, procedural texture atlases, and bone-socket equipment support.

#### Scenario: Multi-style multi-tier human generation with sculpted faces and conformant outfits
- **WHEN** humans are generated across all ten styles and all three detail tiers (`low`, `medium`, `high`) with varied `sex`, `build`, `age`, `hair`, `beard`, `expression`, `outfit` (including `bikini_top`/`bikini_bottom`), `from_polity`, and `caricature` (`0.0`–`1.0`) parameters
- **THEN** polygon count increases strictly across `low < medium < high`, every generated asset produces finite normalized skin weights within the 48-bone WebGL2 budget, sculpted 3D facial geometry on all styles and tiers, optional scaled albedo+PBR atlas, working 2-bone IK leg and arm-swing/head-look animation, and valid `hand_r`/`hand_l`/`head`/`back` equipment sockets

