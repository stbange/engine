#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include "engine/engine.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 1. Seed DAG & Phonotactic Conlangs */
static void test_seed_dag_and_conlangs(void) {
    uint64_t a = eng_seed_derive(42ull, 0x504C4E54u, 7ull);
    uint64_t b = eng_seed_derive(42ull, 0x504C4E54u, 7ull);
    uint64_t c = eng_seed_derive(42ull, 0x504C4E54u, 8ull);
    assert(a == b && a != c && a != 0ull);
    assert(eng_seed_coord3(42ull, 1u, -5, 0, 12) == eng_seed_coord3(42ull, 1u, -5, 0, 12));
    assert(eng_seed_coord3(42ull, 1u, -5, 0, 12) != eng_seed_coord3(42ull, 1u, -5, 0, 13));
    assert(eng_seed_str(42ull, "alpha") == eng_seed_str(42ull, "alpha"));
    assert(eng_seed_str(42ull, "alpha") != eng_seed_str(42ull, "beta"));
    assert(eng_seed_str(42ull, NULL) != 0ull);

    for (uint64_t s = 1; s <= 16; s++) {
        eng_lang_t lang;
        eng_gen_language(s * 17ull, &lang);
        assert(lang.onset_count > 0 && lang.vowel_count > 0 && lang.coda_count > 0);
        for (int k = 0; k <= 5; k++) {
            char buf[64] = {0};
            eng_gen_name(&lang, s * 100ull + (uint64_t)k, (eng_name_kind_t)k, buf, sizeof(buf));
            assert(buf[0] >= 'A' && buf[0] <= 'Z');
        }
    }
    char fallback[32] = {0};
    eng_gen_name(NULL, 99ull, ENG_NAME_PLACE, fallback, sizeof(fallback));
    assert(strlen(fallback) >= 3);
    eng_gen_name(NULL, 99ull, ENG_NAME_PLACE, NULL, 0);
    eng_gen_language(1ull, NULL);
}

/* 2. Omniverse -> Multiverse -> Universe -> Galaxy -> Sectors -> Star Systems */
static void test_cosmology_hierarchy(void) {
    eng_gen_omniverse_t om;
    eng_gen_omniverse(42ull, &om);
    assert(om.multiverse_count >= 2 && om.rift_count >= 1);
    eng_gen_omniverse(0ull, NULL);

    eng_gen_multiverse_t mv;
    eng_gen_multiverse(om.multiverse_seeds[0], &mv);
    assert(mv.universe_count >= 3 && mv.parent_branch[0] == -1);
    eng_gen_multiverse(0ull, NULL);

    eng_gen_universe_t uni_sf, uni_fan, uni_auto;
    eng_gen_universe(mv.universe_seeds[0], 0.0f, &uni_sf);
    eng_gen_universe(mv.universe_seeds[1], 0.95f, &uni_fan);
    eng_gen_universe(mv.universe_seeds[2], -1.0f, &uni_auto);
    assert(uni_sf.arcane_flux == 0.0f && uni_fan.arcane_flux > 0.9f && uni_auto.name[0] != '\0');
    eng_gen_universe(0ull, -1.0f, NULL);

    for (int m = -1; m < 5; m++) {
        eng_gen_galaxy_t gal;
        eng_gen_galaxy(1000ull + (uint64_t)(m + 2), (m >= 0) ? &uni_auto : NULL, m, &gal);
        assert(gal.radius_ly > 1000.0f);
        eng_gen_sector_t sec_core, sec_arm, sec_rim;
        eng_gen_galaxy_sector(&gal, 0, 0, 0, &sec_core);
        eng_gen_galaxy_sector(&gal, 2, 0, -1, &sec_arm);
        eng_gen_galaxy_sector(&gal, 25, 4, 25, &sec_rim);
        if (gal.morph == ENG_GALAXY_RING) {
            assert(sec_rim.density >= sec_core.density);
        } else {
            assert(sec_core.density >= sec_rim.density);
        }
        assert(sec_core.star_count >= 1);
    }
    eng_gen_galaxy(1ull, NULL, 0, NULL);
    eng_gen_sector_t sec_def;
    eng_gen_galaxy_sector(NULL, 0, 0, 0, &sec_def);
    assert(sec_def.star_count >= 1);
    eng_gen_galaxy_sector(NULL, 0, 0, 0, NULL);

    /* Sweep 28 star systems to hit binary stars, spectral classes, belts, rings & icy tidal moons */
    int total_planets = 0, total_belts = 0, total_moons = 0, binaries = 0;
    for (uint64_t s = 1; s <= 28; s++) {
        eng_gen_star_system_t sys;
        eng_gen_star_system(s * 9137ull, (s & 1u) ? &uni_auto : NULL, &sys);
        assert(sys.star_count >= 1 && sys.planet_count >= 2);
        assert(sys.hz_outer_au > sys.hz_inner_au && sys.frost_line_au > 0.0f);
        if (sys.star_count == 2) binaries++;
        total_planets += sys.planet_count;
        total_belts += sys.belt_count;
        for (int p = 0; p < sys.planet_count; p++) total_moons += sys.planets[p].moon_count;
    }
    assert(total_planets > 80 && total_belts >= 15 && total_moons >= 20 && binaries >= 1);
    eng_gen_star_system(1ull, NULL, NULL);

    eng_vec3_t cool = eng_gen_star_color_rgb(2600.0f);
    eng_vec3_t sun  = eng_gen_star_color_rgb(5800.0f);
    eng_vec3_t hot  = eng_gen_star_color_rgb(24000.0f);
    assert(cool.x > cool.z && hot.z >= hot.x && sun.y > 0.7f);
}

