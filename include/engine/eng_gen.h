#ifndef ENG_GEN_H
#define ENG_GEN_H

#include "eng_asset.h"
#include "eng_math.h"
#include "eng_procgen.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ==========================================================================
 * 1. Coordinate-Hashed Seed DAG & Phonotactic Conlang Naming
 * ========================================================================== */
uint64_t eng_seed_derive(uint64_t parent_seed, uint32_t domain_tag, uint64_t index);
uint64_t eng_seed_coord3(uint64_t parent_seed, uint32_t domain_tag, int32_t x, int32_t y, int32_t z);
uint64_t eng_seed_str(uint64_t parent_seed, const char *str);

typedef enum {
    ENG_NAME_PERSON = 0,
    ENG_NAME_PLACE = 1,
    ENG_NAME_POLITY = 2,
    ENG_NAME_RELIGION = 3,
    ENG_NAME_SPECIES = 4,
    ENG_NAME_ARTIFACT = 5
} eng_name_kind_t;

typedef struct {
    uint64_t seed;
    uint8_t onset_count;
    uint8_t vowel_count;
    uint8_t coda_count;
    uint8_t style; /* 0=melodic, 1=guttural, 2=sibilant, 3=clipped */
    char onsets[12][4];
    char vowels[8][4];
    char codas[8][4];
} eng_lang_t;

void eng_gen_language(uint64_t seed, eng_lang_t *out);
void eng_gen_name(const eng_lang_t *lang, uint64_t seed, eng_name_kind_t kind, char *out_buf, size_t cap);

/* ==========================================================================
 * 2. Cosmology: Omniverse -> Multiverse -> Universe -> Galaxy -> Star System
 * ========================================================================== */
typedef struct {
    uint64_t seed;
    int multiverse_count;
    uint64_t multiverse_seeds[8];
    int rift_count;
    int rift_a[8];
    int rift_b[8];
    float rift_stability[8];
} eng_gen_omniverse_t;

typedef struct {
    uint64_t seed;
    int universe_count;
    uint64_t universe_seeds[8];
    int parent_branch[8];     /* -1 for root trunk */
    float divergence_gyr[8];  /* cosmic epoch where branch split */
    float arcane_bias;
} eng_gen_multiverse_t;

typedef struct {
    uint64_t seed;
    float grav_const;       /* 1.0 = Earth G */
    float light_speed;      /* 1.0 = c */
    float metallicity_rate; /* 0.4 .. 1.8 rocky-planet abundance */
    float entropy_rate;     /* 0.5 .. 1.5 */
    float life_bias;        /* 0.0 .. 1.0 */
    float arcane_flux;      /* 0.0 = hard sci-fi/realistic, 1.0 = high fantasy */
    float age_gyr;          /* 4.0 .. 18.0 */
    char name[32];
} eng_gen_universe_t;

typedef enum {
    ENG_GALAXY_SPIRAL = 0,
    ENG_GALAXY_BARRED_SPIRAL = 1,
    ENG_GALAXY_ELLIPTICAL = 2,
    ENG_GALAXY_RING = 3,
    ENG_GALAXY_IRREGULAR = 4
} eng_galaxy_morph_t;

typedef struct {
    uint64_t seed;
    eng_galaxy_morph_t morph;
    int arms;
    float radius_ly;
    float core_radius_ly;
    float metallicity;
    float arcane_flux;
    char name[32];
} eng_gen_galaxy_t;

typedef struct {
    uint64_t seed;
    eng_vec3_t pos_ly;
    uint8_t spectral_class; /* 0=O,1=B,2=A,3=F,4=G,5=K,6=M,7=Giant,8=WD,9=NS,10=BH */
    float mass_solar;
    float luminosity;
    float temp_k;
    eng_vec3_t color_rgb;
    char name[32];
} eng_gen_star_t;

typedef struct {
    int32_t sx, sy, sz;
    float density;
    float nebula_intensity;
    int star_count;
    eng_gen_star_t stars[12];
} eng_gen_sector_t;

typedef struct {
    uint64_t seed;
    float orbit_km;
    float radius_km;
    float mass_lunar;
    float tidal_heat;   /* > 0.35 supports subsurface icy ocean */
    bool subsurface_ocean;
    bool captured;
    char name[32];
} eng_gen_moon_t;

