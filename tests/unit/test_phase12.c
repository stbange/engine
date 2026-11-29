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

static void verify_human_mesh_valid(const eng_human_asset_t *ha) {
    uint32_t exp_bones = (ha->dna.detail >= ENG_HUMAN_DETAIL_SCULPTED) ? 46u : 20u;
    assert(ha->mesh.vert_count > 40 && ha->mesh.idx_count > 60);
    assert(ha->skeleton.bone_count == exp_bones && exp_bones <= 48u);
    assert(ha->bone_head < 20 && ha->bone_chest < 20 && ha->bone_hand_l < 20 && ha->bone_hand_r < 20);
    for (size_t i = 0; i < ha->mesh.vert_count; i++) {
        const eng_vertex_t *v = &ha->mesh.verts[i];
        assert(isfinite(v->pos[0]) && isfinite(v->pos[1]) && isfinite(v->pos[2]));
        assert(isfinite(v->norm[0]) && isfinite(v->norm[1]) && isfinite(v->norm[2]));
        float ws = v->weights[0] + v->weights[1] + v->weights[2] + v->weights[3];
        assert(fabsf(ws - 1.0f) < 1e-3f);
        assert(v->joints[0] < exp_bones && v->joints[1] < exp_bones);
    }
    for (size_t i = 0; i < ha->mesh.idx_count; i++) {
        assert(ha->mesh.indices[i] < ha->mesh.vert_count);
    }
}