/* 3. 4-Tier Planetary Geography, Subterranean Strata, Seasonal Climate & Seamless Lazy Chunks */
static void test_planetary_tiers_and_chunks(void) {
    eng_gen_star_system_t sys;
    eng_gen_star_system(4242ull, NULL, &sys);

    for (int t = 0; t <= 3; t++) {
        eng_gen_planet_t *p = eng_gen_planet_create(
            777ull + (uint64_t)t, (eng_planet_tier_t)t,
            (t == 3) ? &sys.stars[0] : NULL,
            (t == 3 && sys.planet_count > 0) ? &sys.planets[0] : NULL,
            6371.0f, 0.0f);
        assert(p != NULL);
        assert(eng_gen_planet_tier(p) == (eng_planet_tier_t)t);
        assert(eng_gen_planet_seed(p) == 777ull + (uint64_t)t);

        eng_planet_geo_report_t rep = eng_gen_planet_geo_report(p);
        if (t >= 1) assert(rep.tectonic_plates >= 6);
        if (t == 3) assert(rep.erosion_applied > 0.0f && rep.iron_core_frac > 0.1f && rep.major_craters >= 1);

        int land_pts = 0, water_pts = 0;
        for (int la = -80; la <= 80; la += 20) {
            for (int lo = -160; lo <= 160; lo += 40) {
                eng_planet_sample_t s;
                eng_gen_planet_sample(p, (float)la, (float)lo, &s);
                if (s.elevation_m >= 0.0f) land_pts++;
                else water_pts++;
                assert(eng_gen_biome_name(s.biome) != NULL);
            }
        }
        assert(land_pts > 0 && water_pts > 0);

        eng_planet_sample_t sd;
        eng_gen_planet_sample_dir(p, eng_v3(0.3f, 0.5f, 0.8f), &sd);
        assert(sd.temp_c > -200.0f && sd.temp_c < 500.0f);

        eng_climate_state_t cs_sum, cs_win;
        eng_gen_planet_climate_at(p, 45.0f, 172.0f, 13.0f, &cs_sum);
        eng_gen_planet_climate_at(p, 45.0f, 355.0f, 2.0f, &cs_win);
        assert(cs_sum.local_temp_c > cs_win.local_temp_c);

        /* Verify adjacent chunks (0,0) and (1,0) stitch seamlessly along shared border! */
        eng_mesh_data_t m0, m1;
        eng_planet_sample_t c0, c1;
        int gres = 8;
        assert(eng_gen_planet_build_chunk(p, 0, 0, 24.0f, gres, &m0, &c0));
        assert(eng_gen_planet_build_chunk(p, 1, 0, 24.0f, gres, &m1, &c1));
        assert(m0.vert_count == (size_t)((gres + 1) * (gres + 1)));
        for (int z = 0; z <= gres; z++) {
            float y_east = m0.verts[z * (gres + 1) + gres].pos[1];
            float y_west = m1.verts[z * (gres + 1) + 0].pos[1];
            assert(fabsf(y_east - y_west) < 1e-4f);
        }
        eng_mesh_data_free(&m0);
        eng_mesh_data_free(&m1);
        eng_gen_planet_destroy(p);
    }

    /* Null & fallback coverage */
    assert(eng_gen_planet_tier(NULL) == ENG_PLANET_TIER_FAST);
    assert(eng_gen_planet_seed(NULL) == 0ull);
    assert(eng_gen_planet_geo_report(NULL).tectonic_plates == 0);
    eng_planet_sample_t ns;
    eng_gen_planet_sample(NULL, 0.0f, 0.0f, &ns);
    eng_climate_state_t nc;
    eng_gen_planet_climate_at(NULL, 0.0f, 100.0f, 12.0f, &nc);
    assert(!eng_gen_planet_build_chunk(NULL, 0, 0, 24.0f, 8, NULL, NULL));
    for (int b = 0; b <= 13; b++) assert(eng_gen_biome_name((eng_biome_id_t)b) != NULL);
}