typedef struct {
    uint64_t seed;
    float inner_au;
    float outer_au;
    float density;
    uint8_t composition; /* 0=metallic, 1=silicate, 2=carbonaceous, 3=icy */
} eng_gen_belt_t;

typedef enum {
    ENG_WORLD_ROCKY_BARREN = 0,
    ENG_WORLD_TERRESTRIAL = 1,
    ENG_WORLD_OCEAN = 2,
    ENG_WORLD_DESERT = 3,
    ENG_WORLD_ICE = 4,
    ENG_WORLD_LAVA = 5,
    ENG_WORLD_GAS_GIANT = 6,
    ENG_WORLD_ICE_GIANT = 7
} eng_world_kind_t;

typedef struct {
    uint64_t seed;
    eng_world_kind_t kind;
    float orbit_au;
    float eccentricity;
    float axial_tilt_deg;
    float day_hours;
    float radius_km;
    float mass_earth;
    float gravity_g;
    float atm_pressure;  /* 0 = vacuum, 1.0 = Earth atm */
    float eq_temp_c;
    float surface_temp_c;
    float water_fraction;
    bool has_rings;
    bool habitable;
    int moon_count;
    eng_gen_moon_t moons[4];
    char name[32];
} eng_gen_planet_summary_t;

typedef struct {
    uint64_t seed;
    int star_count;
    eng_gen_star_t stars[2];
    float hz_inner_au;
    float hz_outer_au;
    float frost_line_au;
    int planet_count;
    eng_gen_planet_summary_t planets[10];
    int belt_count;
    eng_gen_belt_t belts[3];
    float arcane_flux;
    char name[32];
} eng_gen_star_system_t;

void eng_gen_omniverse(uint64_t seed, eng_gen_omniverse_t *out);
void eng_gen_multiverse(uint64_t seed, eng_gen_multiverse_t *out);
void eng_gen_universe(uint64_t seed, float arcane_override, eng_gen_universe_t *out);
void eng_gen_galaxy(uint64_t seed, const eng_gen_universe_t *uni_opt, int morph_opt, eng_gen_galaxy_t *out);
void eng_gen_galaxy_sector(const eng_gen_galaxy_t *gal, int32_t sx, int32_t sy, int32_t sz, eng_gen_sector_t *out);
void eng_gen_star_system(uint64_t seed, const eng_gen_universe_t *uni_opt, eng_gen_star_system_t *out);
eng_vec3_t eng_gen_star_color_rgb(float temp_k);

/* ==========================================================================
 * 3. Multi-Fidelity 4-Tier Planetary Geography, Strata & Lazy Chunks
 * ========================================================================== */
typedef enum {
    ENG_PLANET_TIER_FAST = 0,         /* O(1) stateless domain-warped fBm continents */
    ENG_PLANET_TIER_CLIMATIC = 1,     /* Tectonic plates + Hadley/Coriolis winds + rain shadows */
    ENG_PLANET_TIER_HYDROLOGICAL = 2, /* Tier 1 + Priority-Flood + D8 river watersheds & lakes */
    ENG_PLANET_TIER_GEOLOGICAL = 3    /* 4.5-Gyr protoplanet epochs, dynamo, outgassing & erosion */
} eng_planet_tier_t;

typedef enum {
    ENG_BIOME_DEEP_OCEAN = 0,
    ENG_BIOME_SHALLOW_SEA = 1,
    ENG_BIOME_ICE_SHEET = 2,
    ENG_BIOME_TUNDRA = 3,
    ENG_BIOME_TAIGA = 4,
    ENG_BIOME_TEMPERATE_FOREST = 5,
    ENG_BIOME_GRASSLAND = 6,
    ENG_BIOME_DESERT = 7,
    ENG_BIOME_SAVANNA = 8,
    ENG_BIOME_RAINFOREST = 9,
    ENG_BIOME_ALPINE = 10,
    ENG_BIOME_VOLCANIC = 11
} eng_biome_id_t;

typedef enum {
    ENG_ORE_IRON = 1u << 0,
    ENG_ORE_COPPER = 1u << 1,
    ENG_ORE_COAL = 1u << 2,
    ENG_ORE_GOLD = 1u << 3,
    ENG_ORE_OIL = 1u << 4,
    ENG_ORE_CRYSTAL = 1u << 5,
    ENG_ORE_URANIUM = 1u << 6
} eng_ore_flags_t;