/* 1. All 10 Styles x 6 Detail Tiers (60 Stages), Parsers, 4-Level LODs, Atlas & Outlines */
static void test_all_ten_styles(void) {
    static const char *const k_aliases[] = {
        "realistic", "caricature", "ps1", "faceted", "lowpoly",
        "heroic", "comic", "chibi", "noir", "mini", "miniature",
        "anime", "cel", "mannequin", "puppet", "unknown_fallback", ""
    };
    for (size_t i = 0; i < sizeof(k_aliases) / sizeof(k_aliases[0]); i++) {
        eng_human_style_t s = eng_human_style_from_str(k_aliases[i]);
        assert(s >= 0 && s < ENG_HUMAN_STYLE_COUNT);
        assert(eng_human_style_name(s) != NULL);
    }
    assert(eng_human_style_name((eng_human_style_t)99) != NULL);

    /* Verify all 6 polygon detail tiers (low..near_realistic) & detail name/parser helpers */
    static const char *const k_det_aliases[] = {
        "low", "lo", "0", "medium", "med", "mid", "1", "high", "hi", "2",
        "sculpted", "very_high", "vhigh", "3", "cinematic", "ultra", "4",
        "near_realistic", "realistic_hd", "aa", "max", "5", "unknown", ""
    };
    for (size_t i = 0; i < sizeof(k_det_aliases) / sizeof(k_det_aliases[0]); i++) {
        eng_human_detail_t dt = eng_human_detail_from_str(k_det_aliases[i]);
        assert(dt >= 0 && dt < ENG_HUMAN_DETAIL_COUNT);
        assert(eng_human_detail_name(dt) != NULL);
    }
    assert(eng_human_detail_from_str(NULL) == ENG_HUMAN_DETAIL_LOW);
    assert(eng_human_detail_name((eng_human_detail_t)99) != NULL);

    static const int k_min_tex[6] = { 64, 128, 256, 384, 512, 768 };
    for (int s = 0; s < ENG_HUMAN_STYLE_COUNT; s++) {
        size_t prev_idx = 0;
        for (int d = 0; d < ENG_HUMAN_DETAIL_COUNT; d++) {
            eng_human_dna_t dna;
            eng_human_dna_init(100ull + (uint64_t)s * 13ull, (eng_human_style_t)s, &dna);
            dna.detail = (eng_human_detail_t)d;
            /* Full 512..1024px atlas synthesis tested on realistic_lowres & ps1_retro; skip redundant pixel fill on others at d>=3 */
            if (d >= 3 && s != ENG_HUMAN_REALISTIC_LOWRES && s != ENG_HUMAN_PS1_RETRO && s != ENG_HUMAN_ANIME_CEL) {
                dna.use_atlas = 0;
            }
            eng_human_asset_t ha;
            assert(eng_gen_human(&dna, &ha));
            verify_human_mesh_valid(&ha);
            assert(ha.mesh.idx_count > prev_idx);
            prev_idx = ha.mesh.idx_count;

            if (d == 0 || (s == 0 && d == 5)) {
                /* Verify upper-body + 2-bone IK animation steps cleanly on both 20-bone and 46-bone rigs */
                eng_anim_pose_t pose;
                eng_anim_pose_reset(&ha.skeleton, &pose);
                ha.gait.head_yaw_rad = 0.35f;
                ha.gait.head_pitch_rad = -0.10f;
                ha.gait.talk_amount = 0.8f;
                eng_anim_step_gait(&ha.skeleton, &ha.gait, 0.42f, 1.0f, &pose);
                eng_anim_compute_skin_matrices(&ha.skeleton, &pose);
                assert(isfinite(pose.world_mats[ha.bone_hand_r].m[12]));
            }

            /* Verify atlas pixel diversity, SSS encoding & resolution scaling when atlas is generated */
            if (ha.albedo_rgba) {
                assert(ha.pbr_rgba != NULL && ha.tex_size >= k_min_tex[d]);
                int min_r = 255, max_r = 0;
                size_t npx = (size_t)ha.tex_size * (size_t)ha.tex_size;
                for (size_t p = 0; p < npx; p += 19u) {
                    int rv = ha.albedo_rgba[p * 4u];
                    if (rv < min_r) min_r = rv;
                    if (rv > max_r) max_r = rv;
                }
                assert(max_r - min_r > 20);
            }
            eng_human_asset_free(&ha);
        }
    }

    /* 4-Level GPU LOD chain generation (eng_gen_human_lods) + NULL safety */
    {
        eng_human_dna_t ldna;
        eng_human_dna_init(404ull, ENG_HUMAN_REALISTIC_LOWRES, &ldna);
        ldna.detail = ENG_HUMAN_DETAIL_NEAR_REALISTIC;
        eng_human_asset_t lha;
        eng_mesh_data_t lods[4];
        int lod_cnt = 0;
        assert(eng_gen_human_lods(&ldna, &lha, lods, &lod_cnt));
        assert(lod_cnt == 4);
        assert(lods[0].idx_count > lods[1].idx_count && lods[1].idx_count > lods[2].idx_count && lods[2].idx_count > lods[3].idx_count);
        for (int i = 1; i < lod_cnt; i++) eng_mesh_data_free(&lods[i]);
        eng_human_asset_free(&lha);

        ldna.detail = ENG_HUMAN_DETAIL_MEDIUM;
        assert(eng_gen_human_lods(&ldna, &lha, lods, &lod_cnt) && lod_cnt == 1);
        eng_human_asset_free(&lha);
        assert(!eng_gen_human_lods(&ldna, NULL, lods, &lod_cnt));
        assert(!eng_gen_human_lods(&ldna, &lha, NULL, &lod_cnt));
        assert(!eng_gen_human_lods(&ldna, &lha, lods, NULL));
    }

    /* Outline toggle explicitly doubles geometry cleanly (with thin extrusion on 3D face features) */
    eng_human_dna_t d_no, d_ol;
    eng_human_dna_init(77ull, ENG_HUMAN_REALISTIC_LOWRES, &d_no);
    d_no.outline = 0;
    d_no.detail = (eng_human_detail_t)99; /* invalid detail clamps safely to low */
    d_ol = d_no;
    d_ol.outline = 1;
    eng_human_asset_t a_no, a_ol;
    assert(eng_gen_human(&d_no, &a_no) && eng_gen_human(&d_ol, &a_ol));
    assert(a_ol.mesh.vert_count == a_no.mesh.vert_count * 2u);
    assert(a_ol.mesh.idx_count == a_no.mesh.idx_count * 2u);
    eng_human_asset_free(&a_no);
    eng_human_asset_free(&a_ol);

    /* Null & default-DNA safety */
    eng_human_asset_t def_ha;
    assert(eng_gen_human(NULL, &def_ha));
    verify_human_mesh_valid(&def_ha);
    eng_human_asset_free(&def_ha);
    assert(!eng_gen_human(NULL, NULL));
    eng_human_asset_free(NULL);
    eng_human_dna_init(0ull, (eng_human_style_t)99, NULL);
    eng_human_dna_set_sex(NULL, NULL);
    eng_human_dna_set_build(NULL, NULL);
}