/* 4. Realistic & Fantastical Flora/Fauna + Extended Procgen Meshes */
static void test_species_and_procgen_ext(void) {
    eng_bio_env_t envs[4] = {
        { 1.0f, 5800.0f, 18.0f, 0.7f, 1.0f, 0.0f },  /* Earth temperate */
        { 0.4f, 3400.0f, 36.0f, 0.1f, 0.8f, 0.0f },  /* Low-G hot arid red-dwarf */
        { 1.8f, 8200.0f, -15.0f, 0.9f, 1.4f, 0.0f }, /* High-G frozen blue-star */
        { 0.9f, 5800.0f, 20.0f, 0.8f, 1.0f, 1.0f },  /* High-fantasy */
    };
    int fantasy_winged = 0;
    for (int e = 0; e < 4; e++) {
        for (uint64_t s = 1; s <= 10; s++) {
            eng_gen_species_t flora, fauna;
            eng_gen_species(s * 31ull + (uint64_t)e, true, &envs[e], &flora);
            eng_gen_species(s * 53ull + (uint64_t)e, false, &envs[e], &fauna);
            assert(flora.is_flora && flora.height_m > 0.3f && flora.name[0] != '\0');
            assert(!fauna.is_flora && fauna.mass_kg > 0.1f && fauna.health > 1.0f);
            if (e == 3 && fauna.has_wings) fantasy_winged++;
        }
    }
    assert(fantasy_winged >= 1);
    eng_gen_species(1ull, false, NULL, NULL);

    /* All 6 flora silhouettes */
    for (int st = 0; st < 6; st++) {
        eng_mesh_data_t md;
        eng_procgen_flora_mesh(42ull + (uint64_t)st, (eng_flora_style_t)st, 3.6f, 0.24f, eng_v3(0.25f, 0.6f, 0.3f), &md);
        assert(md.vert_count > 12 && md.idx_count > 18);
        eng_mesh_data_free(&md);
    }

    /* Extended rigged animal with wings, horns, custom colors across archetypes */
    eng_animal_traits_t tr = {
        .scale = 1.4f, .has_wings = true, .wing_span_mult = 1.3f,
        .horn_size = 0.8f, .tail_mult = 1.2f, .custom_colors = true,
        .primary_rgb = {0.75f, 0.18f, 0.12f}, .accent_rgb = {0.95f, 0.82f, 0.25f}
    };
    for (int a = 0; a < 6; a++) {
        eng_animal_asset_t asset;
        assert(eng_procgen_animal_ext(77ull + (uint64_t)a, (eng_animal_archetype_t)a, &tr, &asset));
        assert(asset.mesh.vert_count > 12);
        eng_mesh_data_free(&asset.mesh);
    }
}

/* 5. Civilization & History Simulator */
static void test_civilization_history(void) {
    eng_gen_planet_t *pl = eng_gen_planet_create(2026ull, ENG_PLANET_TIER_HYDROLOGICAL, NULL, NULL, 6371.0f, 0.0f);
    assert(pl != NULL);

    eng_gen_history_t *h1 = (eng_gen_history_t *)calloc(1, sizeof(eng_gen_history_t));
    eng_gen_history_t *h2 = (eng_gen_history_t *)calloc(1, sizeof(eng_gen_history_t));
    assert(h1 && h2);

    eng_gen_history_simulate(555ull, pl, 600, 8, h1);
    eng_gen_history_simulate(999ull, NULL, 500, 6, h2);
    assert(h1->polity_count >= 4 && h1->settlement_count >= 8 && h1->religion_count >= 2);
    assert(h1->event_count >= 8 && h1->quest_count >= 4);
    assert(h2->polity_count >= 4 && h2->settlement_count >= 6 && h2->event_count >= 6);
    eng_gen_history_simulate(1ull, NULL, 100, 2, NULL);

    free(h1);
    free(h2);
    eng_gen_planet_destroy(pl);
}