typedef struct {
    float elevation_m;  /* negative below sea level */
    float temp_c;
    float rainfall_mm;
    float wind_x;
    float wind_z;
    float river_flux;   /* > 0.25 indicates navigable/major river */
    float fertility;    /* 0..1 */
    eng_biome_id_t biome;
    uint8_t rock_type;  /* 0=sedimentary, 1=basalt, 2=granite, 3=metamorphic */
    uint32_t ore_mask;  /* eng_ore_flags_t bitmask */
    float cave_density; /* 0..1 subterranean cavern probability */
} eng_planet_sample_t;

typedef struct {
    float local_temp_c;
    float sun_elevation_deg;
    float tide_offset_m;
    float wind_speed_ms;
    float rain_intensity; /* 0..1 */
} eng_climate_state_t;

typedef struct {
    float iron_core_frac;
    float magnetic_field;  /* 0..1 dynamo strength */
    float atm_retention;   /* 0..1 after solar-wind stripping */
    float greenhouse_c;    /* greenhouse warming delta C */
    float o2_fraction;     /* 0..0.30 biospheric oxygenation */
    int tectonic_plates;
    int major_craters;
    float erosion_applied;
} eng_planet_geo_report_t;

typedef struct eng_gen_planet_s eng_gen_planet_t;

eng_gen_planet_t *eng_gen_planet_create(uint64_t seed, eng_planet_tier_t tier,
                                        const eng_gen_star_t *star_opt,
                                        const eng_gen_planet_summary_t *summary_opt,
                                        float radius_km, float sea_level_bias);
void eng_gen_planet_destroy(eng_gen_planet_t *p);
eng_planet_tier_t eng_gen_planet_tier(const eng_gen_planet_t *p);
uint64_t eng_gen_planet_seed(const eng_gen_planet_t *p);
eng_planet_geo_report_t eng_gen_planet_geo_report(const eng_gen_planet_t *p);
void eng_gen_planet_sample(const eng_gen_planet_t *p, float lat_deg, float lon_deg, eng_planet_sample_t *out);
void eng_gen_planet_sample_dir(const eng_gen_planet_t *p, eng_vec3_t unit_dir, eng_planet_sample_t *out);
void eng_gen_planet_climate_at(const eng_gen_planet_t *p, float lat_deg, float day_of_year,
                               float hour_of_day, eng_climate_state_t *out);
bool eng_gen_planet_build_chunk(const eng_gen_planet_t *p, int32_t cx, int32_t cz,
                                float chunk_size_m, int grid_res,
                                eng_mesh_data_t *out_mesh, eng_planet_sample_t *out_center_sample);
const char *eng_gen_biome_name(eng_biome_id_t b);

/* ==========================================================================
 * 4. Biologically Accurate & Fantastical Flora, Fauna & Ecosystems
 * ========================================================================== */
typedef struct {
    float gravity_g;
    float star_temp_k;
    float temp_c;
    float moisture;     /* 0..1 */
    float atm_pressure; /* atm */
    float fantasy;      /* 0.0 = strict biology, 1.0 = mythic dragons/sky-whales/crystal flora */
} eng_bio_env_t;

typedef struct {
    uint64_t seed;
    bool is_flora;
    char name[32];
    char diet[20];        /* autotroph, herbivore, omnivore, predator, scavenger, lithovore */
    char integument[16];  /* fur, scales, feathers, chitin, bark, crystal, fungal */
    char harvest_mat[20]; /* hide, bone, wood, fiber, venom, ember_gland, crystal_shard */
    char element[16];     /* none, pyro, cryo, voltaic, caustic, astral */
    eng_animal_archetype_t animal_arch;
    eng_flora_style_t flora_style;
    float mass_kg;
    float height_m;
    float speed_ms;
    float health;
    float wing_span_m;
    float horn_size;
    bool has_wings;
    bool nocturnal;
    bool aquatic;
    bool fantastical;
    eng_vec3_t primary_rgb;
    eng_vec3_t accent_rgb;
} eng_gen_species_t;

eng_bio_env_t eng_bio_env_default(void);
void eng_gen_species(uint64_t seed, bool is_flora, const eng_bio_env_t *env_opt, eng_gen_species_t *out);

/* ==========================================================================
 * 5. Civilization History, Human Behaviour, Dynasties, Religions & Quests
 * ========================================================================== */