/* 2. Body Styles (Male/Female/Fit/Fat/Age), Archetypes, 14 Hairstyles, 6 Beards & All Outfits */
static void test_morphs_hair_beards_outfits_and_polity(void) {
    static const char *const k_archs[] = { "auto", "balanced", "brute", "lanky", "pompous", "sly", "jolly", "gaunt", "other" };
    for (size_t i = 0; i < sizeof(k_archs) / sizeof(k_archs[0]); i++) {
        eng_human_dna_t dna;
        eng_human_dna_init(200ull + (uint64_t)i, ENG_HUMAN_CARICATURE, &dna);
        dna.archetype = eng_human_archetype_from_str(k_archs[i]);
        dna.caricature = 0.9f;
        eng_human_asset_t ha;
        assert(eng_gen_human(&dna, &ha));
        verify_human_mesh_valid(&ha);
        eng_human_asset_free(&ha);
    }

    static const char *const k_sexes[3] = { "male", "female", "androgynous" };
    static const char *const k_builds[6] = { "slender", "average", "fit", "muscular", "heavy", "fat" };
    static const float k_ages[3] = { 9.0f, 30.0f, 74.0f };
    for (int sx = 0; sx < 3; sx++) {
        for (int bd = 0; bd < 6; bd++) {
            eng_human_dna_t dna;
            eng_human_dna_init(300ull + (uint64_t)(sx * 10 + bd), ENG_HUMAN_REALISTIC_LOWRES, &dna);
            eng_human_dna_set_sex(&dna, k_sexes[sx]);
            eng_human_dna_set_build(&dna, k_builds[bd]);
            dna.age_years = k_ages[bd % 3];
            eng_human_asset_t ha;
            assert(eng_gen_human(&dna, &ha));
            verify_human_mesh_valid(&ha);
            eng_human_asset_free(&ha);
        }
    }

    /* All 14 hairstyles, 6 beards, 7 expressions, 9 hats, 7 accessories, 12 tops (incl. bikini_top), 7 bottoms (incl. bikini_bottom), 7 shoes */
    static const char *const k_hairs[14] = {
        "bald", "buzz", "short_crop", "side_part", "bob", "shoulder_wave", "long_straight",
        "ponytail", "twin_tails", "bun", "curly_afro", "mohawk", "spiky_locks", "braids"
    };
    static const char *const k_beards[6] = { "none", "stubble", "mustache", "goatee", "full_beard", "mutton_chops" };
    static const char *const k_exprs[7]  = { "neutral", "smile", "scowl", "smirk", "surprised", "weary", "stoic" };
    static const char *const k_hats[9]   = { "none", "cap", "beanie", "fedora", "beret", "hood", "helmet", "crown", "wizard_hat" };
    static const char *const k_accs[7]   = { "none", "glasses", "monocle", "eyepatch", "scarf", "cape", "backpack" };
    static const char *const k_tops[12]  = { "tunic", "shirt", "tank_top", "vest", "hoodie", "jacket", "trenchcoat", "dress", "robe", "armor_cuirass", "eva_suit", "bikini_top" };
    static const char *const k_bots[7]   = { "trousers", "cargo_pants", "shorts", "skirt_short", "skirt_long", "greaves", "bikini_bottom" };
    static const char *const k_shoes[7]  = { "boots", "tall_boots", "shoes", "sneakers", "sandals", "sabatons", "barefoot" };

    for (int i = 0; i < 14; i++) {
        eng_human_dna_t dna;
        eng_human_dna_init(500ull + (uint64_t)i, (i % 2 == 0) ? ENG_HUMAN_REALISTIC_LOWRES : ENG_HUMAN_TABLETOP_MINI, &dna);
        if (i == 11) { eng_human_dna_set_sex(&dna, "female"); dna.detail = ENG_HUMAN_DETAIL_HIGH; }
        snprintf(dna.hair, sizeof(dna.hair), "%s", k_hairs[i]);
        snprintf(dna.beard, sizeof(dna.beard), "%s", k_beards[i % 6]);
        snprintf(dna.expression, sizeof(dna.expression), "%s", k_exprs[i % 7]);
        snprintf(dna.hat, sizeof(dna.hat), "%s", k_hats[i % 9]);
        snprintf(dna.accessory, sizeof(dna.accessory), "%s", k_accs[i % 7]);
        snprintf(dna.top, sizeof(dna.top), "%s", k_tops[i % 12]);
        snprintf(dna.bottom, sizeof(dna.bottom), "%s", k_bots[i % 7]);
        snprintf(dna.shoes, sizeof(dna.shoes), "%s", k_shoes[i % 7]);
        eng_human_asset_t ha;
        assert(eng_gen_human(&dna, &ha));
        verify_human_mesh_valid(&ha);
        eng_human_asset_free(&ha);
    }

    /* Dedicated high & near_realistic swimwear, cinematic bare-chest/sandals/stubble, and sculpted gloved armor */
    {
        eng_human_dna_t bk;
        eng_human_dna_init(777ull, ENG_HUMAN_REALISTIC_LOWRES, &bk);
        eng_human_dna_set_sex(&bk, "female");
        eng_human_dna_set_build(&bk, "fit");
        bk.detail = ENG_HUMAN_DETAIL_NEAR_REALISTIC;
        snprintf(bk.top, sizeof(bk.top), "bikini_top");
        snprintf(bk.bottom, sizeof(bk.bottom), "bikini_bottom");
        snprintf(bk.shoes, sizeof(bk.shoes), "barefoot");
        snprintf(bk.hair, sizeof(bk.hair), "shoulder_wave");
        snprintf(bk.expression, sizeof(bk.expression), "smile");
        eng_human_asset_t ha;
        assert(eng_gen_human(&bk, &ha));
        verify_human_mesh_valid(&ha);
        assert(ha.tex_size == 1024 && ha.pbr_rgba[2] < 128u); /* skin SSS encoded in nr_map.z < 0.50 */
        eng_human_asset_free(&ha);

        bk.detail = ENG_HUMAN_DETAIL_HIGH;
        assert(eng_gen_human(&bk, &ha));
        verify_human_mesh_valid(&ha);
        assert(ha.tex_size == 512);
        eng_human_asset_free(&ha);

        eng_human_dna_t cm;
        eng_human_dna_init(888ull, ENG_HUMAN_REALISTIC_LOWRES, &cm);
        eng_human_dna_set_sex(&cm, "male");
        eng_human_dna_set_build(&cm, "muscular");
        cm.detail = ENG_HUMAN_DETAIL_CINEMATIC;
        cm.age_years = 62.0f;
        snprintf(cm.top, sizeof(cm.top), "none");
        snprintf(cm.bottom, sizeof(cm.bottom), "shorts");
        snprintf(cm.shoes, sizeof(cm.shoes), "sandals");
        snprintf(cm.beard, sizeof(cm.beard), "stubble");
        assert(eng_gen_human(&cm, &ha));
        verify_human_mesh_valid(&ha);
        assert(ha.tex_size == 768);
        eng_human_asset_free(&ha);

        cm.detail = ENG_HUMAN_DETAIL_SCULPTED;
        snprintf(cm.top, sizeof(cm.top), "armor_cuirass");
        snprintf(cm.shoes, sizeof(cm.shoes), "sabatons");
        assert(eng_gen_human(&cm, &ha));
        verify_human_mesh_valid(&ha);
        assert(ha.tex_size == 512);
        eng_human_asset_free(&ha);
    }

    /* Polity chaining across all 4 ruler trait triggers */
    for (int t = 0; t < 4; t++) {
        eng_hist_polity_t po;
        memset(&po, 0, sizeof(po));
        po.seed = 900ull + (uint64_t)t;
        snprintf(po.name, sizeof(po.name), "Realm%d", t);
        snprintf(po.ruler.name, sizeof(po.ruler.name), "Ruler%d", t);
        po.tech_era = t;
        po.banner_primary = eng_v3(0.75f, 0.15f, 0.15f);
        po.banner_accent  = eng_v3(0.95f, 0.80f, 0.20f);
        if (t == 0) po.ruler.ambition = 0.9f;
        if (t == 1) po.ruler.zeal     = 0.9f;
        if (t == 2) po.ruler.empathy  = 0.9f;
        if (t == 3) po.ruler.honor    = 0.9f;
        eng_human_dna_t dna;
        eng_human_dna_from_polity(&po, ENG_HUMAN_HEROIC_COMIC, &dna);
        assert(strcmp(dna.role, "king") == 0);
        eng_human_asset_t ha;
        assert(eng_gen_human(&dna, &ha));
        verify_human_mesh_valid(&ha);
        eng_human_asset_free(&ha);
    }
    eng_human_dna_t fd;
    eng_human_dna_from_polity(NULL, ENG_HUMAN_REALISTIC_LOWRES, &fd);
    eng_human_dna_from_polity(NULL, ENG_HUMAN_REALISTIC_LOWRES, NULL);
}