/* 6. Buildings, Settlements, Vehicles, Weapons, Armor, Utilities, Magic, Crafting & Economy */
static void test_arch_vehicles_and_gear(void) {
    static const char *const k_blds[10] = {
        "cottage", "tavern", "smithy", "temple", "watchtower",
        "manor", "castle", "bunker", "skyscraper", "space_station"
    };
    for (int i = 0; i < 10; i++) {
        eng_gen_building_t b;
        eng_gen_building_plan(100ull + (uint64_t)i, k_blds[i], &b);
        assert(b.all_rooms_reachable && b.room_count >= 1 && b.door_count >= 1 && b.prop_count >= 1 && b.light_count >= 1);
    }
    eng_gen_building_plan(1ull, NULL, NULL);

    static const char *const k_sets[6] = { "camp", "village", "walled_town", "castle_town", "city", "spaceport" };
    for (int i = 0; i < 6; i++) {
        eng_gen_settlement_t st;
        eng_gen_settlement_plan(200ull + (uint64_t)i, k_sets[i], &st);
        assert(st.lot_count >= 3 && st.radius_m > 8.0f);
    }
    eng_gen_settlement_plan(1ull, NULL, NULL);

    static const char *const k_vehs[10] = {
        "cart", "car", "truck", "train", "sailing_ship",
        "submarine", "prop_plane", "vtol", "mech", "spaceship"
    };
    for (int i = 0; i < 10; i++) {
        eng_gen_vehicle_t v;
        eng_gen_vehicle_plan(300ull + (uint64_t)i, k_vehs[i], &v);
        assert(v.length > 2.0f && v.mass_kg > 100.0f && v.max_speed_ms > 2.0f);
        if (strcmp(k_vehs[i], "sailing_ship") == 0) assert(v.density_kgm3 < 1000.0f && v.has_sails);
        if (strcmp(k_vehs[i], "spaceship") == 0) assert(v.space_capable && v.walkable_interior && v.interior.all_rooms_reachable);
    }
    eng_gen_vehicle_plan(1ull, NULL, NULL);

    /* Materials */
    eng_craft_mat_t mt, fb;
    assert(eng_gen_find_material("mithril", &mt) && mt.magic_aff > 0.7f);
    assert(!eng_gen_find_material("nonexistent_mat", &fb));
    assert(!eng_gen_find_material(NULL, NULL));

    /* Weapons across all 4 genres + composite 3D weapon mesh builder */
    static const char *const k_weaps[12] = {
        "sword", "axe", "bow", "staff", "pipe_shotgun", "scrap_cleaver",
        "molotov", "pistol", "rifle", "sniper", "plasma_rifle", "laser_blade"
    };
    for (int i = 0; i < 12; i++) {
        eng_gen_weapon_t w;
        eng_gen_weapon(400ull + (uint64_t)i, k_weaps[i], -1, (i == 0) ? "titanium" : NULL, (i % 2 == 0) ? 1.0f : 0.0f, &w);
        assert(w.damage_physical > 0.0f && w.mass_kg > 0.1f && w.value_gold > 0);
        eng_mesh_data_t wm;
        assert(eng_gen_weapon_build_mesh(&w, &wm) && wm.vert_count > 16 && wm.idx_count > 24);
        eng_mesh_data_free(&wm);
    }
    for (int g = 0; g < 4; g++) {
        eng_gen_weapon_t w;
        eng_gen_weapon(500ull + (uint64_t)g, NULL, g, NULL, 0.5f, &w);
        assert(w.genre == (eng_item_genre_t)g);
    }
    eng_gen_weapon(1ull, NULL, -1, NULL, 0.0f, NULL);
    assert(!eng_gen_weapon_build_mesh(NULL, NULL));

    /* Armor across all 4 genres + EVA & powered exosuit */
    static const char *const k_arms[8] = {
        "plate_cuirass", "leather_jerkin", "helm", "shield",
        "scrap_vest", "kevlar_vest", "eva_suit", "powered_exo"
    };
    for (int i = 0; i < 8; i++) {
        eng_gen_armor_t a;
        eng_gen_armor(600ull + (uint64_t)i, k_arms[i], -1, NULL, &a);
        assert(a.mass_kg > 0.5f && a.value_gold > 0);
        for (int ch = 0; ch < 8; ch++) assert(a.resist[ch] >= 0.0f && a.resist[ch] <= 0.93f);
        if (strcmp(k_arms[i], "eva_suit") == 0) assert(a.o2_supply_sec > 300.0f && a.waterproof > 0.9f);
        if (strcmp(k_arms[i], "powered_exo") == 0) assert(a.speed_mult > 1.0f);
    }
    for (int g = 0; g < 4; g++) {
        eng_gen_armor_t a;
        eng_gen_armor(650ull + (uint64_t)g, NULL, g, NULL, &a);
        assert(a.genre == (eng_item_genre_t)g);
    }
    eng_gen_armor(1ull, NULL, -1, NULL, NULL);

    /* Utilities */
    static const char *const k_uts[11] = {
        "torch", "lantern", "grappling_hook", "lockpick", "medkit",
        "potion", "trap", "scanner", "jetpack", "grenade", "repair_kit"
    };
    for (int i = 0; i < 11; i++) {
        eng_gen_utility_t u;
        eng_gen_utility(700ull + (uint64_t)i, k_uts[i], i % 4, &u);
        assert(u.charges >= 1 && u.value_gold > 0 && u.effect[0] != '\0');
    }
    for (int g = 0; g < 4; g++) {
        eng_gen_utility_t u;
        eng_gen_utility(750ull + (uint64_t)g, NULL, g, &u);
        assert(u.genre == (eng_item_genre_t)g);
    }
    eng_gen_utility(1ull, NULL, -1, NULL);

    /* Magic system & combinatorial spells */
    eng_gen_magic_sys_t ms_lo, ms_hi;
    eng_gen_magic_system(801ull, 0.2f, &ms_lo);
    eng_gen_magic_system(802ull, 0.95f, &ms_hi);
    assert(ms_hi.arcane_flux > ms_lo.arcane_flux && ms_hi.name[0] != '\0');
    static const char *const k_del[9] = { "self_aura", "touch", "bolt", "orb", "beam", "cone", "sigil", "nova", "blink" };
    static const char *const k_ess[9] = { "pyro", "cryo", "voltaic", "caustic", "kinetic", "geo", "verdant", "lumina", "astral" };
    for (int i = 0; i < 9; i++) {
        eng_gen_spell_t sp;
        eng_gen_spell(810ull + (uint64_t)i, (i & 1) ? &ms_hi : NULL, k_del[i], k_ess[i], &sp);
        assert(sp.power > 0.0f && sp.mod_count >= 0 && sp.mod_count <= 3 && sp.synth_freq_hz > 80.0f);
    }
    eng_gen_magic_system(1ull, -1.0f, NULL);
    eng_gen_spell(1ull, NULL, NULL, NULL, NULL);

    /* Property crafting, salvage, economy & loot */
    eng_gen_weapon_t cw;
    for (int st = 0; st <= 3; st++) {
        eng_gen_craft_weapon(900ull + (uint64_t)st, "sword", "mithril", "leather", st, &cw);
        assert(cw.damage_physical > 10.0f && strcmp(cw.material, "mythril") == 0);
    }
    eng_gen_salvage_t sv;
    eng_gen_salvage_weapon(902ull, &cw, 1.0f, &sv);
    assert(sv.part_count >= 2 && strcmp(sv.part_names[0], "mythril") == 0);
    eng_gen_weapon_t rw;
    eng_gen_weapon(903ull, "plasma_rifle", ENG_GENRE_SCI_FI, "titanium", 0.0f, &rw);
    eng_gen_salvage_weapon(904ull, &rw, 1.0f, &sv);
    assert(sv.part_count >= 2);
    eng_gen_craft_weapon(1ull, NULL, NULL, NULL, 1, NULL);
    eng_gen_salvage_weapon(1ull, NULL, 1.0f, NULL);

    float p_surplus = eng_gen_economy_price(100.0f, 0.5f, 0.0f, 0.0f);
    float p_war     = eng_gen_economy_price(100.0f, 1.8f, 1.0f, 1.5f);
    assert(p_war > p_surplus * 4.0f);

    static const char *const k_ctx[4] = { "chest", "armory", "merchant", "ruin" };
    for (int i = 0; i < 4; i++) {
        eng_gen_loot_t lt;
        eng_gen_loot_roll(950ull + (uint64_t)i, k_ctx[i], i + 1, i, &lt);
        assert(lt.gold > 0 && lt.weapon_count >= 1 && lt.utility_count >= 1);
        if (i >= 1) assert(lt.armor_count >= 1);
    }
    eng_gen_loot_roll(1ull, NULL, 1, -1, NULL);
}