#define ENG_HIST_MAX_POLITIES    10
#define ENG_HIST_MAX_SETTLEMENTS 16
#define ENG_HIST_MAX_RELIGIONS   6
#define ENG_HIST_MAX_EVENTS      48
#define ENG_HIST_MAX_QUESTS      12

typedef struct {
    uint64_t seed;
    char name[32];
    char title[16]; /* King, Emperor, Archon, Khan, Doge, Prophet */
    float ambition, honor, empathy, zeal, curiosity;
    int born_year;
    int reign_start;
    bool alive;
} eng_hist_ruler_t;

typedef struct {
    uint64_t seed;
    char name[32];
    char gov_type[20]; /* tribe, kingdom, empire, republic, theocracy, federation */
    eng_lang_t lang;
    eng_hist_ruler_t ruler;
    eng_vec3_t banner_primary;
    eng_vec3_t banner_accent;
    uint8_t heraldry_charge; /* 0=lion,1=eagle,2=crown,3=sun,4=sword,5=star,6=tree,7=dragon */
    int religion_id;
    int capital_settlement;
    int treasury;
    int army;
    int tech_era; /* 0=primitive,1=medieval,2=gunpowder,3=modern,4=sci_fi */
    bool active;
} eng_hist_polity_t;

typedef struct {
    uint64_t seed;
    char name[32];
    int polity_id;
    float lat_deg, lon_deg;
    int population;
    uint8_t tier; /* 0=camp,1=village,2=walled_town,3=castle_town,4=city,5=spaceport */
    bool ruined;
    bool coastal;
    bool on_river;
    uint32_t ore_mask;
    int road_links[4];
    int road_count;
} eng_hist_settlement_t;

typedef struct {
    uint64_t seed;
    char name[32];
    char tenet[20]; /* martial, mercantile, ascetic, scholarly, ecological, mystic */
    char myth_origin[48];
    int founder_polity;
    int schism_from; /* -1 if original */
    int holy_settlement;
} eng_hist_religion_t;

typedef struct {
    int year;
    uint8_t kind; /* 0=founded,1=coronation,2=war,3=treaty,4=coup,5=schism,6=golden_age,7=ruin,8=relic */
    int polity_a;
    int polity_b;
    int settlement_id;
    char summary[96];
} eng_hist_event_t;

typedef struct {
    uint64_t seed;
    char title[48];
    char kind[16]; /* recover_relic, slay_beast, end_feud, explore_ruin, deliver_cargo */
    int target_settlement;
    int reward_gold;
    char summary[112];
} eng_hist_quest_t;

typedef struct {
    uint64_t seed;
    int years_simulated;
    int polity_count;
    eng_hist_polity_t polities[ENG_HIST_MAX_POLITIES];
    int settlement_count;
    eng_hist_settlement_t settlements[ENG_HIST_MAX_SETTLEMENTS];
    int religion_count;
    eng_hist_religion_t religions[ENG_HIST_MAX_RELIGIONS];
    int event_count;
    eng_hist_event_t events[ENG_HIST_MAX_EVENTS];
    int quest_count;
    eng_hist_quest_t quests[ENG_HIST_MAX_QUESTS];
} eng_gen_history_t;

void eng_gen_history_simulate(uint64_t seed, const eng_gen_planet_t *planet_opt,
                              int years, int max_polities, eng_gen_history_t *out);

/* ==========================================================================
 * 6. Walkable Buildings, Settlements & Vehicles (BFS-Verified Interiors)
 * ========================================================================== */
#define ENG_BLDG_MAX_ROOMS  24
#define ENG_BLDG_MAX_DOORS  32
#define ENG_BLDG_MAX_PROPS  48
#define ENG_BLDG_MAX_LIGHTS 12

typedef struct {
    int floor;
    float x, y, z;
    float w, h, d;
    char role[20]; /* foyer, great_hall, kitchen, bedroom, armory, bridge, reactor, dungeon, cell */
} eng_gen_room_t;

typedef struct {
    int floor;
    int room_a; /* -1 = exterior entrance */
    int room_b;
    float x, y, z;
    float width, height;
    bool axis_x; /* true = spans X (facing +/-Z), false = spans Z (facing +/-X) */
} eng_gen_door_t;