/* 3. Lua eng.gen.human / spawn_human / equip_human / sync_equipment + eng.anim.* (with Lua coverage!) */
static void test_lua_human_bindings_and_stdlib(void) {
    eng_runtime_cfg_t cfg = eng_runtime_default_cfg();
    cfg.repo_root = ENG_SOURCE_DIR;
    cfg.headless = true;
    cfg.lua_cov_out_path = ENG_BINARY_DIR "/lua_coverage.info";

    eng_runtime_t *rt = eng_runtime_create(&cfg);
    assert(rt != NULL);

    const char *script =
        "local styles = eng.gen.human_styles()\n"
        "local details = eng.gen.human_details()\n"
        "assert(#styles == 10 and #details == 6)\n"
        "assert(details[4] == 'sculpted' and details[5] == 'cinematic' and details[6] == 'near_realistic')\n"
        "local hist = eng.gen.history({ seed = 42, years = 200, polities = 2 })\n"
        "local blade = eng.gen.craft_weapon('sword', 'mythril', 'leather', 3, 42)\n"
        "local h1 = eng.gen.spawn_human(eng, {\n"
        "  seed = 11, style = 'realistic_lowres', detail = 'near_realistic', sex = 'female', build = 'fit',\n"
        "  age = 26, height = 1.72, era = 'modern', role = 'scout', expression = 'smile',\n"
        "  hair = 'ponytail', beard = 'none', atlas = true, outline = false, plinth = false,\n"
        "  outfit = { top = 'bikini_top', bottom = 'bikini_bottom', shoes = 'barefoot', hat = 'none', accessory = 'none' },\n"
        "  skin_color = {0.8, 0.62, 0.50}, hair_color = {0.2, 0.12, 0.08}, eye_color = {0.18, 0.58, 0.72},\n"
        "  top_color = {0.92, 0.24, 0.34}, bottom_color = {0.92, 0.24, 0.34}, accent_color = {0.95, 0.78, 0.24},\n"
        "  pos = { 0, 0, -3 }, rot_deg = { 0, 180, 0 }, gait_speed = 1.0, weapon = blade,\n"
        "})\n"
        "assert(h1.entity > 0 and h1.mesh_id > 0 and h1.tex_id > 0 and h1.sockets.hand_r > 0)\n"
        "assert(h1.detail == 'near_realistic' and h1.bones == 46 and h1.lods == 4 and h1.triangles > 15000)\n"
        "eng.anim.set_head_look(h1.entity, 25.0, -5.0)\n"
        "eng.anim.set_talk(h1.entity, 0.75)\n"
        "eng.gen.sync_equipment(eng, h1)\n"
        "local h2 = eng.gen.spawn_human(eng, {\n"
        "  from_polity = hist.polities[1], style = 1, detail = 3, archetype = 'pompous', caricature = 0.85,\n"
        "  sex_bias = 0.1, muscle = 0.6, fat = 0.8, era = 1, pos = { 2, 0, -3 },\n"
        "})\n"
        "assert(h2.style == 'caricature' and h2.detail == 'sculpted' and h2.lods == 4)\n"
        "-- In-place regenerate on existing entity exercises eng_asset_update_mesh path\n"
        "local h2b = eng.gen.human(h2.entity, { style = 'anime_cel', detail = 'low', era = 'primitive', outline = true, plinth = true })\n"
        "assert(h2b.mesh_id == h2.mesh_id and h2b.detail == 'low' and h2b.bones == 20)\n"
        "eng.gen.human(h2.entity, { style = 'noir_angular', detail = 4, era = 'gunpowder', atlas = false })\n"
        "eng.gen.human(h2.entity, { style = 'wooden_mannequin', era = 'sci_fi' })\n"
        "assert(eng.anim.bone_pos(h1.entity, 99) == nil)\n"
        "local h3 = eng.gen.spawn_human(eng, {})\n"
        "eng.gen.sync_equipment(eng, h3)\n";

    char rep[512] = {0};
    bool ok = eng_runtime_exec_lua(rt, "phase12_human_cov", script, rep, sizeof(rep));
    if (!ok) fprintf(stderr, "Lua phase12 error: %s\n", rep);
    assert(ok);
    eng_runtime_destroy(rt);
}

/* 4. Flagship Game 105_human_atelier Boot, GL Render & Playtest */
static void test_game_105_atelier_playtest(void) {
    eng_runtime_cfg_t cfg = eng_runtime_default_cfg();
    cfg.repo_root = ENG_SOURCE_DIR;
    cfg.game_dir = ENG_SOURCE_DIR "/games/105_human_atelier";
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
    if (!ok) fprintf(stderr, "105 playtest fail: %s\n", rep);
    assert(ok);
    eng_runtime_destroy(rt);
}

int main(void) {
    test_all_ten_styles();
    test_morphs_hair_beards_outfits_and_polity();
    test_lua_human_bindings_and_stdlib();
    test_game_105_atelier_playtest();
    printf("[PASS] Phase 12 10-Style Procedural Humans, Body/Hair/Outfit Morphs & Game 105 tests passed.\n");
    return 0;
}