/* 7. Full Lua eng.gen.* C bindings + lua/eng/gen.lua coverage (with lua_coverage.info!) */
static void test_lua_gen_bindings_and_stdlib(void) {
    eng_runtime_cfg_t cfg = eng_runtime_default_cfg();
    cfg.repo_root = ENG_SOURCE_DIR;
    cfg.headless = true;
    cfg.lua_cov_out_path = ENG_BINARY_DIR "/lua_coverage.info";

    eng_runtime_t *rt = eng_runtime_create(&cfg);
    assert(rt != NULL);

    const char *script =
        "local s1 = eng.gen.seed_derive(42, 'planet', 1)\n"
        "local s2 = eng.gen.seed_derive(42, 7, 1)\n"
        "local sc = eng.gen.seed_coord(42, 'chunk', 3, 0, -2)\n"
        "local sc2 = eng.gen.seed_coord(42, 9, 3, 0, -2)\n"
        "assert(s1 > 0 and s2 > 0 and sc > 0 and sc2 > 0)\n"
        "for _, nk in ipairs({'person','place','polity','religion','species','artifact'}) do\n"
        "  assert(#eng.gen.name(42, nk, 77) >= 2)\n"
        "end\n"
        "local om = eng.gen.omniverse({ seed = 42 })\n"
        "local mv = eng.gen.multiverse(om.multiverses[1])\n"
        "local u1 = eng.gen.universe(mv.universes[1].seed, 0.8)\n"
        "local u2 = eng.gen.universe({ seed = 9, arcane_flux = 0.1 })\n"
        "assert(u1.arcane_flux > u2.arcane_flux)\n"
        "local g1 = eng.gen.galaxy({ seed = u1.seed, type = 'barred_spiral' })\n"
        "local g2 = eng.gen.galaxy({ seed = u1.seed, type = 'elliptical' })\n"
        "local g3 = eng.gen.galaxy({ seed = u1.seed, type = 'ring' })\n"
        "local g4 = eng.gen.galaxy({ seed = u1.seed, type = 'irregular' })\n"
        "local sec = eng.gen.galaxy_sector(g1, 1, 0, -1)\n"
        "assert(g2.type == 'elliptical' and g3.type == 'ring' and g4.type == 'irregular' and #sec.stars >= 1)\n"
        "local sys = eng.gen.star_system(sec.stars[1].seed)\n"
        "assert(#sys.planets >= 2)\n"
        "local pf = eng.gen.planet({ seed = 11, tier = 'fast' })\n"
        "local pc = eng.gen.planet({ seed = 12, tier = 'climatic' })\n"
        "local ph = eng.gen.planet({ seed = 13, tier = 2 })\n"
        "local pg = eng.gen.planet({ seed = 14, tier = 'geological', radius_km = 6500, sea_level_bias = 0.02 })\n"
        "assert(pf.tier == 0 and pc.tier == 1 and ph.tier == 2 and pg.tier == 3)\n"
        "assert(eng.gen.planet_sample(pg, 20, 40) ~= nil)\n"
        "assert(eng.gen.planet_sample(99, 0, 0) == nil)\n"
        "assert(eng.gen.planet_climate(pg.id, 30, 120, 14).temp_c ~= nil)\n"
        "assert(eng.gen.planet_chunk(99, 0, 0) == nil)\n"
        "local streamer = eng.gen.chunk_streamer(eng, pg, { chunk_size = 20, radius = 1, grid_res = 6 })\n"
        "local c1, a1 = streamer:update(0, 0)\n"
        "assert(c1 == 9 and #a1 == 9)\n"
        "local c2 = streamer:update(120, 120)\n"
        "assert(c2 == 9)\n"
        "streamer:clear()\n"
        "local hist = eng.gen.history({ seed = 33, planet = pg, years = 300, polities = 4 })\n"
        "assert(#hist.polities >= 2 and #hist.settlements >= 4)\n"
        "local her = eng.gen.heraldry(hist.polities[1])\n"
        "assert(#her.motto > 5)\n"
        "local tt = eng.gen.tech_tree(42, 'sci_fi')\n"
        "assert(#tt.nodes == 5)\n"
        "local b_in = eng.gen.spawn_building(eng, 'castle', { seed = 10, pos = { 0, 0, 0 }, interior = 'inline' })\n"
        "local b_pk = eng.gen.spawn_building(eng, 'tavern', { seed = 11, pos = { 22, 0, 0 }, interior = 'pocket' })\n"
        "assert(b_in.mode == 'inline' and b_pk.mode == 'pocket')\n"
        "local set1 = eng.gen.spawn_settlement(eng, 'walled_town', { seed = 12, pos = { 60, 0, 0 }, max_lots = 2 })\n"
        "local set2 = eng.gen.spawn_settlement(eng, hist.settlements[1], { pos = { -60, 0, 0 }, max_lots = 1 })\n"
        "assert(#set1.buildings == 2 and #set2.buildings == 1)\n"
        "local v_car = eng.gen.spawn_vehicle(eng, 'car', { seed = 21, pos = { 0, 0, 18 } })\n"
        "local v_ship = eng.gen.spawn_vehicle(eng, 'sailing_ship', { seed = 22, pos = { 20, 0, 22 } })\n"
        "local v_vtol = eng.gen.spawn_vehicle(eng, 'vtol', { seed = 23, pos = { -20, 0, 22 }, steerable = true })\n"
        "assert(v_car.plan.has_wheels and v_ship.plan.has_sails and v_vtol.cabin ~= nil)\n"
        "local cr1 = eng.gen.spawn_creature(eng, { seed = 31, fantasy = 0.0, pos = { 3, 0, 3 } })\n"
        "local cr2 = eng.gen.spawn_creature(eng, { seed = 32, fantasy = 1.0, gravity_g = 0.7, star_temp_k = 4500, temp_c = 22, moisture = 0.8, pos = { -3, 0, 3 } })\n"
        "local fl1 = eng.gen.spawn_flora(eng, { seed = 33, fantasy = 0.9, temp_c = 15, moisture = 0.7, pos = { 5, 0, 5 } })\n"
        "assert(cr1.entity > 0 and cr2.entity > 0 and fl1.mesh_id > 0)\n"
        "local sp_pos = eng.gen.species(44, true, 0.2)\n"
        "assert(sp_pos.is_flora)\n"
        "for _, fst in ipairs({'broadleaf','conifer','palm','cactus','fungus','crystal'}) do\n"
        "  assert(eng.gen.flora_mesh(44, fst, 3.0, 0.2, {0.3, 0.6, 0.3}) > 0)\n"
        "end\n"
        "local w1 = eng.gen.weapon('sword', { genre = 'fantasy', material = 'mithril', enchant = true, mesh = true })\n"
        "local w2 = eng.gen.weapon('rifle', { genre = 'contemporary', enchant = 0.0, mesh = false })\n"
        "local w3 = eng.gen.weapon('pipe_shotgun', { genre = 'makeshift' })\n"
        "local w4 = eng.gen.weapon('plasma_rifle', { genre = 'sci_fi' })\n"
        "local a1 = eng.gen.armor('eva_suit', { genre = 'sci_fi', material = 'titanium' })\n"
        "local u_it = eng.gen.utility('jetpack', { genre = 'sci_fi' })\n"
        "assert(w1.mesh_id > 0 and w2.mesh_id == nil and w3.jam_chance >= 0 and w4.is_energy and a1.o2_supply_sec > 0 and u_it.charges >= 1)\n"
        "assert(eng.gen.spawn_item(eng, w1, { pos = { 1, 1, 1 } }) > 0)\n"
        "assert(eng.gen.spawn_item(eng, a1, { pos = { 2, 1, 1 } }) > 0)\n"
        "local cw = eng.gen.craft_weapon('axe', 'steel', 'wood', 3, 88)\n"
        "local sv = eng.gen.salvage_weapon(cw, 1.0, 88)\n"
        "assert(#sv >= 1)\n"
        "local merch = eng.gen.merchant(eng, 55, hist.settlements[1], 0.4)\n"
        "assert(#merch.stock.weapons >= 1 and merch.stock.weapons[1].price > 0)\n"
        "local ms1 = eng.gen.magic_system({ seed = 66, arcane_flux = 0.85 })\n"
        "local ms2 = eng.gen.magic_system(67, 0.4)\n"
        "assert(ms1.name ~= '' and ms2.name ~= '')\n"
        "eng.sim.init({ gx = 6, gy = 4, gz = 6, cell_size = 0.5, pocket = 0 })\n"
        "eng.sim.set_cell(2, 1, 2, 'oil', 0)\n"
        "eng.sim.set_cell(3, 1, 2, 'copper', 0)\n"
        "for _, ess in ipairs({'pyro','cryo','voltaic','caustic','astral'}) do\n"
        "  local sp = eng.gen.spell({ seed = 90, delivery = 'projectile', essence = ess })\n"
        "  local cr = eng.gen.cast_spell(eng, sp, { 0, 1, 0 }, { 0, 0, -1 }, { pocket = 0, sim_cell = { 2, 1, 2 } })\n"
        "  assert(cr.emitter > 0 and cr.clip > 0)\n"
        "end\n"
        "local sp_el = eng.gen.spell({ seed = 91, element = 'pyro' })\n"
        "assert(eng.gen.cast_spell(eng, sp_el, {0,1,0}, {0,0,-1}, { emitter = 1 }).emitter == 1)\n"
        "local tgt = { hp = 100, temp_c = 37, speed_mult = 1.0, armor_bonus = 0 }\n"
        "for _, st in ipairs({'burn','freeze','shock','poison','bleed','haste','shield'}) do\n"
        "  eng.gen.status_apply(tgt, st, 8)\n"
        "end\n"
        "assert(tgt.hp < 100 and tgt.armor_bonus > 0)\n"
        "assert(eng.gen.schedule('guard', 2) == 'patrol' and eng.gen.schedule('villager', 2) == 'sleep')\n"
        "assert(eng.gen.schedule('priest', 20) == 'pray' and eng.gen.schedule('villager', 20) == 'tavern')\n"
        "assert(eng.gen.schedule('smith', 10) == 'craft' and eng.gen.schedule('merchant', 10) == 'trade')\n"
        "assert(eng.gen.schedule('scholar', 10) == 'research' and eng.gen.schedule('guard', 10) == 'patrol')\n"
        "assert(eng.gen.schedule('villager', 10) == 'work')\n";

    char rep[512] = {0};
    bool ok = eng_runtime_exec_lua(rt, "phase11_gen_cov", script, rep, sizeof(rep));
    if (!ok) fprintf(stderr, "Lua phase11 error: %s\n", rep);
    assert(ok);
    eng_runtime_destroy(rt);
}