typedef struct {
    int floor;
    float x, y, z;
    float sx, sy, sz;
    char kind[20]; /* table, bed, hearth, anvil, altar, console, crate, throne, reactor_core */
    eng_vec3_t color;
} eng_gen_prop_t;

typedef struct {
    float x, y, z;
    eng_vec3_t color;
    float range;
} eng_gen_light_slot_t;

typedef struct {
    uint64_t seed;
    char kind[24]; /* cottage, tavern, smithy, temple, watchtower, manor, castle, bunker, skyscraper, space_station */
    bool prefer_pocket;
    int floors;
    float width, height, depth;
    eng_vec3_t wall_rgb;
    eng_vec3_t roof_rgb;
    eng_vec3_t floor_rgb;
    int room_count;
    eng_gen_room_t rooms[ENG_BLDG_MAX_ROOMS];
    int door_count;
    eng_gen_door_t doors[ENG_BLDG_MAX_DOORS];
    int prop_count;
    eng_gen_prop_t props[ENG_BLDG_MAX_PROPS];
    int light_count;
    eng_gen_light_slot_t lights[ENG_BLDG_MAX_LIGHTS];
    bool all_rooms_reachable;
} eng_gen_building_t;

typedef struct {
    float x, z, yaw_deg;
    float w, d;
    char building_kind[24];
    uint64_t seed;
} eng_gen_lot_t;

typedef struct {
    uint64_t seed;
    char kind[20]; /* camp, village, walled_town, castle_town, city, spaceport */
    float radius_m;
    bool has_walls;
    float wall_height_m;
    int lot_count;
    eng_gen_lot_t lots[24];
} eng_gen_settlement_t;

typedef struct {
    uint64_t seed;
    char kind[20];      /* cart, car, truck, train, sailing_ship, submarine, prop_plane, vtol, mech, spaceship */
    char role[16];      /* civilian, cargo, explorer, warship */
    float length, width, height;
    float mass_kg;
    float density_kgm3; /* < 1000 floats on water! */
    float max_speed_ms;
    float thrust_n;
    bool has_wings;
    bool has_wheels;
    bool has_sails;
    bool space_capable;
    bool submersible;
    bool walkable_interior;
    eng_vec3_t primary_rgb;
    eng_vec3_t accent_rgb;
    eng_gen_building_t interior; /* walkable cabin/decks with BFS-verified bays! */
} eng_gen_vehicle_t;

void eng_gen_building_plan(uint64_t seed, const char *kind, eng_gen_building_t *out);
void eng_gen_settlement_plan(uint64_t seed, const char *kind, eng_gen_settlement_t *out);
void eng_gen_vehicle_plan(uint64_t seed, const char *kind, eng_gen_vehicle_t *out);

/* ==========================================================================
 * 7. Weapons (4 Genres), Layered Armor, Utilities, Magic & Property Crafting
 * ========================================================================== */
typedef enum {
    ENG_GENRE_FANTASY = 0,
    ENG_GENRE_MAKESHIFT = 1,
    ENG_GENRE_CONTEMPORARY = 2,
    ENG_GENRE_SCI_FI = 3
} eng_item_genre_t;

typedef struct {
    char name[20];
    float density;      /* kg/m^3 */
    float hardness;     /* 0..1 */
    float toughness;    /* 0..1 */
    float conductivity; /* 0..1 */
    float thermal_res;  /* 0..1 */
    float magic_aff;    /* 0..1 */
    float value_mult;
    eng_vec3_t color_rgb;
    float metallic;
    float roughness;
} eng_craft_mat_t;

typedef struct {
    uint64_t seed;
    eng_item_genre_t genre;
    char kind[24];
    char name[48];
    char material[20];
    char enchant_name[32];
    char enchant_element[16]; /* none, pyro, cryo, voltaic, caustic, astral */
    bool is_ranged;
    bool is_energy;
    float mass_kg;
    float length_m;
    float damage_physical;
    float damage_elemental;
    float fire_rate_hz;     /* swings/sec or shots/sec */
    float proj_speed_ms;
    float range_m;
    float recoil;
    float spread_deg;
    float durability;
    float jam_chance;       /* non-zero on makeshift weapons */
    int mag_size;
    int rarity;             /* 0=common..4=legendary */
    int value_gold;
    eng_vec3_t primary_rgb;
    eng_vec3_t accent_rgb;
    float metallic;
} eng_gen_weapon_t;