/* 8. Flagship Game 104_genesis_chronicles Boot, GL Render & Automated Playtest */
static void test_game_104_flagship_playtest(void) {
    eng_runtime_cfg_t cfg = eng_runtime_default_cfg();
    cfg.repo_root = ENG_SOURCE_DIR;
    cfg.game_dir = ENG_SOURCE_DIR "/games/104_genesis_chronicles";
    cfg.headless = false;
    cfg.width = 640;
    cfg.height = 360;
    cfg.lua_cov_out_path = ENG_BINARY_DIR "/lua_coverage.info";

    eng_runtime_t *rt = eng_runtime_create(&cfg);
    assert(rt != NULL);
    char err[512] = {0};
    assert(eng_runtime_boot_game(rt, err, sizeof(err)));
    assert(eng_runtime_step(rt, 1.0f / 60.0f, err, sizeof(err)));
    assert(eng_runtime_render(rt, err, sizeof(err)));

    char rep[512] = {0};
    bool ok = eng_runtime_run_playtest(rt, "tests/playtest.lua", 600, rep, sizeof(rep));
    if (!ok) fprintf(stderr, "104 playtest fail: %s\n", rep);
    assert(ok);
    eng_runtime_destroy(rt);
}

int main(void) {
    test_seed_dag_and_conlangs();
    test_cosmology_hierarchy();
    test_planetary_tiers_and_chunks();
    test_species_and_procgen_ext();
    test_civilization_history();
    test_arch_vehicles_and_gear();
    test_lua_gen_bindings_and_stdlib();
    test_game_104_flagship_playtest();
    printf("[PASS] Phase 11 Hierarchical Worldgen, Architecture, Crafting, Magic & Game 104 tests passed.\n");
    return 0;
}