typedef struct {
    uint64_t seed;
    eng_item_genre_t genre;
    char kind[24];
    char slot[16]; /* head, torso, arms, legs, back, shield, full_suit */
    char name[48];
    char material[20];
    float mass_kg;
    /* 8-channel damage mitigation [0..0.92]: slash, pierce, blunt, ballistic, thermal, cryo, electric, caustic */
    float resist[8];
    float thermal_insulation; /* 0..1 */
    float waterproof;         /* 0..1 */
    float o2_supply_sec;      /* > 0 for EVA/scuba suits */
    float speed_mult;         /* < 1 heavy encumbrance, > 1 powered exo */
    float durability;
    int rarity;
    int value_gold;
    eng_vec3_t primary_rgb;
    eng_vec3_t accent_rgb;
} eng_gen_armor_t;

typedef struct {
    uint64_t seed;
    eng_item_genre_t genre;
    char kind[24]; /* torch, lantern, grappling_hook, lockpick, medkit, potion, trap, scanner, jetpack, grenade, repair_kit */
    char name[48];
    char effect[20]; /* light, grapple, unlock, heal, boost, snare, scan, fly, blast, repair */
    float power;
    float range_m;
    float duration_sec;
    int charges;
    float mass_kg;
    int value_gold;
    eng_vec3_t color_rgb;
} eng_gen_utility_t;

typedef struct {
    uint64_t seed;
    char name[32];
    char resource[20]; /* mana, stamina_heat, reagents, runic_charge */
    char dominant_essence[16];
    float arcane_flux;
    float overload_risk;
} eng_gen_magic_sys_t;

typedef struct {
    uint64_t seed;
    char name[48];
    char delivery[16]; /* self_aura, touch, bolt, orb, beam, cone, sigil, nova, blink */
    char essence[16];  /* pyro, cryo, voltaic, caustic, kinetic, geo, verdant, lumina, astral */
    int mod_count;
    char mods[3][20];  /* homing, ricochet, chain_arc, split_volley, piercing, lingering, siphon, delayed_blast */
    float power;
    float radius_m;
    float range_m;
    float duration_sec;
    float cost;
    float cooldown_sec;
    float overload_risk;
    eng_vec3_t color_rgb;
    float synth_freq_hz;
} eng_gen_spell_t;

typedef struct {
    int part_count;
    char part_names[4][24];
    int part_qty[4];
} eng_gen_salvage_t;

typedef struct {
    int weapon_count;
    eng_gen_weapon_t weapons[2];
    int armor_count;
    eng_gen_armor_t armors[2];
    int utility_count;
    eng_gen_utility_t utilities[3];
    int gold;
} eng_gen_loot_t;

bool eng_gen_find_material(const char *name, eng_craft_mat_t *out);
void eng_gen_weapon(uint64_t seed, const char *kind_opt, int genre_opt,
                    const char *mat_opt, float enchant_chance, eng_gen_weapon_t *out);
bool eng_gen_weapon_build_mesh(const eng_gen_weapon_t *w, eng_mesh_data_t *out_mesh);
void eng_gen_armor(uint64_t seed, const char *kind_opt, int genre_opt,
                   const char *mat_opt, eng_gen_armor_t *out);
void eng_gen_utility(uint64_t seed, const char *kind_opt, int genre_opt, eng_gen_utility_t *out);
void eng_gen_magic_system(uint64_t seed, float arcane_flux, eng_gen_magic_sys_t *out);
void eng_gen_spell(uint64_t seed, const eng_gen_magic_sys_t *ms_opt,
                   const char *delivery_opt, const char *essence_opt, eng_gen_spell_t *out);
void eng_gen_craft_weapon(uint64_t seed, const char *kind, const char *primary_mat,
                          const char *secondary_mat, int station_tier, eng_gen_weapon_t *out);
void eng_gen_salvage_weapon(uint64_t seed, const eng_gen_weapon_t *w, float tool_quality, eng_gen_salvage_t *out);
float eng_gen_economy_price(float base_value, float scarcity, float war_factor, float distance_factor);
void eng_gen_loot_roll(uint64_t seed, const char *container_kind, int danger_tier,
                       int genre_opt, eng_gen_loot_t *out);

#ifdef __cplusplus
}
#endif

#endif /* ENG_GEN_H */
