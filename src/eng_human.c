#include "engine/eng_human.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ENG_HUMAN_PI 3.14159265358979323846f

enum {
    HB_HIPS = 0, HB_SPINE = 1, HB_CHEST = 2, HB_NECK = 3, HB_HEAD = 4, HB_JAW = 5,
    HB_SHOULDER_L = 6, HB_ARM_L = 7, HB_FOREARM_L = 8, HB_HAND_L = 9,
    HB_SHOULDER_R = 10, HB_ARM_R = 11, HB_FOREARM_R = 12, HB_HAND_R = 13,
    HB_HIP_L = 14, HB_KNEE_L = 15, HB_ANKLE_L = 16,
    HB_HIP_R = 17, HB_KNEE_R = 18, HB_ANKLE_R = 19,
    /* Extended anatomical rig for sculpted/cinematic/near_realistic (indices 20..45 < 48 WebGL2 cap) */
    HB_TWIST_FA_L = 20, HB_TWIST_FA_R = 21,
    HB_TWIST_TH_L = 22, HB_TWIST_TH_R = 23,
    HB_FING_L0 = 24, /* thumb..pinky proximal L (24..28) */
    HB_FTIP_L0 = 29, /* thumb..pinky distal L   (29..33) */
    HB_FING_R0 = 34, /* thumb..pinky proximal R (34..38) */
    HB_FTIP_R0 = 39, /* thumb..pinky distal R   (39..43) */
    HB_TOE_L   = 44,
    HB_TOE_R   = 45
};

enum {
    HJOINT_CONTINUOUS = 0,
    HJOINT_SEGMENTED  = 1,
    HJOINT_BALL       = 2
};

enum {
    HSHADE_SMOOTH      = 0,
    HSHADE_FLAT        = 1,
    HSHADE_MINI_WASH   = 2,
    HSHADE_CHIAROSCURO = 3,
    HSHADE_CEL         = 4
};

typedef struct {
    const char *name;
    float heads_tall;
    float shoulder_mult;
    float waist_mult;
    float hip_mult;
    float limb_mult;
    float hand_mult;
    float foot_mult;
    float default_caricature;
    int slices;
    int joint_mode;
    int shade_mode;
    bool default_atlas;
    bool nearest_atlas;
    int atlas_size;
    float outline_m;
    bool default_plinth;
} human_style_spec_t;

static const human_style_spec_t k_styles[ENG_HUMAN_STYLE_COUNT] = {
    /* name                heads  shld  waist hip   limb  hand  foot  caric sl  joint              shade               atlas  near   asz  outl    plinth */
    {"realistic_lowres",   7.5f, 1.00f, 1.00f, 1.00f, 1.00f, 1.00f, 1.00f, 0.00f, 10, HJOINT_CONTINUOUS, HSHADE_SMOOTH,      true,  false, 128, 0.000f, false},
    {"caricature",         5.8f, 1.12f, 0.94f, 1.06f, 0.96f, 1.28f, 1.24f, 0.88f, 10, HJOINT_CONTINUOUS, HSHADE_SMOOTH,      true,  false, 128, 0.000f, false},
    {"ps1_retro",          7.0f, 1.02f, 1.00f, 1.00f, 1.04f, 1.06f, 1.08f, 0.08f,  6, HJOINT_SEGMENTED,  HSHADE_SMOOTH,      true,  true,   64, 0.000f, false},
    {"faceted_crystal",    7.2f, 1.04f, 0.94f, 0.98f, 0.96f, 1.02f, 1.04f, 0.05f,  5, HJOINT_CONTINUOUS, HSHADE_FLAT,        false, false,  64, 0.000f, false},
    {"heroic_comic",       8.3f, 1.34f, 0.78f, 0.94f, 1.16f, 1.24f, 1.22f, 0.25f, 10, HJOINT_CONTINUOUS, HSHADE_SMOOTH,      true,  false, 128, 0.007f, false},
    {"chibi_tactics",      2.7f, 0.90f, 1.08f, 1.12f, 1.14f, 1.24f, 1.34f, 0.20f, 10, HJOINT_CONTINUOUS, HSHADE_CEL,         true,  false, 128, 0.008f, false},
    {"noir_angular",       8.6f, 1.10f, 0.80f, 0.86f, 0.86f, 1.08f, 1.12f, 0.30f,  5, HJOINT_CONTINUOUS, HSHADE_CHIAROSCURO, false, false,  64, 0.011f, false},
    {"tabletop_mini",      5.4f, 1.18f, 1.06f, 1.08f, 1.24f, 1.34f, 1.34f, 0.22f,  8, HJOINT_CONTINUOUS, HSHADE_MINI_WASH,   false, false,  64, 0.000f, true },
    {"anime_cel",          7.0f, 0.92f, 0.84f, 0.96f, 0.88f, 0.96f, 1.04f, 0.12f, 10, HJOINT_CONTINUOUS, HSHADE_CEL,         true,  false, 128, 0.011f, false},
    {"wooden_mannequin",   7.5f, 1.00f, 0.94f, 0.98f, 0.94f, 1.00f, 1.00f, 0.00f, 10, HJOINT_BALL,       HSHADE_SMOOTH,      false, false,  64, 0.000f, false}
};

const char *eng_human_style_name(eng_human_style_t style) {
    return (style >= 0 && style < ENG_HUMAN_STYLE_COUNT) ? k_styles[style].name : k_styles[0].name;
}

eng_human_style_t eng_human_style_from_str(const char *s) {
    if (!s || !s[0]) return ENG_HUMAN_REALISTIC_LOWRES;
    for (int i = 0; i < ENG_HUMAN_STYLE_COUNT; i++) {
        if (strcmp(k_styles[i].name, s) == 0) return (eng_human_style_t)i;
    }
    if (strcmp(s, "realistic") == 0) return ENG_HUMAN_REALISTIC_LOWRES;
    if (strcmp(s, "ps1") == 0) return ENG_HUMAN_PS1_RETRO;
    if (strcmp(s, "faceted") == 0 || strcmp(s, "lowpoly") == 0) return ENG_HUMAN_FACETED_CRYSTAL;
    if (strcmp(s, "heroic") == 0 || strcmp(s, "comic") == 0) return ENG_HUMAN_HEROIC_COMIC;
    if (strcmp(s, "chibi") == 0) return ENG_HUMAN_CHIBI_TACTICS;
    if (strcmp(s, "noir") == 0) return ENG_HUMAN_NOIR_ANGULAR;
    if (strcmp(s, "mini") == 0 || strcmp(s, "miniature") == 0) return ENG_HUMAN_TABLETOP_MINI;
    if (strcmp(s, "anime") == 0 || strcmp(s, "cel") == 0) return ENG_HUMAN_ANIME_CEL;
    if (strcmp(s, "mannequin") == 0 || strcmp(s, "puppet") == 0) return ENG_HUMAN_WOODEN_MANNEQUIN;
    return ENG_HUMAN_REALISTIC_LOWRES;
}

const char *eng_human_detail_name(eng_human_detail_t detail) {
    static const char *const k_det[ENG_HUMAN_DETAIL_COUNT] = {
        "low", "medium", "high", "sculpted", "cinematic", "near_realistic"
    };
    return (detail >= 0 && detail < ENG_HUMAN_DETAIL_COUNT) ? k_det[detail] : k_det[0];
}

eng_human_detail_t eng_human_detail_from_str(const char *s) {
    if (!s || !s[0]) return ENG_HUMAN_DETAIL_LOW;
    if (strcmp(s, "medium") == 0 || strcmp(s, "med") == 0 || strcmp(s, "mid") == 0 || strcmp(s, "mid_poly") == 0 || strcmp(s, "1") == 0) return ENG_HUMAN_DETAIL_MEDIUM;
    if (strcmp(s, "high") == 0 || strcmp(s, "hi") == 0 || strcmp(s, "high_poly") == 0 || strcmp(s, "2") == 0) return ENG_HUMAN_DETAIL_HIGH;
    if (strcmp(s, "sculpted") == 0 || strcmp(s, "very_high") == 0 || strcmp(s, "vhigh") == 0 || strcmp(s, "3") == 0) return ENG_HUMAN_DETAIL_SCULPTED;
    if (strcmp(s, "cinematic") == 0 || strcmp(s, "ultra") == 0 || strcmp(s, "4") == 0) return ENG_HUMAN_DETAIL_CINEMATIC;
    if (strcmp(s, "near_realistic") == 0 || strcmp(s, "realistic_hd") == 0 || strcmp(s, "aa") == 0 || strcmp(s, "max") == 0 || strcmp(s, "5") == 0) return ENG_HUMAN_DETAIL_NEAR_REALISTIC;
    return ENG_HUMAN_DETAIL_LOW;
}

eng_human_archetype_t eng_human_archetype_from_str(const char *s) {
    if (!s || !s[0]) return ENG_ARCH_AUTO;
    if (strcmp(s, "balanced") == 0) return ENG_ARCH_BALANCED;
    if (strcmp(s, "brute") == 0) return ENG_ARCH_BRUTE;
    if (strcmp(s, "lanky") == 0) return ENG_ARCH_LANKY;
    if (strcmp(s, "pompous") == 0) return ENG_ARCH_POMPOUS;
    if (strcmp(s, "sly") == 0) return ENG_ARCH_SLY;
    if (strcmp(s, "jolly") == 0) return ENG_ARCH_JOLLY;
    if (strcmp(s, "gaunt") == 0) return ENG_ARCH_GAUNT;
    return ENG_ARCH_AUTO;
}

/* --------------------------------------------------------------------------
 * DNA Initialization, Presets & Polity Chaining
 * -------------------------------------------------------------------------- */
void eng_human_dna_set_sex(eng_human_dna_t *dna, const char *sex) {
    if (!dna || !sex) return;
    if (strcmp(sex, "female") == 0) {
        dna->sex_bias = 0.92f;
        snprintf(dna->beard, sizeof(dna->beard), "none");
    } else if (strcmp(sex, "male") == 0) {
        dna->sex_bias = 0.08f;
    } else if (strcmp(sex, "androgynous") == 0) {
        dna->sex_bias = 0.50f;
        snprintf(dna->beard, sizeof(dna->beard), "none");
    }
}

void eng_human_dna_set_build(eng_human_dna_t *dna, const char *build) {
    if (!dna || !build) return;
    if (strcmp(build, "slender") == 0)       { dna->muscle = 0.18f; dna->fat = 0.05f; }
    else if (strcmp(build, "fit") == 0)      { dna->muscle = 0.72f; dna->fat = 0.12f; }
    else if (strcmp(build, "muscular") == 0) { dna->muscle = 0.96f; dna->fat = 0.16f; }
    else if (strcmp(build, "heavy") == 0)    { dna->muscle = 0.42f; dna->fat = 0.68f; }
    else if (strcmp(build, "fat") == 0)      { dna->muscle = 0.20f; dna->fat = 0.95f; }
    else                                     { dna->muscle = 0.40f; dna->fat = 0.25f; }
}

static void pick_era_outfit(eng_rng_t *rng, eng_human_dna_t *d) {
    bool fem = d->sex_bias > 0.55f;
    if (d->era <= 0) {
        snprintf(d->top, sizeof(d->top), "%s", fem ? "dress" : "tunic");
        snprintf(d->bottom, sizeof(d->bottom), "%s", fem ? "skirt_short" : "shorts");
        snprintf(d->shoes, sizeof(d->shoes), "%s", (eng_rng_u32(rng) & 1u) ? "sandals" : "barefoot");
    } else if (d->era == 1) {
        if (strcmp(d->role, "guard") == 0 || strcmp(d->role, "soldier") == 0) {
            snprintf(d->top, sizeof(d->top), "armor_cuirass");
            snprintf(d->bottom, sizeof(d->bottom), "greaves");
            snprintf(d->shoes, sizeof(d->shoes), "sabatons");
            snprintf(d->hat, sizeof(d->hat), "helmet");
        } else if (strcmp(d->role, "king") == 0 || strcmp(d->role, "noble") == 0) {
            snprintf(d->top, sizeof(d->top), "%s", fem ? "dress" : "tunic");
            snprintf(d->bottom, sizeof(d->bottom), "%s", fem ? "skirt_long" : "trousers");
            snprintf(d->shoes, sizeof(d->shoes), "tall_boots");
            snprintf(d->hat, sizeof(d->hat), "%s", strcmp(d->role, "king") == 0 ? "crown" : "beret");
            snprintf(d->accessory, sizeof(d->accessory), "cape");
        } else if (strcmp(d->role, "priest") == 0 || strcmp(d->role, "scholar") == 0) {
            snprintf(d->top, sizeof(d->top), "robe");
            snprintf(d->bottom, sizeof(d->bottom), "skirt_long");
            snprintf(d->shoes, sizeof(d->shoes), "sandals");
            snprintf(d->hat, sizeof(d->hat), "%s", strcmp(d->role, "scholar") == 0 ? "wizard_hat" : "hood");
        } else {
            snprintf(d->top, sizeof(d->top), "%s", fem ? (eng_rng_u32(rng) & 1u ? "dress" : "tunic") : "tunic");
            snprintf(d->bottom, sizeof(d->bottom), "%s", fem ? "skirt_long" : "trousers");
            snprintf(d->shoes, sizeof(d->shoes), "boots");
        }
    } else if (d->era == 2) {
        snprintf(d->top, sizeof(d->top), "%s", (eng_rng_u32(rng) & 1u) ? "trenchcoat" : "vest");
        snprintf(d->bottom, sizeof(d->bottom), "%s", fem ? "skirt_long" : "trousers");
        snprintf(d->shoes, sizeof(d->shoes), "tall_boots");
        snprintf(d->hat, sizeof(d->hat), "%s", (eng_rng_u32(rng) & 1u) ? "fedora" : "beret");
    } else if (d->era == 3) {
        static const char *const k_mod_top[5] = {"shirt", "jacket", "hoodie", "vest", "tank_top"};
        snprintf(d->top, sizeof(d->top), "%s", fem && (eng_rng_u32(rng) % 4u == 0u) ? "dress" : k_mod_top[eng_rng_u32(rng) % 5u]);
        snprintf(d->bottom, sizeof(d->bottom), "%s", fem && (eng_rng_u32(rng) % 3u == 0u) ? "skirt_short" : ((eng_rng_u32(rng) & 1u) ? "cargo_pants" : "trousers"));
        snprintf(d->shoes, sizeof(d->shoes), "%s", (eng_rng_u32(rng) & 1u) ? "sneakers" : "shoes");
        if ((eng_rng_u32(rng) % 3u) == 0u) snprintf(d->hat, sizeof(d->hat), "%s", (eng_rng_u32(rng) & 1u) ? "cap" : "beanie");
    } else {
        snprintf(d->top, sizeof(d->top), "%s", (strcmp(d->role, "pilot") == 0 || strcmp(d->role, "soldier") == 0) ? "eva_suit" : "jacket");
        snprintf(d->bottom, sizeof(d->bottom), "cargo_pants");
        snprintf(d->shoes, sizeof(d->shoes), "boots");
        if (strcmp(d->top, "eva_suit") == 0) snprintf(d->hat, sizeof(d->hat), "helmet");
    }
}

void eng_human_dna_init(uint64_t seed, eng_human_style_t style, eng_human_dna_t *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    out->seed = seed ? seed : 42ull;
    out->style = (style >= 0 && style < ENG_HUMAN_STYLE_COUNT) ? style : ENG_HUMAN_REALISTIC_LOWRES;
    out->caricature = k_styles[out->style].default_caricature;
    out->archetype = ENG_ARCH_AUTO;
    out->use_atlas = -1;
    out->outline = -1;
    out->plinth = -1;

    eng_rng_t rng;
    eng_rng_seed(&rng, eng_seed_derive(out->seed, 0x48554D4Eu, (uint64_t)out->style));

    eng_lang_t lang;
    eng_gen_language(out->seed, &lang);
    eng_gen_name(&lang, out->seed, ENG_NAME_PERSON, out->name, sizeof(out->name));

    static const char *const k_roles[11] = {
        "villager", "guard", "noble", "king", "merchant", "smith", "priest", "scholar", "scout", "pilot", "soldier"
    };
    static const char *const k_expr[7] = {"neutral", "smile", "scowl", "smirk", "surprised", "weary", "stoic"};
    static const char *const k_hair_m[8] = {"bald", "buzz", "short_crop", "side_part", "curly_afro", "mohawk", "spiky_locks", "ponytail"};
    static const char *const k_hair_f[8] = {"bob", "shoulder_wave", "long_straight", "ponytail", "twin_tails", "bun", "braids", "curly_afro"};
    static const char *const k_beard[6]  = {"none", "stubble", "mustache", "goatee", "full_beard", "mutton_chops"};

    snprintf(out->role, sizeof(out->role), "%s", k_roles[eng_rng_u32(&rng) % 11u]);
    out->era = (int)(eng_rng_u32(&rng) % 5u);
    out->sex_bias = (eng_rng_float01(&rng) < 0.5f) ? eng_rng_rangef(&rng, 0.0f, 0.20f) : eng_rng_rangef(&rng, 0.80f, 1.0f);
    out->age_years = eng_rng_rangef(&rng, 18.0f, 68.0f);
    out->height_m = eng_rng_rangef(&rng, 1.56f, 1.94f) - 0.09f * out->sex_bias;
    out->muscle = eng_rng_rangef(&rng, 0.18f, 0.78f);
    out->fat = eng_rng_rangef(&rng, 0.08f, 0.65f);
    out->posture_slouch = eng_rng_rangef(&rng, -0.04f, 0.14f);

    out->jaw_width   = eng_rng_rangef(&rng, -0.75f, 0.75f);
    out->chin_len    = eng_rng_rangef(&rng, -0.70f, 0.70f);
    out->cheek_width = eng_rng_rangef(&rng, -0.65f, 0.65f);
    out->nose_len    = eng_rng_rangef(&rng, -0.70f, 0.75f);
    out->nose_width  = eng_rng_rangef(&rng, -0.65f, 0.65f);
    out->brow_ridge  = eng_rng_rangef(&rng, -0.60f, 0.70f);
    out->eye_size    = eng_rng_rangef(&rng, -0.45f, 0.65f);
    out->ear_size    = eng_rng_rangef(&rng, -0.50f, 0.70f);

    snprintf(out->expression, sizeof(out->expression), "%s", k_expr[eng_rng_u32(&rng) % 7u]);
    snprintf(out->hair, sizeof(out->hair), "%s",
             (out->sex_bias > 0.5f) ? k_hair_f[eng_rng_u32(&rng) & 7u] : k_hair_m[eng_rng_u32(&rng) & 7u]);
    snprintf(out->beard, sizeof(out->beard), "%s",
             (out->sex_bias < 0.35f && out->age_years >= 19.0f && eng_rng_float01(&rng) < 0.55f)
                 ? k_beard[1u + (eng_rng_u32(&rng) % 5u)] : "none");

    snprintf(out->hat, sizeof(out->hat), "none");
    snprintf(out->accessory, sizeof(out->accessory), "none");
    pick_era_outfit(&rng, out);
    if (strcmp(out->accessory, "none") == 0 && eng_rng_float01(&rng) < 0.35f) {
        static const char *const k_acc[6] = {"glasses", "monocle", "eyepatch", "scarf", "cape", "backpack"};
        snprintf(out->accessory, sizeof(out->accessory), "%s", k_acc[eng_rng_u32(&rng) % 6u]);
    }

    /* Physically grounded human skin melanin/undertone gamut */
    float mel = eng_rng_float01(&rng);
    eng_vec3_t sk_dark  = eng_v3(0.24f, 0.14f, 0.09f);
    eng_vec3_t sk_med   = eng_v3(0.68f, 0.47f, 0.34f);
    eng_vec3_t sk_light = eng_v3(0.92f, 0.77f, 0.66f);
    out->skin_rgb = (mel < 0.5f) ? eng_v3_lerp(sk_dark, sk_med, mel * 2.0f) : eng_v3_lerp(sk_med, sk_light, (mel - 0.5f) * 2.0f);

    static const float k_hair_pal[6][3] = {
        {0.09f, 0.08f, 0.08f}, {0.26f, 0.16f, 0.09f}, {0.58f, 0.41f, 0.21f},
        {0.62f, 0.24f, 0.11f}, {0.78f, 0.66f, 0.38f}, {0.68f, 0.69f, 0.72f}
    };
    int hi = (int)(eng_rng_u32(&rng) % 6u);
    out->hair_rgb = eng_v3(k_hair_pal[hi][0], k_hair_pal[hi][1], k_hair_pal[hi][2]);
    if (out->age_years > 52.0f) {
        float gr = eng_clampf((out->age_years - 52.0f) / 24.0f, 0.0f, 0.88f);
        out->hair_rgb = eng_v3_lerp(out->hair_rgb, eng_v3(0.76f, 0.77f, 0.79f), gr);
    }
    static const float k_eye_pal[5][3] = {
        {0.24f, 0.15f, 0.08f}, {0.22f, 0.44f, 0.68f}, {0.20f, 0.50f, 0.28f}, {0.42f, 0.36f, 0.18f}, {0.36f, 0.42f, 0.48f}
    };
    int ei = (int)(eng_rng_u32(&rng) % 5u);
    out->eye_rgb    = eng_v3(k_eye_pal[ei][0], k_eye_pal[ei][1], k_eye_pal[ei][2]);
    out->top_rgb    = eng_v3(eng_rng_rangef(&rng, 0.18f, 0.76f), eng_rng_rangef(&rng, 0.18f, 0.72f), eng_rng_rangef(&rng, 0.20f, 0.76f));
    out->bottom_rgb = eng_v3(eng_rng_rangef(&rng, 0.14f, 0.42f), eng_rng_rangef(&rng, 0.15f, 0.40f), eng_rng_rangef(&rng, 0.18f, 0.46f));
    out->accent_rgb = eng_v3(eng_rng_rangef(&rng, 0.48f, 0.92f), eng_rng_rangef(&rng, 0.28f, 0.80f), eng_rng_rangef(&rng, 0.14f, 0.65f));
    out->shoe_rgb   = eng_v3(eng_rng_rangef(&rng, 0.14f, 0.32f), eng_rng_rangef(&rng, 0.10f, 0.22f), eng_rng_rangef(&rng, 0.08f, 0.18f));
}

void eng_human_dna_from_polity(const eng_hist_polity_t *polity, eng_human_style_t style, eng_human_dna_t *out) {
    if (!out) return;
    uint64_t s = polity ? polity->seed : 42ull;
    eng_human_dna_init(s, style, out);
    if (!polity) return;
    snprintf(out->name, sizeof(out->name), "%s", polity->ruler.name[0] ? polity->ruler.name : polity->name);
    snprintf(out->role, sizeof(out->role), "king");
    out->era = polity->tech_era;
    out->top_rgb = polity->banner_primary;
    out->accent_rgb = polity->banner_accent;
    out->custom_colors = true;
    eng_rng_t r;
    eng_rng_seed(&r, s ^ 0x52554C45ull);
    pick_era_outfit(&r, out);
    snprintf(out->accessory, sizeof(out->accessory), "cape");

    /* Map behavioural traits -> caricature archetype & expression */
    if (polity->ruler.ambition > 0.72f) { out->archetype = ENG_ARCH_POMPOUS; snprintf(out->expression, sizeof(out->expression), "smirk"); }
    else if (polity->ruler.zeal > 0.72f) { out->archetype = ENG_ARCH_GAUNT; snprintf(out->expression, sizeof(out->expression), "scowl"); }
    else if (polity->ruler.empathy > 0.72f) { out->archetype = ENG_ARCH_JOLLY; snprintf(out->expression, sizeof(out->expression), "smile"); }
    else if (polity->ruler.honor > 0.72f) { out->archetype = ENG_ARCH_BRUTE; snprintf(out->expression, sizeof(out->expression), "stoic"); }
}

/* --------------------------------------------------------------------------
 * Low-Level Skinned Mesh & Loft Helpers
 * -------------------------------------------------------------------------- */
static bool hmesh_grow_verts(eng_mesh_data_t *md, size_t add) {
    if (md->vert_count + add <= md->vert_cap) return true;
    size_t nc = md->vert_cap ? md->vert_cap * 2u : 512u;
    while (nc < md->vert_count + add) nc *= 2u;
    eng_vertex_t *nv = (eng_vertex_t *)realloc(md->verts, nc * sizeof(eng_vertex_t));
    if (!nv) return false;
    md->verts = nv;
    md->vert_cap = nc;
    return true;
}

static bool hmesh_grow_idx(eng_mesh_data_t *md, size_t add) {
    if (md->idx_count + add <= md->idx_cap) return true;
    size_t nc = md->idx_cap ? md->idx_cap * 2u : 1024u;
    while (nc < md->idx_count + add) nc *= 2u;
    uint32_t *ni = (uint32_t *)realloc(md->indices, nc * sizeof(uint32_t));
    if (!ni) return false;
    md->indices = ni;
    md->idx_cap = nc;
    return true;
}

static uint32_t hmesh_push_v(eng_mesh_data_t *md, eng_vec3_t pos, eng_vec3_t nrm,
                             float u, float v, eng_vec4_t col,
                             uint8_t b0, uint8_t b1, float w0) {
    if (!hmesh_grow_verts(md, 1u)) return 0u;
    eng_vertex_t *vt = &md->verts[md->vert_count];
    memset(vt, 0, sizeof(*vt));
    eng_vec3_t nn = eng_v3_norm(nrm);
    if (eng_v3_len(nn) < 0.1f) nn = eng_v3(0.0f, 1.0f, 0.0f);
    vt->pos[0] = pos.x; vt->pos[1] = pos.y; vt->pos[2] = pos.z;
    vt->norm[0] = nn.x; vt->norm[1] = nn.y; vt->norm[2] = nn.z;
    vt->uv[0] = u; vt->uv[1] = v;
    vt->color[0] = col.x; vt->color[1] = col.y; vt->color[2] = col.z; vt->color[3] = col.w;
    float wa = eng_clampf(w0, 0.0f, 1.0f);
    vt->joints[0] = b0; vt->weights[0] = wa;
    vt->joints[1] = b1; vt->weights[1] = 1.0f - wa;
    return (uint32_t)(md->vert_count++);
}

static void hmesh_push_tri(eng_mesh_data_t *md, uint32_t a, uint32_t b, uint32_t c) {
    if (!hmesh_grow_idx(md, 3u)) return;
    md->indices[md->idx_count++] = a;
    md->indices[md->idx_count++] = b;
    md->indices[md->idx_count++] = c;
}

typedef struct {
    eng_vec3_t center;
    float rx;
    float rz;
    uint8_t b0;
    uint8_t b1;
    float w0;
    float uv_v;
    eng_vec4_t color;
    float squircle; /* 0 = ellipse, 1 = slightly squared */
} loft_ring_t;

typedef struct {
    eng_mesh_data_t *md;
    int slices;
    int detail;     /* 0=low, 1=medium, 2=high */
    int subdiv;     /* 1, 2, or 3 spline subdivisions per loft segment */
    int shade_mode;
    bool use_atlas;
    float total_h;
} hbuild_ctx_t;

static eng_vec4_t shade_col(const hbuild_ctx_t *ctx, eng_vec4_t c, eng_vec3_t pos, eng_vec3_t nrm, float ao) {
    float g = ao;
    float yn = eng_clampf(pos.y / fmaxf(ctx->total_h, 0.5f), 0.0f, 1.0f);
    if (ctx->shade_mode == HSHADE_MINI_WASH) {
        /* Tabletop nuln-oil crevice wash + upper drybrush rim */
        g *= 0.80f + 0.28f * yn + (nrm.y > 0.35f ? 0.12f : 0.0f);
    } else if (ctx->shade_mode == HSHADE_CHIAROSCURO) {
        float lum = c.x * 0.299f + c.y * 0.587f + c.z * 0.114f;
        float k = (nrm.y < -0.25f) ? 0.58f : (0.76f + 0.32f * yn);
        c.x = eng_lerpf(lum, c.x, 0.35f);
        c.y = eng_lerpf(lum, c.y, 0.32f);
        c.z = eng_lerpf(lum, c.z, 0.38f);
        g *= k;
    } else if (ctx->shade_mode == HSHADE_CEL) {
        g *= 0.94f + 0.10f * yn;
    } else {
        g *= 0.86f + 0.18f * yn;
    }
    return (eng_vec4_t){eng_clampf(c.x * g, 0.0f, 1.0f), eng_clampf(c.y * g, 0.0f, 1.0f), eng_clampf(c.z * g, 0.0f, 1.0f), c.w};
}

static void emit_flat_quad(const hbuild_ctx_t *ctx,
                           eng_vec3_t p00, eng_vec3_t p01, eng_vec3_t p11, eng_vec3_t p10,
                           float u0, float u1, float v0, float v1,
                           eng_vec4_t c00, eng_vec4_t c01,
                           uint8_t b0a, uint8_t b1a, float wa,
                           uint8_t b0b, uint8_t b1b, float wb) {
    /* Unwelded per-triangle flat normals with crisp jewel micro-facet luminance contrast */
    eng_vec3_t fn1 = eng_v3_norm(eng_v3_cross(eng_v3_sub(p01, p00), eng_v3_sub(p10, p00)));
    eng_vec3_t fn2 = eng_v3_norm(eng_v3_cross(eng_v3_sub(p11, p01), eng_v3_sub(p10, p01)));
    eng_vec4_t f1 = shade_col(ctx, c00, p00, fn1, 0.90f);
    eng_vec4_t f2 = shade_col(ctx, c01, p01, fn2, 1.10f);
    uint32_t i0 = hmesh_push_v(ctx->md, p00, fn1, u0, v0, f1, b0a, b1a, wa);
    uint32_t i1 = hmesh_push_v(ctx->md, p01, fn1, u0, v1, f1, b0b, b1b, wb);
    uint32_t i2 = hmesh_push_v(ctx->md, p10, fn1, u1, v0, f1, b0a, b1a, wa);
    hmesh_push_tri(ctx->md, i0, i1, i2);
    uint32_t j0 = hmesh_push_v(ctx->md, p01, fn2, u0, v1, f2, b0b, b1b, wb);
    uint32_t j1 = hmesh_push_v(ctx->md, p11, fn2, u1, v1, f2, b0b, b1b, wb);
    uint32_t j2 = hmesh_push_v(ctx->md, p10, fn2, u1, v0, f2, b0a, b1a, wa);
    hmesh_push_tri(ctx->md, j0, j1, j2);
}

static float cr_f(float p0, float p1, float p2, float p3, float t) {
    float t2 = t * t;
    float t3 = t2 * t;
    return 0.5f * ((2.0f * p1) + (-p0 + p2) * t +
                   (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * t2 +
                   (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * t3);
}

/* Expand control rings via smooth Catmull-Rom spline subdivision when ctx->subdiv > 1. */
static int subdivide_rings(const loft_ring_t *in, int count, int subdiv, loft_ring_t *out, int max_out) {
    if (subdiv <= 1 || count < 2) {
        memcpy(out, in, (size_t)count * sizeof(loft_ring_t));
        return count;
    }
    while ((count - 1) * subdiv + 1 > max_out && subdiv > 1) subdiv--;
    int oi = 0;
    for (int r = 0; r < count - 1; r++) {
        const loft_ring_t *p0 = &in[r > 0 ? r - 1 : r];
        const loft_ring_t *p1 = &in[r];
        const loft_ring_t *p2 = &in[r + 1];
        const loft_ring_t *p3 = &in[r + 2 < count ? r + 2 : count - 1];
        for (int k = 0; k < subdiv; k++) {
            float t = (float)k / (float)subdiv;
            loft_ring_t rr = *p1;
            if (k > 0) {
                rr.center.x = cr_f(p0->center.x, p1->center.x, p2->center.x, p3->center.x, t);
                rr.center.y = cr_f(p0->center.y, p1->center.y, p2->center.y, p3->center.y, t);
                rr.center.z = cr_f(p0->center.z, p1->center.z, p2->center.z, p3->center.z, t);
                rr.rx = fmaxf(cr_f(p0->rx, p1->rx, p2->rx, p3->rx, t), 0.002f);
                rr.rz = fmaxf(cr_f(p0->rz, p1->rz, p2->rz, p3->rz, t), 0.002f);
                rr.uv_v = eng_lerpf(p1->uv_v, p2->uv_v, t);
                rr.squircle = eng_lerpf(p1->squircle, p2->squircle, t);
                rr.color = (eng_vec4_t){
                    eng_lerpf(p1->color.x, p2->color.x, t), eng_lerpf(p1->color.y, p2->color.y, t),
                    eng_lerpf(p1->color.z, p2->color.z, t), eng_lerpf(p1->color.w, p2->color.w, t)
                };
                if (t >= 0.5f) { rr.b0 = p2->b0; rr.b1 = p2->b1; rr.w0 = p2->w0; }
            }
            out[oi++] = rr;
        }
    }
    out[oi++] = in[count - 1];
    return oi;
}

/* Sweep parametric superellipse rings vertically (+Y) with -Z as front (u_norm=0.5). */
static void append_lofted_tube(const hbuild_ctx_t *ctx, const loft_ring_t *rings_in, int count_in,
                               float u_lo, float u_hi, bool cap_bot, bool cap_top) {
    if (count_in < 2 || count_in > 16) return;
    loft_ring_t rings[64];
    int count = subdivide_rings(rings_in, count_in, ctx->subdiv, rings, 64);
    int sl = ctx->slices < 4 ? 4 : (ctx->slices > 64 ? 64 : ctx->slices);

    eng_vec3_t pts[64][65];
    float angs[65];
    for (int i = 0; i <= sl; i++) {
        angs[i] = ((float)i / (float)sl - 0.5f) * 2.0f * ENG_HUMAN_PI;
    }
    for (int r = 0; r < count; r++) {
        const loft_ring_t *rr = &rings[r];
        for (int i = 0; i < sl; i++) {
            float s = sinf(angs[i]), c = -cosf(angs[i]);
            float sq = 1.0f + rr->squircle * 0.14f * fabsf(s * c);
            pts[r][i] = eng_v3(rr->center.x + s * rr->rx * sq, rr->center.y, rr->center.z + c * rr->rz * sq);
        }
        pts[r][sl] = pts[r][0];
    }

    if (ctx->shade_mode == HSHADE_FLAT) {
        for (int r = 0; r < count - 1; r++) {
            const loft_ring_t *r0 = &rings[r];
            const loft_ring_t *r1 = &rings[r + 1];
            for (int i = 0; i < sl; i++) {
                float u0 = eng_lerpf(u_lo, u_hi, (float)i / (float)sl);
                float u1 = eng_lerpf(u_lo, u_hi, (float)(i + 1) / (float)sl);
                emit_flat_quad(ctx, pts[r][i], pts[r + 1][i], pts[r + 1][i + 1], pts[r][i + 1],
                               u0, u1, r0->uv_v, r1->uv_v, r0->color, r1->color,
                               r0->b0, r0->b1, r0->w0, r1->b0, r1->b1, r1->w0);
            }
        }
    } else {
        /* Watertight indexed shared-vertex grid with true 3D slope normals (zero seam cracks) */
        uint32_t base = (uint32_t)ctx->md->vert_count;
        int stride = sl + 1;
        for (int r = 0; r < count; r++) {
            const loft_ring_t *rr = &rings[r];
            int rp = (r > 0) ? r - 1 : r;
            int rn = (r + 1 < count) ? r + 1 : r;
            float rx_s = fmaxf(rr->rx, 0.005f);
            float rz_s = fmaxf(rr->rz, 0.005f);
            for (int i = 0; i <= sl; i++) {
                float t = (float)i / (float)sl;
                float a = angs[i < sl ? i : 0];
                eng_vec3_t tu = eng_v3(cosf(a) * rx_s, 0.0f, sinf(a) * rz_s);
                eng_vec3_t tv = eng_v3_sub(pts[rn][i], pts[rp][i]);
                eng_vec3_t n = eng_v3_cross(tv, tu);
                n = eng_v3_norm(eng_v3_len(n) > 1e-5f ? n : eng_v3(sinf(a), 0.0f, -cosf(a)));
                float u = eng_lerpf(u_lo, u_hi, t);
                hmesh_push_v(ctx->md, pts[r][i], n, u, rr->uv_v, shade_col(ctx, rr->color, pts[r][i], n, 1.0f),
                             rr->b0, rr->b1, rr->w0);
            }
        }
        for (int r = 0; r < count - 1; r++) {
            for (int i = 0; i < sl; i++) {
                uint32_t a = base + (uint32_t)(r * stride + i);
                uint32_t b = base + (uint32_t)((r + 1) * stride + i);
                uint32_t c = b + 1u;
                uint32_t d = a + 1u;
                hmesh_push_tri(ctx->md, a, b, d);
                hmesh_push_tri(ctx->md, b, c, d);
            }
        }
    }

    if (cap_bot) {
        const loft_ring_t *rb = &rings[0];
        eng_vec4_t cc = shade_col(ctx, rb->color, rb->center, eng_v3(0, -1, 0), 0.85f);
        uint32_t ctr = hmesh_push_v(ctx->md, rb->center, eng_v3(0, -1, 0), u_lo, rb->uv_v, cc, rb->b0, rb->b1, rb->w0);
        uint32_t rim = (uint32_t)ctx->md->vert_count;
        for (int i = 0; i < sl; i++) {
            hmesh_push_v(ctx->md, pts[0][i], eng_v3(0, -1, 0), u_lo, rb->uv_v, cc, rb->b0, rb->b1, rb->w0);
        }
        for (int i = 0; i < sl; i++) {
            hmesh_push_tri(ctx->md, ctr, rim + (uint32_t)i, rim + (uint32_t)((i + 1) % sl));
        }
    }
    if (cap_top) {
        const loft_ring_t *rt = &rings[count - 1];
        eng_vec4_t cc = shade_col(ctx, rt->color, rt->center, eng_v3(0, 1, 0), 1.04f);
        uint32_t ctr = hmesh_push_v(ctx->md, rt->center, eng_v3(0, 1, 0), u_lo, rt->uv_v, cc, rt->b0, rt->b1, rt->w0);
        uint32_t rim = (uint32_t)ctx->md->vert_count;
        for (int i = 0; i < sl; i++) {
            hmesh_push_v(ctx->md, pts[count - 1][i], eng_v3(0, 1, 0), u_lo, rt->uv_v, cc, rt->b0, rt->b1, rt->w0);
        }
        for (int i = 0; i < sl; i++) {
            hmesh_push_tri(ctx->md, ctr, rim + (uint32_t)((i + 1) % sl), rim + (uint32_t)i);
        }
    }
}

static void append_skinned_prim_box(const hbuild_ctx_t *ctx, eng_vec3_t ctr, eng_vec3_t sz,
                                    eng_vec4_t col, uint8_t bone, float u, float v) {
    eng_mesh_data_t tmp;
    eng_mesh_data_init(&tmp);
    eng_mesh_append_box(&tmp, ctr, sz, col);
    uint32_t base = (uint32_t)ctx->md->vert_count;
    for (size_t i = 0; i < tmp.vert_count; i++) {
        eng_vec3_t p = eng_v3(tmp.verts[i].pos[0], tmp.verts[i].pos[1], tmp.verts[i].pos[2]);
        eng_vec3_t n = eng_v3(tmp.verts[i].norm[0], tmp.verts[i].norm[1], tmp.verts[i].norm[2]);
        hmesh_push_v(ctx->md, p, n, u, v, shade_col(ctx, col, p, n, 1.0f), bone, bone, 1.0f);
    }
    for (size_t i = 0; i + 2 < tmp.idx_count; i += 3) {
        hmesh_push_tri(ctx->md, base + tmp.indices[i], base + tmp.indices[i + 1], base + tmp.indices[i + 2]);
    }
    eng_mesh_data_free(&tmp);
}

static void append_skinned_ellipsoid(const hbuild_ctx_t *ctx, eng_vec3_t ctr, eng_vec3_t rad,
                                     int rings, int sectors, eng_vec4_t col, uint8_t bone, float u, float v) {
    int mult = ctx->detail + 1;
    int rr = rings * mult;
    int ss = sectors * mult;
    int max_r = (ctx->detail >= 3) ? 32 : 20;
    int max_s = (ctx->detail >= 3) ? 44 : 28;
    if (rr > max_r) rr = max_r;
    if (ss > max_s) ss = max_s;
    eng_mesh_data_t tmp;
    eng_mesh_data_init(&tmp);
    eng_mesh_append_sphere(&tmp, eng_v3(0, 0, 0), 1.0f, rr, ss, col);
    uint32_t base = (uint32_t)ctx->md->vert_count;
    float irx = 1.0f / fmaxf(rad.x, 0.002f), iry = 1.0f / fmaxf(rad.y, 0.002f), irz = 1.0f / fmaxf(rad.z, 0.002f);
    for (size_t i = 0; i < tmp.vert_count; i++) {
        eng_vec3_t p = eng_v3(ctr.x + tmp.verts[i].pos[0] * rad.x,
                              ctr.y + tmp.verts[i].pos[1] * rad.y,
                              ctr.z + tmp.verts[i].pos[2] * rad.z);
        eng_vec3_t n = eng_v3_norm(eng_v3(tmp.verts[i].norm[0] * irx,
                                          tmp.verts[i].norm[1] * iry,
                                          tmp.verts[i].norm[2] * irz));
        hmesh_push_v(ctx->md, p, n, u, v, shade_col(ctx, col, p, n, 1.0f), bone, bone, 1.0f);
    }
    for (size_t i = 0; i + 2 < tmp.idx_count; i += 3) {
        hmesh_push_tri(ctx->md, base + tmp.indices[i], base + tmp.indices[i + 1], base + tmp.indices[i + 2]);
    }
    eng_mesh_data_free(&tmp);
}

static void append_skinned_prim_sphere(const hbuild_ctx_t *ctx, eng_vec3_t ctr, float r,
                                       int rings, int sectors, eng_vec4_t col, uint8_t bone, float u, float v) {
    append_skinned_ellipsoid(ctx, ctr, eng_v3(r, r, r), rings, sectors, col, bone, u, v);
}

/* --------------------------------------------------------------------------
 * Sculpted Craniofacial Head (Loomis Thirds, Malar/Philtrum/Nasolabial, Helical Ears)
 * -------------------------------------------------------------------------- */
static float caric_amp(float d, float c, float gain) {
    float s = d < 0.0f ? -1.0f : 1.0f;
    float ad = fabsf(d);
    if (ad < 1e-4f) return 0.0f;
    return s * powf(ad, 1.0f - 0.35f * c) * (1.0f + c * gain);
}

typedef struct {
    eng_vec3_t pts[64][65];
    int rings;
    int slices;
    eng_vec3_t hc;
    float hr;
    float cr_w;
    float cr_d;
    float cheek_w;
    float jaw_w;
    float c_drop;
} head_surf_t;

static bool tri_ray_z(eng_vec3_t a, eng_vec3_t b, eng_vec3_t c, float x, float y, float *out_z) {
    float det = (b.y - c.y) * (a.x - c.x) + (c.x - b.x) * (a.y - c.y);
    if (fabsf(det) < 1e-8f) return false;
    float inv = 1.0f / det;
    float l1 = ((b.y - c.y) * (x - c.x) + (c.x - b.x) * (y - c.y)) * inv;
    float l2 = ((c.y - a.y) * (x - c.x) + (a.x - c.x) * (y - c.y)) * inv;
    float l3 = 1.0f - l1 - l2;
    if (l1 < -2e-3f || l2 < -2e-3f || l3 < -2e-3f) return false;
    *out_z = l1 * a.z + l2 * b.z + l3 * c.z;
    return true;
}

/* Exact Z of the triangulated front head surface at (x, y) — zero clipping on any poly tier! */
static float head_front_z(const head_surf_t *hs, float x, float y) {
    float best_z = 1e9f;
    int i0 = hs->slices / 4;
    int i1 = (hs->slices * 3) / 4;
    for (int r = 0; r < hs->rings - 1; r++) {
        float y_lo = fminf(fminf(hs->pts[r][i0].y, hs->pts[r][hs->slices / 2].y), hs->pts[r][i1].y) - 0.01f;
        float y_hi = fmaxf(fmaxf(hs->pts[r + 1][i0].y, hs->pts[r + 1][hs->slices / 2].y), hs->pts[r + 1][i1].y) + 0.01f;
        if (y < y_lo || y > y_hi) continue;
        for (int i = i0; i < i1; i++) {
            float zt = 0.0f;
            if (tri_ray_z(hs->pts[r][i], hs->pts[r + 1][i], hs->pts[r][i + 1], x, y, &zt) && zt < best_z) best_z = zt;
            if (tri_ray_z(hs->pts[r + 1][i], hs->pts[r + 1][i + 1], hs->pts[r][i + 1], x, y, &zt) && zt < best_z) best_z = zt;
        }
    }
    if (best_z < 1e8f) return best_z;
    float best_d2 = 1e9f;
    for (int r = 0; r < hs->rings; r++) {
        for (int i = i0; i <= i1; i++) {
            float dx = hs->pts[r][i].x - x, dy = hs->pts[r][i].y - y;
            float d2 = dx * dx + dy * dy;
            if (d2 < best_d2) { best_d2 = d2; best_z = hs->pts[r][i].z; }
        }
    }
    return best_z;
}

/* Guarantee front-facing (-Z) CCW winding regardless of left/right mirroring */
static void push_front_tri(eng_mesh_data_t *md, uint32_t ia, uint32_t ib, uint32_t ic) {
    const float *a = md->verts[ia].pos, *b = md->verts[ib].pos, *c = md->verts[ic].pos;
    float nz = (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]);
    if (nz > 0.0f) hmesh_push_tri(md, ia, ic, ib);
    else           hmesh_push_tri(md, ia, ib, ic);
}

/* Guarantee outward CCW winding aligned with a 3D reference normal (for overhanging nose/lip/eyelid surfaces) */
static void push_oriented_tri(eng_mesh_data_t *md, uint32_t ia, uint32_t ib, uint32_t ic, eng_vec3_t n_ref) {
    eng_vec3_t a = eng_v3(md->verts[ia].pos[0], md->verts[ia].pos[1], md->verts[ia].pos[2]);
    eng_vec3_t b = eng_v3(md->verts[ib].pos[0], md->verts[ib].pos[1], md->verts[ib].pos[2]);
    eng_vec3_t c = eng_v3(md->verts[ic].pos[0], md->verts[ic].pos[1], md->verts[ic].pos[2]);
    eng_vec3_t fn = eng_v3_cross(eng_v3_sub(b, a), eng_v3_sub(c, a));
    if (eng_v3_dot(fn, n_ref) < 0.0f) hmesh_push_tri(md, ia, ic, ib);
    else                              hmesh_push_tri(md, ia, ib, ic);
}

/* Sculpted C-cup ear with outer helix rim, recessed concha bowl, tragus & earlobe (detail >= 3) */
static void append_helical_ear(const hbuild_ctx_t *ctx, eng_vec3_t base_c, float sgn,
                               float ew, float eh, float hr, eng_vec4_t skin_vc, float su, float sv) {
    int nu = (ctx->detail >= 5) ? 10 : 8;
    int nv = (ctx->detail >= 5) ? 14 : 10;
    uint32_t vbase = (uint32_t)ctx->md->vert_count;
    int stride = nu + 1;
    eng_vec3_t grid[16][12];
    for (int iv = 0; iv <= nv; iv++) {
        float tv = (float)iv / (float)nv; /* 0 = lobe bottom, 1 = upper helix arch */
        float py = base_c.y + tv * eh;
        float prof = sinf(powf(tv, 0.72f) * ENG_HUMAN_PI); /* widest at upper-mid pinna */
        float lobe = (tv < 0.25f) ? sinf((tv / 0.25f) * ENG_HUMAN_PI * 0.5f) : 1.0f;
        float w_v = ew * (0.35f + 0.85f * prof) * (0.55f + 0.45f * lobe);
        for (int iu = 0; iu <= nu; iu++) {
            float tu = (float)iu / (float)nu; /* 0 = front root on cheek, 0.75 = outer helix rim, 1.0 = back fold */
            float out_f = (tu <= 0.78f) ? sinf((tu / 0.78f) * ENG_HUMAN_PI * 0.5f)
                                        : (1.0f - 0.42f * ((tu - 0.78f) / 0.22f));
            float px = base_c.x + sgn * w_v * out_f;
            /* Concha bowl recess in center + raised C-shaped outer helix rim */
            float bowl = expf(-((tu - 0.42f) * (tu - 0.42f) * 18.0f + (tv - 0.52f) * (tv - 0.52f) * 14.0f));
            float helix = expf(-((tu - 0.76f) * (tu - 0.76f) * 42.0f)) * (tv > 0.20f ? 1.0f : 0.3f);
            float sweep_z = tu * hr * 0.085f + tv * hr * 0.04f; /* realistic ~20 deg backward pinna tilt */
            float relief_z = (tu > 0.78f) ? (hr * 0.032f * ((tu - 0.78f) / 0.22f))
                                          : (hr * 0.026f * bowl - hr * 0.018f * helix);
            grid[iv][iu] = eng_v3(px, py, base_c.z + sweep_z + relief_z);
        }
    }
    for (int iv = 0; iv <= nv; iv++) {
        int vp = iv > 0 ? iv - 1 : 0, vn = iv < nv ? iv + 1 : nv;
        for (int iu = 0; iu <= nu; iu++) {
            int up = iu > 0 ? iu - 1 : 0, un = iu < nu ? iu + 1 : nu;
            eng_vec3_t du = eng_v3_sub(grid[iv][un], grid[iv][up]);
            eng_vec3_t dv = eng_v3_sub(grid[vn][iu], grid[vp][iu]);
            eng_vec3_t n = (sgn < 0.0f) ? eng_v3_cross(du, dv) : eng_v3_cross(dv, du);
            n = eng_v3_norm(eng_v3_len(n) > 1e-6f ? n : eng_v3(sgn, 0.0f, -0.4f));
            float tu = (float)iu / (float)nu, tv = (float)iv / (float)nv;
            float bowl_ao = 1.0f - 0.14f * expf(-((tu - 0.42f) * (tu - 0.42f) * 18.0f + (tv - 0.52f) * (tv - 0.52f) * 14.0f));
            hmesh_push_v(ctx->md, grid[iv][iu], n, su, sv, shade_col(ctx, skin_vc, grid[iv][iu], n, bowl_ao), HB_HEAD, HB_HEAD, 1.0f);
        }
    }
    for (int iv = 0; iv < nv; iv++) {
        for (int iu = 0; iu < nu; iu++) {
            uint32_t a = vbase + (uint32_t)(iv * stride + iu);
            uint32_t b = vbase + (uint32_t)((iv + 1) * stride + iu);
            if (sgn < 0.0f) {
                hmesh_push_tri(ctx->md, a, a + 1u, b);
                hmesh_push_tri(ctx->md, b, a + 1u, b + 1u);
            } else {
                hmesh_push_tri(ctx->md, a, b, a + 1u);
                hmesh_push_tri(ctx->md, b, b + 1u, a + 1u);
            }
        }
    }
}

static void append_sculpted_head(const hbuild_ctx_t *ctx, const eng_human_dna_t *dna,
                                 eng_vec3_t hc, float hr, float c_amp, eng_vec4_t skin_vcol,
                                 head_surf_t *hs_out) {
    bool anime   = (dna->style == ENG_HUMAN_ANIME_CEL || dna->style == ENG_HUMAN_CHIBI_TACTICS);
    bool chibi   = (dna->style == ENG_HUMAN_CHIBI_TACTICS);
    bool angular = (dna->style == ENG_HUMAN_NOIR_ANGULAR || dna->style == ENG_HUMAN_HEROIC_COMIC ||
                    dna->style == ENG_HUMAN_FACETED_CRYSTAL);
    float fem   = eng_clampf(dna->sex_bias, 0.0f, 1.0f);
    float jaw   = caric_amp(dna->jaw_width, c_amp, 0.75f);
    float chin  = caric_amp(dna->chin_len, c_amp, 0.70f);
    float cheek = caric_amp(dna->cheek_width, c_amp, 0.65f);
    float brow  = caric_amp(dna->brow_ridge, c_amp, 0.80f);
    float ear_s = caric_amp(dna->ear_size, c_amp, 1.00f);

    /* Smooth classical portrait oval/heart/jaw curve (3:4 width-to-height oval aspect, zero cobra-hood flare!) */
    float cr_w    = hr * (0.76f + 0.06f * dna->fat + (chibi ? 0.14f : 0.0f));
    float cr_d    = hr * (0.87f + 0.04f * dna->fat);
    float cheek_w = cr_w * eng_clampf(0.96f + 0.07f * cheek + 0.08f * dna->fat, 0.86f, 1.12f);
    float jaw_w   = cr_w * (chibi ? 0.86f : (anime ? 0.80f : eng_clampf(0.85f - 0.10f * fem + 0.12f * jaw + 0.10f * dna->fat, 0.68f, 1.04f)));
    float chin_w  = cr_w * (chibi ? 0.52f : (anime ? 0.44f : eng_clampf(0.50f - 0.08f * fem + 0.08f * jaw + 0.06f * dna->fat, 0.38f, 0.64f)));
    float c_drop  = hr * (chibi ? 0.64f : (anime ? 0.70f : eng_clampf(0.82f - 0.06f * fem + 0.08f * chin, 0.68f, 0.94f)));

    /* 9 asymmetric Loomis stations: compact natural chin in front, smooth jaw-to-nape tuck in back! */
    float yf_c[9] = {
        hc.y - c_drop,
        hc.y - c_drop * 0.80f,
        hc.y - c_drop * 0.54f,
        hc.y - hr * 0.22f,
        hc.y - hr * 0.02f,
        hc.y + hr * 0.22f,
        hc.y + hr * 0.54f,
        hc.y + hr * 0.82f,
        hc.y + hr * 0.98f
    };
    float yb_c[9] = {
        hc.y - hr * 0.44f,
        hc.y - hr * 0.40f,
        hc.y - hr * 0.30f,
        hc.y - hr * 0.10f,
        hc.y + hr * 0.14f,
        hc.y + hr * 0.38f,
        hc.y + hr * 0.64f,
        hc.y + hr * 0.86f,
        hc.y + hr * 0.98f
    };
    float brow_p = 0.035f * fmaxf(brow, 0.0f) * (1.0f - 0.65f * fem);
    float zf_c[9] = {
        hc.z - cr_d * (0.85f + 0.05f * chin),
        hc.z - cr_d * (0.87f + 0.03f * chin),
        hc.z - cr_d * 0.90f,
        hc.z - cr_d * 0.92f,
        hc.z - cr_d * 0.91f,
        hc.z - cr_d * (0.93f + brow_p),
        hc.z - cr_d * 0.89f,
        hc.z - cr_d * 0.66f,
        hc.z - cr_d * 0.20f
    };
    float zb_c[9] = {
        hc.z + cr_d * 0.18f,
        hc.z + cr_d * 0.36f,
        hc.z + cr_d * 0.64f,
        hc.z + cr_d * 0.86f,
        hc.z + cr_d * 0.98f,
        hc.z + cr_d * 0.98f,
        hc.z + cr_d * 0.90f,
        hc.z + cr_d * 0.68f,
        hc.z + cr_d * 0.22f
    };
    float rx_c[9] = {
        chin_w,
        eng_lerpf(chin_w, jaw_w, 0.58f),
        jaw_w,
        eng_lerpf(jaw_w, cheek_w, 0.62f),
        cheek_w,
        cr_w,
        cr_w * 0.96f,
        cr_w * 0.76f,
        cr_w * 0.24f
    };
    float uv_c[9] = { 0.46f, 0.42f, 0.36f, 0.30f, 0.23f, 0.17f, 0.11f, 0.06f, 0.03f };

    /* Subdivide 9 control rings via Catmull-Rom -> up to 49 smooth vertical rings */
    int sub = ctx->subdiv > 6 ? 6 : ctx->subdiv;
    int count = (9 - 1) * sub + 1;
    float yf[64], yb[64], zf[64], zb[64], rx[64], uvv[64];
    for (int r = 0; r < 8; r++) {
        int r0 = r > 0 ? r - 1 : 0, r1 = r, r2 = r + 1, r3 = r + 2 < 9 ? r + 2 : 8;
        for (int k = 0; k < sub; k++) {
            int oi = r * sub + k;
            float t = (float)k / (float)sub;
            yf[oi]  = (k == 0) ? yf_c[r1] : cr_f(yf_c[r0], yf_c[r1], yf_c[r2], yf_c[r3], t);
            yb[oi]  = (k == 0) ? yb_c[r1] : cr_f(yb_c[r0], yb_c[r1], yb_c[r2], yb_c[r3], t);
            zf[oi]  = (k == 0) ? zf_c[r1] : cr_f(zf_c[r0], zf_c[r1], zf_c[r2], zf_c[r3], t);
            zb[oi]  = (k == 0) ? zb_c[r1] : cr_f(zb_c[r0], zb_c[r1], zb_c[r2], zb_c[r3], t);
            rx[oi]  = fmaxf((k == 0) ? rx_c[r1] : cr_f(rx_c[r0], rx_c[r1], rx_c[r2], rx_c[r3], t), 0.002f);
            uvv[oi] = eng_lerpf(uv_c[r1], uv_c[r2], t);
        }
    }
    yf[count - 1] = yf_c[8]; yb[count - 1] = yb_c[8];
    zf[count - 1] = zf_c[8]; zb[count - 1] = zb_c[8];
    rx[count - 1] = rx_c[8]; uvv[count - 1] = uv_c[8];

    /* Always use an EVEN slice count so i = sl/2 lands on the exact X=0 facial centerline! */
    int sl = ctx->slices < 6 ? 6 : (ctx->slices > 64 ? 64 : ctx->slices);
    if (sl & 1) sl = (sl < 64) ? sl + 1 : 64;
    float u_lo = ctx->use_atlas ? 0.02f : 0.96f;
    float u_hi = ctx->use_atlas ? 0.48f : 0.96f;

    float angs[65];
    for (int i = 0; i <= sl; i++) angs[i] = ((float)i / (float)sl - 0.5f) * 2.0f * ENG_HUMAN_PI;

    float sq_front = angular ? 0.22f : (anime ? 0.06f : (0.14f - 0.06f * fem));
    float orb_depth = anime ? 0.018f : ((ctx->detail >= 2 ? 0.095f : 0.068f) * (1.0f - 0.16f * fem));
    float hi_sculpt = (!anime && ctx->shade_mode != HSHADE_FLAT)
                    ? eng_clampf(0.50f + 0.10f * (float)ctx->detail, 0.50f, 1.0f) : 0.0f;
    float age_fold = eng_clampf((dna->age_years - 24.0f) / 50.0f, 0.0f, 1.0f);
    float sock_ao[64][65];

    for (int r = 0; r < count; r++) {
        float rf = (float)r / (float)(count - 1);
        float z_mid = 0.5f * (zf[r] + zb[r]);
        float rz    = 0.5f * (zb[r] - zf[r]);
        for (int i = 0; i < sl; i++) {
            float a = angs[i];
            float s = sinf(a), ca = cosf(a);
            float t_fb = 0.5f * (1.0f - ca);
            float py = eng_lerpf(yf[r], yb[r], t_fb * t_fb * (3.0f - 2.0f * t_fb));
            float sq = 1.0f + ((ca > 0.0f) ? sq_front : 0.06f) * fabsf(s * ca) * (1.0f - 0.5f * rf);
            eng_vec3_t p = eng_v3(hc.x + s * rx[r] * sq, py, z_mid - ca * rz * sq);
            float s_ao = 1.0f;
            if (ca > 0.20f) {
                float yn = (py - hc.y) / fmaxf(hr, 0.02f);
                float aa = fabsf(a);
                if (orb_depth > 0.001f) {
                    /* Deep elliptical orbital socket cavity aligned to eyeball centers (+/-X) */
                    float sock = expf(-((aa - 0.38f) * (aa - 0.38f) * 15.0f + (yn + 0.02f) * (yn + 0.02f) * 24.0f));
                    p.z += hr * orb_depth * sock;
                    s_ao -= 0.10f * sock;
                }
                if (hi_sculpt > 0.0f) {
                    /* True 3D cranial landmarks: brow ridge, glabella/nasion, cheekbones, buccal hollow,
                       maxilla muzzle barrel, recessed oral cleft, philtrum, mentolabial hollow & chin pad */
                    float malar = expf(-((aa - 0.56f) * (aa - 0.56f) * 11.0f + (yn + 0.18f) * (yn + 0.18f) * 22.0f));
                    float buccal = expf(-((aa - 0.54f) * (aa - 0.54f) * 12.0f + (yn + 0.42f) * (yn + 0.42f) * 22.0f)) * (1.0f - 0.65f * dna->fat);
                    float supra = expf(-((aa - 0.34f) * (aa - 0.34f) * 12.0f + (yn - 0.16f) * (yn - 0.16f) * 36.0f)) * (1.0f - 0.35f * fem + 0.25f * fmaxf(brow, 0.0f));
                    float glab  = expf(-(aa * aa * 32.0f + (yn - 0.14f) * (yn - 0.14f) * 44.0f)) * (1.0f - 0.35f * fem);
                    float nasion = expf(-(aa * aa * 48.0f + (yn - 0.02f) * (yn - 0.02f) * 65.0f));
                    float muzzle = expf(-(aa * aa * 7.5f + (yn + 0.41f) * (yn + 0.41f) * 18.0f));
                    float oral_c = expf(-(aa * aa * 28.0f + (yn + 0.42f) * (yn + 0.42f) * 125.0f));
                    float mento  = expf(-(aa * aa * 16.0f + (yn + 0.57f) * (yn + 0.57f) * 62.0f));
                    float chin_pad = expf(-(aa * aa * 14.0f + (yn + 0.71f) * (yn + 0.71f) * 40.0f));
                    float phil_g = expf(-(aa * aa * 90.0f + (yn + 0.31f) * (yn + 0.31f) * 85.0f));
                    float phil_r = expf(-((aa - 0.072f) * (aa - 0.072f) * 220.0f + (yn + 0.31f) * (yn + 0.31f) * 85.0f));
                    float nlf_line = aa - (0.24f + 0.45f * fmaxf(-yn - 0.20f, 0.0f));
                    float nlf = (yn < -0.18f && yn > -0.52f)
                              ? expf(-(nlf_line * nlf_line * 95.0f + (yn + 0.35f) * (yn + 0.35f) * 28.0f)) * (0.18f + 0.82f * age_fold)
                              : 0.0f;
                    p.x += (s >= 0.0f ? 1.0f : -1.0f) * hr * (0.014f * malar - 0.010f * buccal) * hi_sculpt;
                    p.z -= hr * hi_sculpt * (0.026f * malar + 0.042f * supra + 0.022f * glab + 0.038f * muzzle
                                             + 0.048f * chin_pad + 0.014f * phil_r
                                             - 0.014f * buccal - 0.022f * nasion - 0.026f * oral_c
                                             - 0.030f * mento - 0.012f * phil_g - 0.012f * nlf);
                    s_ao -= 0.08f * mento + 0.09f * oral_c + 0.04f * nlf;
                }
            }
            hs_out->pts[r][i] = p;
            sock_ao[r][i] = eng_clampf(s_ao, 0.78f, 1.0f);
        }
        hs_out->pts[r][sl] = hs_out->pts[r][0];
        sock_ao[r][sl] = sock_ao[r][0];
    }
    hs_out->rings   = count;
    hs_out->slices  = sl;
    hs_out->hc      = hc;
    hs_out->hr      = hr;
    hs_out->cr_w    = cr_w;
    hs_out->cr_d    = cr_d;
    hs_out->cheek_w = cheek_w;
    hs_out->jaw_w   = jaw_w;
    hs_out->c_drop  = c_drop;

    if (ctx->shade_mode == HSHADE_FLAT) {
        for (int r = 0; r < count - 1; r++) {
            float rf0 = (float)r / (float)(count - 1), rf1 = (float)(r + 1) / (float)(count - 1);
            uint8_t b0a = (rf0 < 0.22f) ? HB_JAW : HB_HEAD, b0b = (rf1 < 0.22f) ? HB_JAW : HB_HEAD;
            float wa = (rf0 < 0.22f) ? (1.0f - rf0 * 3.5f) : 1.0f;
            float wb = (rf1 < 0.22f) ? (1.0f - rf1 * 3.5f) : 1.0f;
            for (int i = 0; i < sl; i++) {
                float u0 = eng_lerpf(u_lo, u_hi, (float)i / (float)sl);
                float u1 = eng_lerpf(u_lo, u_hi, (float)(i + 1) / (float)sl);
                emit_flat_quad(ctx, hs_out->pts[r][i], hs_out->pts[r + 1][i], hs_out->pts[r + 1][i + 1], hs_out->pts[r][i + 1],
                               u0, u1, ctx->use_atlas ? uvv[r] : 0.96f, ctx->use_atlas ? uvv[r + 1] : 0.96f,
                               skin_vcol, skin_vcol, b0a, HB_HEAD, wa, b0b, HB_HEAD, wb);
            }
        }
    } else {
        uint32_t base = (uint32_t)ctx->md->vert_count;
        int stride = sl + 1;
        for (int r = 0; r < count; r++) {
            float rf = (float)r / (float)(count - 1);
            int rp = (r > 0) ? r - 1 : r, rn = (r + 1 < count) ? r + 1 : r;
            float v_uv = ctx->use_atlas ? uvv[r] : 0.96f;
            eng_vec4_t rcol = skin_vcol;
            if (dna->style == ENG_HUMAN_CARICATURE && rf > 0.28f && rf < 0.56f) {
                rcol.x = eng_clampf(rcol.x * 1.05f, 0.0f, 1.0f); rcol.y *= 0.94f; rcol.z *= 0.92f;
            }
            for (int i = 0; i <= sl; i++) {
                int ip = (i > 0) ? i - 1 : sl - 1, in_i = (i < sl) ? i + 1 : 1;
                eng_vec3_t tu = eng_v3_sub(hs_out->pts[r][in_i], hs_out->pts[r][ip]);
                eng_vec3_t tv = eng_v3_sub(hs_out->pts[rn][i], hs_out->pts[rp][i]);
                eng_vec3_t n = eng_v3_cross(tv, tu);
                float a = angs[i < sl ? i : 0];
                n = eng_v3_norm(eng_v3_len(n) > 1e-5f ? n : eng_v3(sinf(a), 0.0f, -cosf(a)));
                float ca = cosf(a);
                if (ca > 0.15f && (anime || ctx->detail < 2)) {
                    /* Preserve 100% true 3D geometric face normals on high..near_realistic; light soften only on anime/low */
                    float sf = (anime ? 0.38f : 0.06f) * ca;
                    n = eng_v3_norm(eng_v3_lerp(n, eng_v3(sinf(a) * 0.38f, n.y * 0.45f, -0.92f), sf));
                }
                float w_jaw = (rf < 0.24f && ca > 0.0f) ? (ca * (1.0f - rf / 0.24f) * 0.85f) : 0.0f;
                uint8_t b0 = (w_jaw > 0.05f) ? HB_JAW : HB_HEAD;
                float w0   = (w_jaw > 0.05f) ? w_jaw : 1.0f;
                float u = eng_lerpf(u_lo, u_hi, (float)i / (float)sl);
                float ao = ((rf < 0.10f) ? 0.93f : 1.0f) * sock_ao[r][i];
                hmesh_push_v(ctx->md, hs_out->pts[r][i], n, u, v_uv, shade_col(ctx, rcol, hs_out->pts[r][i], n, ao),
                             b0, HB_HEAD, w0);
            }
        }
        for (int r = 0; r < count - 1; r++) {
            for (int i = 0; i < sl; i++) {
                uint32_t a = base + (uint32_t)(r * stride + i);
                uint32_t b = base + (uint32_t)((r + 1) * stride + i);
                hmesh_push_tri(ctx->md, a, b, a + 1u);
                hmesh_push_tri(ctx->md, b, b + 1u, a + 1u);
            }
        }
    }
    /* Submental under-jaw & crown caps */
    for (int cap = 0; cap < 2; cap++) {
        int ri = (cap == 0) ? 0 : count - 1;
        float ny = (cap == 0) ? -1.0f : 1.0f;
        eng_vec3_t cpos = eng_v3(hc.x, 0.5f * (yf[ri] + yb[ri]), 0.5f * (zf[ri] + zb[ri]));
        float v_uv = ctx->use_atlas ? uvv[ri] : 0.96f;
        eng_vec4_t cc = shade_col(ctx, skin_vcol, cpos, eng_v3(0, ny, 0), cap == 0 ? 0.86f : 1.04f);
        uint8_t cb = (cap == 0) ? HB_JAW : HB_HEAD;
        uint32_t ctr = hmesh_push_v(ctx->md, cpos, eng_v3(0, ny, 0), u_lo, v_uv, cc, cb, HB_HEAD, cap == 0 ? 0.5f : 1.0f);
        uint32_t rim = (uint32_t)ctx->md->vert_count;
        for (int i = 0; i < sl; i++) hmesh_push_v(ctx->md, hs_out->pts[ri][i], eng_v3(0, ny, 0), u_lo, v_uv, cc, cb, HB_HEAD, cap == 0 ? 0.5f : 1.0f);
        for (int i = 0; i < sl; i++) {
            uint32_t v0 = rim + (uint32_t)i, v1 = rim + (uint32_t)((i + 1) % sl);
            hmesh_push_tri(ctx->md, ctr, cap == 0 ? v0 : v1, cap == 0 ? v1 : v0);
        }
    }

    /* Sculpted Ears (+/-X) aligned anatomically between eye line and nose base */
    eng_vec4_t skin_raw = {dna->skin_rgb.x, dna->skin_rgb.y, dna->skin_rgb.z, 1.0f};
    float ew = hr * eng_clampf(0.10f + 0.06f * ear_s, 0.06f, 0.20f);
    float eh = hr * eng_clampf(0.24f + 0.09f * ear_s, 0.16f, 0.38f);
    for (int s = 0; s < 2; s++) {
        float sgn = (s == 0 ? -1.0f : 1.0f);
        if (ctx->detail >= 3 && dna->style != ENG_HUMAN_WOODEN_MANNEQUIN && ctx->shade_mode != HSHADE_FLAT) {
            float eu = ctx->use_atlas ? (s == 0 ? 0.03f : 0.47f) : 0.96f;
            float ev = ctx->use_atlas ? 0.24f : 0.96f;
            append_helical_ear(ctx, eng_v3(hc.x + sgn * cheek_w * 0.95f, hc.y - hr * 0.25f, hc.z - hr * 0.02f),
                               sgn, ew * 1.18f, eh * 1.06f, hr, skin_vcol, eu, ev);
        } else {
            float sx = sgn * (cheek_w * 0.96f + ew * 0.18f);
            loft_ring_t ear_r[3] = {
                {eng_v3(hc.x + sx, hc.y - hr * 0.25f,             hc.z + hr * 0.02f), ew * 0.40f, hr * 0.07f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, skin_raw, 0.0f},
                {eng_v3(hc.x + sx, hc.y - hr * 0.25f + eh * 0.5f, hc.z + hr * 0.05f), ew * 0.65f, hr * 0.10f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, skin_raw, 0.0f},
                {eng_v3(hc.x + sx, hc.y - hr * 0.25f + eh,        hc.z + hr * 0.07f), ew * 0.45f, hr * 0.07f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, skin_raw, 0.0f}
            };
            append_lofted_tube(ctx, ear_r, 3, 0.96f, 0.96f, true, true);
        }
    }
}

/* --------------------------------------------------------------------------
 * Smooth Welded 3D Curve Tube (for silky hair tendrils, straps & ties)
 * -------------------------------------------------------------------------- */
static void append_curved_tube(const hbuild_ctx_t *ctx, const eng_vec3_t *pts, const float *rad_y,
                               const float *rad_z, int npts, int segs, eng_vec4_t col,
                               uint8_t bone, float u, float v) {
    int sl = segs + ctx->detail * 3;
    uint32_t base = (uint32_t)ctx->md->vert_count;
    int stride = sl + 1;
    for (int i = 0; i < npts; i++) {
        eng_vec3_t prev = pts[i > 0 ? i - 1 : 0];
        eng_vec3_t next = pts[i + 1 < npts ? i + 1 : npts - 1];
        eng_vec3_t tan = eng_v3_norm(eng_v3_sub(next, prev));
        eng_vec3_t ref = (fabsf(tan.z) < 0.85f) ? eng_v3(0, 0, -1) : eng_v3(0, 1, 0);
        eng_vec3_t b1 = eng_v3_norm(eng_v3_cross(ref, tan));
        eng_vec3_t b2 = eng_v3_norm(eng_v3_cross(tan, b1));
        for (int j = 0; j <= sl; j++) {
            float a = ((float)j / (float)sl) * 2.0f * ENG_HUMAN_PI;
            float ca = cosf(a), sa = sinf(a);
            eng_vec3_t off = eng_v3_add(eng_v3_scale(b1, ca * rad_y[i]), eng_v3_scale(b2, sa * rad_z[i]));
            eng_vec3_t p = eng_v3_add(pts[i], off);
            eng_vec3_t n = eng_v3_norm(eng_v3_add(eng_v3_scale(b1, ca), eng_v3_scale(b2, sa)));
            hmesh_push_v(ctx->md, p, n, u, v, shade_col(ctx, col, p, n, 1.0f), bone, bone, 1.0f);
        }
    }
    for (int i = 0; i < npts - 1; i++) {
        for (int j = 0; j < sl; j++) {
            uint32_t a = base + (uint32_t)(i * stride + j);
            uint32_t b = base + (uint32_t)((i + 1) * stride + j);
            hmesh_push_tri(ctx->md, a, a + 1u, b);
            hmesh_push_tri(ctx->md, b, a + 1u, b + 1u);
        }
    }
}

/* True 3D sculpted polygon nose welded onto head_surf_t: dorsal bridge, tip dome, flared alae, underside & recessed nostrils */
static float append_sculpted_nose(const hbuild_ctx_t *ctx, const eng_human_dna_t *dna,
                                  const head_surf_t *hs, float c_amp, float ey) {
    bool anime = (dna->style == ENG_HUMAN_ANIME_CEL || dna->style == ENG_HUMAN_CHIBI_TACTICS);
    bool chibi = (dna->style == ENG_HUMAN_CHIBI_TACTICS);
    float fem  = eng_clampf(dna->sex_bias, 0.0f, 1.0f);
    float nlen = caric_amp(dna->nose_len, c_amp, 1.05f);
    float nwid = caric_amp(dna->nose_width, c_amp, 0.85f);
    float hr   = hs->hr;
    eng_vec3_t hc = hs->hc;

    float proj   = hr * (chibi ? 0.085f : (anime ? 0.105f : eng_clampf(0.160f + 0.042f * nlen - 0.028f * fem, 0.118f, 0.245f)));
    float nw     = hs->cr_w * (anime ? 0.115f : eng_clampf(0.215f + 0.042f * nwid - 0.025f * fem, 0.170f, 0.285f));
    float tip_y  = ey - hr * (chibi ? 0.15f : (anime ? 0.18f : eng_clampf(0.235f + 0.035f * nlen - 0.015f * fem, 0.190f, 0.295f)));
    float root_y = ey + hr * (anime ? 0.055f : 0.095f);
    float mid_y  = eng_lerpf(root_y, tip_y, 0.54f);
    float base_y = tip_y - hr * (anime ? 0.042f : 0.058f);

    if (ctx->shade_mode != HSHADE_FLAT) {
        /* Continuous parametric 3D nose loft across all smooth tiers (6x6 on low -> 16x14 on near_realistic) */
        static const int k_nu[6] = { 6, 8, 10, 12, 14, 16 };
        static const int k_nv[6] = { 6, 8, 10, 10, 12, 14 };
        int di = ctx->detail < 0 ? 0 : (ctx->detail > 5 ? 5 : ctx->detail);
        int nu = k_nu[di], nv = k_nv[di];
        eng_vec3_t grid[16][18];
        eng_vec3_t gnrm[16][18];
        float ao_g[16][18];
        eng_vec4_t skin_vc = ctx->use_atlas ? (eng_vec4_t){1, 1, 1, 1} : (eng_vec4_t){dna->skin_rgb.x, dna->skin_rgb.y, dna->skin_rgb.z, 1.0f};
        if (c_amp > 0.45f && !anime && !ctx->use_atlas) {
            skin_vc.x = eng_clampf(skin_vc.x * 1.05f, 0.0f, 1.0f); skin_vc.y *= 0.92f; skin_vc.z *= 0.90f;
        }
        float hump = (nlen > 0.18f && !anime) ? 0.09f * nlen : (-0.06f * fem);
        float y_b0 = tip_y + hr * 0.044f;

        for (int iv = 0; iv <= nv; iv++) {
            float tv = (float)iv / (float)nv; /* 0 = flush glabella/nasion, 0.62 = supratip, 0.78 = soft lobule apex, 1.0 = columella weld */
            float py, d_prof;
            if (tv <= 0.62f) {
                float s = tv / 0.62f;
                float ss = s * s * (3.0f - 2.0f * s);
                py = eng_lerpf(root_y, y_b0, s);
                d_prof = eng_lerpf(s, ss, 0.35f) * 0.85f + hump * sinf(s * ENG_HUMAN_PI);
            } else {
                /* C1 cubic Bezier rounding gently over a circular bulbous nasal tip down into the columella */
                float t = (tv - 0.62f) / 0.38f;
                float it = 1.0f - t;
                float b0 = it * it * it, b1 = 3.0f * it * it * t, b2 = 3.0f * it * t * t, b3 = t * t * t;
                py     = b0 * y_b0 + b1 * (tip_y - hr * 0.010f) + b2 * (base_y - hr * 0.004f) + b3 * base_y;
                d_prof = b0 * 0.85f + b1 * 0.99f + b2 * 0.64f + b3 * 0.0f;
            }
            float w_prof = (tv < 0.45f) ? eng_lerpf(0.66f, 0.58f, tv / 0.45f)
                         : (tv < 0.80f) ? eng_lerpf(0.58f, 1.12f, (tv - 0.45f) / 0.35f)
                                        : eng_lerpf(1.12f, 0.84f, (tv - 0.80f) / 0.20f);
            float tv_tip = eng_clampf((tv - 0.35f) / 0.45f, 0.0f, 1.0f);
            for (int iu = 0; iu <= nu; iu++) {
                float u = ((float)iu / (float)nu) * 2.0f - 1.0f;
                float au = fabsf(u);
                float px = hc.x + u * nw * w_prof;
                float z_surf = head_front_z(hs, px, py);
                /* C1 tangent-continuous cos^2 cheek weld (zero hard vertical wall at |u|=1) + rounded bridge & 3D alar wings */
                float c_u = cosf(u * ENG_HUMAN_PI * 0.5f);
                float u_bell = c_u * c_u;
                float u_ridge = eng_lerpf(u_bell * (0.65f + 0.35f * c_u), u_bell, tv_tip);
                float v_bell = (tv < 0.14f) ? (sinf((tv / 0.14f) * ENG_HUMAN_PI * 0.5f))
                             : (tv > 0.92f ? sinf(((1.0f - tv) / 0.08f) * ENG_HUMAN_PI * 0.5f) : 1.0f);
                float tip_b = expf(-(u * u * 3.8f + (tv - 0.75f) * (tv - 0.75f) * 34.0f)) * (anime ? 0.04f : 0.10f);
                float alar  = anime ? 0.0f : expf(-((au - 0.56f) * (au - 0.56f) * 14.0f + (tv - 0.82f) * (tv - 0.82f) * 32.0f)) * u_bell;
                float crease = anime ? 0.0f : expf(-((au - 0.39f) * (au - 0.39f) * 65.0f + (tv - 0.79f) * (tv - 0.79f) * 48.0f));
                /* Recessed 3D nostril pockets tucked cleanly on the underside (tv > 0.84) */
                float nost = (!anime && tv > 0.84f)
                           ? expf(-((au - 0.38f) * (au - 0.38f) * 48.0f + (tv - 0.91f) * (tv - 0.91f) * 160.0f)) : 0.0f;
                float dz = proj * (d_prof * u_ridge + tip_b * u_bell + 0.58f * alar - 0.05f * crease) * v_bell;
                float dy_n = nost * hr * 0.016f;
                float z_weld = (au > 0.99f || tv < 0.01f || tv > 0.99f) ? (0.002f * hr) : 0.0f;
                grid[iv][iu] = eng_v3(px, py + dy_n, z_surf - dz + nost * proj * 0.28f + z_weld);
                ao_g[iv][iu] = eng_clampf(1.0f - 0.48f * nost - 0.07f * crease - (tv > 0.80f ? 0.08f * (tv - 0.80f) / 0.20f : 0.0f), 0.46f, 1.0f);
            }
        }
        uint32_t vbase = (uint32_t)ctx->md->vert_count;
        int stride = nu + 1;
        for (int iv = 0; iv <= nv; iv++) {
            int vp = iv > 0 ? iv - 1 : 0, vn = iv < nv ? iv + 1 : nv;
            float tv = (float)iv / (float)nv;
            for (int iu = 0; iu <= nu; iu++) {
                int up = iu > 0 ? iu - 1 : 0, un = iu < nu ? iu + 1 : nu;
                float u = ((float)iu / (float)nu) * 2.0f - 1.0f;
                eng_vec3_t du = eng_v3_sub(grid[iv][un], grid[iv][up]);
                eng_vec3_t dv = eng_v3_sub(grid[vn][iu], grid[vp][iu]);
                /* True 3D geometric normals (+X right, -Y underside, -Z bridge) with zero flattening! */
                eng_vec3_t n = eng_v3_cross(du, dv);
                n = eng_v3_norm(eng_v3_len(n) > 1e-7f ? n : eng_v3(u * 0.65f, tv > 0.80f ? -0.75f : 0.0f, -0.70f));
                gnrm[iv][iu] = n;
                float u_uv = ctx->use_atlas ? (0.25f + u * 0.055f) : 0.96f;
                float v_uv = ctx->use_atlas ? (0.23f + tv * 0.11f) : 0.96f;
                hmesh_push_v(ctx->md, grid[iv][iu], n, u_uv, v_uv, shade_col(ctx, skin_vc, grid[iv][iu], n, ao_g[iv][iu]), HB_HEAD, HB_HEAD, 1.0f);
            }
        }
        for (int iv = 0; iv < nv; iv++) {
            for (int iu = 0; iu < nu; iu++) {
                uint32_t a = vbase + (uint32_t)(iv * stride + iu);
                uint32_t b = vbase + (uint32_t)((iv + 1) * stride + iu);
                eng_vec3_t nr = eng_v3_norm(eng_v3_add(eng_v3_add(gnrm[iv][iu], gnrm[iv + 1][iu]),
                                                       eng_v3_add(gnrm[iv][iu + 1], gnrm[iv + 1][iu + 1])));
                push_oriented_tri(ctx->md, a, b, a + 1u, nr);
                push_oriented_tri(ctx->md, a + 1u, b, b + 1u, nr);
            }
        }
        return base_y;
    }

    /* Crisp faceted 3D prism nose for HSHADE_FLAT (faceted_crystal) */
    eng_vec4_t skin = {dna->skin_rgb.x, dna->skin_rgb.y, dna->skin_rgb.z, 1.0f};
    eng_vec4_t tip_c  = {eng_clampf(skin.x * 1.05f, 0.0f, 1.0f), eng_clampf(skin.y * 1.02f, 0.0f, 1.0f), eng_clampf(skin.z * 1.02f, 0.0f, 1.0f), 1.0f};
    eng_vec4_t side_c = {skin.x * 0.90f, skin.y * 0.87f, skin.z * 0.88f, 1.0f};
    eng_vec4_t und_c  = {skin.x * 0.78f, skin.y * 0.74f, skin.z * 0.76f, 1.0f};

    float pad = 0.002f * hr;
    eng_vec3_t v_root = eng_v3(hc.x, root_y, head_front_z(hs, hc.x, root_y) - pad - proj * 0.14f);
    eng_vec3_t v_rl   = eng_v3(hc.x - nw * 0.50f, root_y - hr * 0.02f, head_front_z(hs, hc.x - nw * 0.50f, root_y - hr * 0.02f) + pad);
    eng_vec3_t v_rr   = eng_v3(hc.x + nw * 0.50f, root_y - hr * 0.02f, head_front_z(hs, hc.x + nw * 0.50f, root_y - hr * 0.02f) + pad);
    eng_vec3_t v_mid  = eng_v3(hc.x, mid_y, head_front_z(hs, hc.x, mid_y) - proj * 0.58f);
    eng_vec3_t v_tip  = eng_v3(hc.x, tip_y, head_front_z(hs, hc.x, tip_y) - proj);
    eng_vec3_t v_tipl = eng_v3(hc.x - nw * 0.38f, tip_y - hr * 0.01f, head_front_z(hs, hc.x, tip_y) - proj * 0.76f);
    eng_vec3_t v_tipr = eng_v3(hc.x + nw * 0.38f, tip_y - hr * 0.01f, head_front_z(hs, hc.x, tip_y) - proj * 0.76f);
    eng_vec3_t v_wl   = eng_v3(hc.x - nw, tip_y - hr * 0.042f, head_front_z(hs, hc.x - nw, tip_y - hr * 0.042f) + pad);
    eng_vec3_t v_wr   = eng_v3(hc.x + nw, tip_y - hr * 0.042f, head_front_z(hs, hc.x + nw, tip_y - hr * 0.042f) + pad);
    eng_vec3_t v_base = eng_v3(hc.x, base_y, head_front_z(hs, hc.x, base_y) + pad);

    eng_vec3_t n_fwd = eng_v3_norm(eng_v3(0.0f, 0.14f, -0.99f));
    eng_vec3_t n_sl  = eng_v3_norm(eng_v3(-0.76f, 0.08f, -0.64f));
    eng_vec3_t n_sr  = eng_v3_norm(eng_v3( 0.76f, 0.08f, -0.64f));
    eng_vec3_t n_und = eng_v3_norm(eng_v3(0.0f, -0.84f, -0.54f));

    uint32_t i_rt = hmesh_push_v(ctx->md, v_root, n_fwd, 0.96f, 0.96f, shade_col(ctx, skin,  v_root, n_fwd, 1.0f),  HB_HEAD, HB_HEAD, 1.0f);
    uint32_t i_rl = hmesh_push_v(ctx->md, v_rl,   n_sl,  0.96f, 0.96f, shade_col(ctx, side_c, v_rl,  n_sl,  0.98f), HB_HEAD, HB_HEAD, 1.0f);
    uint32_t i_rr = hmesh_push_v(ctx->md, v_rr,   n_sr,  0.96f, 0.96f, shade_col(ctx, side_c, v_rr,  n_sr,  0.98f), HB_HEAD, HB_HEAD, 1.0f);
    uint32_t i_md = hmesh_push_v(ctx->md, v_mid,  n_fwd, 0.96f, 0.96f, shade_col(ctx, tip_c, v_mid,  n_fwd, 1.02f), HB_HEAD, HB_HEAD, 1.0f);
    uint32_t i_tp = hmesh_push_v(ctx->md, v_tip,  n_fwd, 0.96f, 0.96f, shade_col(ctx, tip_c, v_tip,  n_fwd, 1.04f), HB_HEAD, HB_HEAD, 1.0f);
    uint32_t i_tl = hmesh_push_v(ctx->md, v_tipl, n_sl,  0.96f, 0.96f, shade_col(ctx, tip_c, v_tipl, n_sl,  1.0f),  HB_HEAD, HB_HEAD, 1.0f);
    uint32_t i_tr = hmesh_push_v(ctx->md, v_tipr, n_sr,  0.96f, 0.96f, shade_col(ctx, tip_c, v_tipr, n_sr,  1.0f),  HB_HEAD, HB_HEAD, 1.0f);
    uint32_t i_wl = hmesh_push_v(ctx->md, v_wl,   n_sl,  0.96f, 0.96f, shade_col(ctx, side_c, v_wl,  n_sl,  0.96f), HB_HEAD, HB_HEAD, 1.0f);
    uint32_t i_wr = hmesh_push_v(ctx->md, v_wr,   n_sr,  0.96f, 0.96f, shade_col(ctx, side_c, v_wr,  n_sr,  0.96f), HB_HEAD, HB_HEAD, 1.0f);
    uint32_t u_tp = hmesh_push_v(ctx->md, v_tip,  n_und, 0.96f, 0.96f, shade_col(ctx, und_c, v_tip,  n_und, 0.92f), HB_HEAD, HB_HEAD, 1.0f);
    uint32_t u_tl = hmesh_push_v(ctx->md, v_tipl, n_und, 0.96f, 0.96f, shade_col(ctx, und_c, v_tipl, n_und, 0.90f), HB_HEAD, HB_HEAD, 1.0f);
    uint32_t u_tr = hmesh_push_v(ctx->md, v_tipr, n_und, 0.96f, 0.96f, shade_col(ctx, und_c, v_tipr, n_und, 0.90f), HB_HEAD, HB_HEAD, 1.0f);
    uint32_t u_wl = hmesh_push_v(ctx->md, v_wl,   n_und, 0.96f, 0.96f, shade_col(ctx, und_c, v_wl,   n_und, 0.88f), HB_HEAD, HB_HEAD, 1.0f);
    uint32_t u_wr = hmesh_push_v(ctx->md, v_wr,   n_und, 0.96f, 0.96f, shade_col(ctx, und_c, v_wr,   n_und, 0.88f), HB_HEAD, HB_HEAD, 1.0f);
    uint32_t u_bs = hmesh_push_v(ctx->md, v_base, n_und, 0.96f, 0.96f, shade_col(ctx, und_c, v_base, n_und, 0.86f), HB_HEAD, HB_HEAD, 1.0f);

    push_oriented_tri(ctx->md, i_rt, i_rl, i_md, n_sl);
    push_oriented_tri(ctx->md, i_rt, i_md, i_rr, n_sr);
    push_oriented_tri(ctx->md, i_rl, i_tl, i_md, n_sl);
    push_oriented_tri(ctx->md, i_rr, i_md, i_tr, n_sr);
    push_oriented_tri(ctx->md, i_md, i_tl, i_tp, n_fwd);
    push_oriented_tri(ctx->md, i_md, i_tp, i_tr, n_fwd);
    push_oriented_tri(ctx->md, i_rl, i_wl, i_tl, n_sl);
    push_oriented_tri(ctx->md, i_rr, i_tr, i_wr, n_sr);
    push_oriented_tri(ctx->md, u_tp, u_tl, u_bs, n_und);
    push_oriented_tri(ctx->md, u_tp, u_bs, u_tr, n_und);
    push_oriented_tri(ctx->md, u_tl, u_wl, u_bs, n_und);
    push_oriented_tri(ctx->md, u_tr, u_bs, u_wr, n_und);
    return base_y;
}

static float eye_sphere_z(float ex, float ey, float ez_c, float eye_r, float px, float py) {
    float dx = px - ex, dy = py - ey;
    float r2 = eye_r * eye_r - dx * dx - dy * dy;
    return ez_c - sqrtf(fmaxf(r2, 1e-6f));
}

/* --------------------------------------------------------------------------
 * True 3D Sculpted Facial Polygons (ALL 10 Styles x ALL 6 Tiers!)
 * Recessed 3D Spherical Eyeballs + Corneal Dome + Volumetric Wrapping Upper &
 * Lower Eyelid Hoods + Supratarsal Crease + 3D Curling Lashes + 3D Brow
 * Ridges + Continuous 3D Nose + Volumetric Tubular Rolled Lips & Teeth.
 * -------------------------------------------------------------------------- */
static void append_face_features(const hbuild_ctx_t *ctx, const eng_human_dna_t *dna,
                                 const head_surf_t *hs, float c_amp) {
    bool anime = (dna->style == ENG_HUMAN_ANIME_CEL || dna->style == ENG_HUMAN_CHIBI_TACTICS);
    bool chibi = (dna->style == ENG_HUMAN_CHIBI_TACTICS);
    bool wood  = (dna->style == ENG_HUMAN_WOODEN_MANNEQUIN);
    bool noir  = (dna->style == ENG_HUMAN_NOIR_ANGULAR);
    bool hi_eye = (ctx->detail >= 2 && !wood);
    float fem  = eng_clampf(dna->sex_bias, 0.0f, 1.0f);
    float brow = caric_amp(dna->brow_ridge, c_amp, 0.8f);
    float hr   = hs->hr;
    float fw   = hs->cr_w;
    eng_vec3_t hc = hs->hc;

    bool expr_smile = strcmp(dna->expression, "smile") == 0;
    bool expr_smirk = strcmp(dna->expression, "smirk") == 0;
    bool expr_scowl = strcmp(dna->expression, "scowl") == 0;
    bool expr_surp  = strcmp(dna->expression, "surprised") == 0;
    bool expr_weary = strcmp(dna->expression, "weary") == 0;

    bool real_eye = (!anime && dna->style != ENG_HUMAN_CARICATURE);
    float ex_mag = fw * (chibi ? 0.42f : (anime ? 0.41f : (real_eye ? 0.375f : 0.39f)));
    float ey     = hc.y - hr * (chibi ? 0.07f : (anime ? 0.05f : (0.015f + 0.018f * fem)));
    float ew     = fw * (chibi ? 0.285f : (anime ? 0.265f : (real_eye ? (0.194f + 0.012f * fem) : (0.220f + 0.015f * fem))))
                 * eng_clampf(1.0f + (real_eye ? 0.08f : 0.12f) * dna->eye_size, 0.88f, 1.16f);
    float open_k = expr_surp ? 1.32f : (expr_weary ? 0.72f : (expr_smile ? 0.88f : (expr_smirk ? 0.92f : 1.0f)));
    float eh     = ew * (chibi ? 0.82f : (anime ? 0.74f : (real_eye ? (0.37f + 0.045f * fem) : (0.52f + 0.06f * fem)))) * open_k;

    float gloss_uv = (ctx->detail >= 2 && ctx->use_atlas) ? 0.985f : 0.96f;
    eng_vec4_t sclera_hi = wood ? (eng_vec4_t){0.74f, 0.58f, 0.40f, 1.0f}
                         : (noir ? (eng_vec4_t){0.90f, 0.91f, 0.94f, 1.0f}
                                 : (eng_vec4_t){0.97f, 0.96f, 0.95f, 1.0f});
    eng_vec4_t iris_base = wood ? (eng_vec4_t){0.38f, 0.24f, 0.13f, 1.0f}
                         : (noir ? (eng_vec4_t){0.20f, 0.23f, 0.28f, 1.0f}
                                 : (eng_vec4_t){eng_clampf(dna->eye_rgb.x * 0.90f + 0.04f, 0.06f, 0.84f),
                                                eng_clampf(dna->eye_rgb.y * 0.90f + 0.04f, 0.06f, 0.84f),
                                                eng_clampf(dna->eye_rgb.z * 0.90f + 0.04f, 0.06f, 0.84f), 1.0f});
    eng_vec4_t pupil_c = wood ? (eng_vec4_t){0.18f, 0.10f, 0.05f, 1.0f} : (eng_vec4_t){0.025f, 0.025f, 0.04f, 1.0f};
    eng_vec4_t glint_c = wood ? (eng_vec4_t){0.92f, 0.80f, 0.62f, 1.0f} : (eng_vec4_t){1.00f, 1.00f, 1.00f, 1.0f};
    eng_vec4_t lash_c  = wood ? (eng_vec4_t){0.30f, 0.18f, 0.10f, 1.0f} : (eng_vec4_t){0.05f, 0.04f, 0.06f, 1.0f};
    eng_vec4_t brow_c  = wood ? (eng_vec4_t){0.40f, 0.26f, 0.15f, 1.0f}
                              : (eng_vec4_t){eng_lerpf(dna->hair_rgb.x, 0.16f, 0.48f),
                                             eng_lerpf(dna->hair_rgb.y, 0.12f, 0.48f),
                                             eng_lerpf(dna->hair_rgb.z, 0.09f, 0.48f), 1.0f};
    eng_vec4_t skin_vc = ctx->use_atlas ? (eng_vec4_t){1.0f, 1.0f, 1.0f, 1.0f}
                                        : (eng_vec4_t){dna->skin_rgb.x, dna->skin_rgb.y, dna->skin_rgb.z, 1.0f};
    eng_vec4_t tear_c  = {eng_lerpf(dna->skin_rgb.x, 0.86f, 0.42f), eng_lerpf(dna->skin_rgb.y, 0.50f, 0.42f), eng_lerpf(dna->skin_rgb.z, 0.50f, 0.42f), 1.0f};

    /* 1. True 3D Sculpted Nose */
    float nose_base_y = append_sculpted_nose(ctx, dna, hs, c_amp, ey);

    /* 2. True 3D Spherical Eyeballs Recessed in Sockets + Volumetric Wrapping Eyelids + 3D Lashes + 3D Brow Ridges */
    static const int k_eseg[6] = { 10, 12, 16, 18, 20, 24 };
    static const int k_lseg[6] = {  8, 10, 12, 16, 18, 22 };
    int di = ctx->detail < 0 ? 0 : (ctx->detail > 5 ? 5 : ctx->detail);
    int n_eu = k_eseg[di];
    int n_eye = k_lseg[di];

    for (int side = -1; side <= 1; side += 2) {
        float sgn = (float)side;
        float ex = hc.x + sgn * ex_mag;
        float tilt = (anime ? 0.04f : (0.025f + 0.035f * fem)) - (expr_weary ? 0.09f : 0.0f);
        float low_k = expr_smile ? 0.64f : 0.76f;

        /* 2a. True 3D Spherical Eyeball Dome seated INSIDE the recessed orbital socket */
        float eye_r  = ew * (anime ? 1.24f : 1.18f);
        float z_sock = head_front_z(hs, ex, ey);
        float z_apex = z_sock - hr * (anime ? 0.028f : 0.036f);
        float ez_c   = z_apex + eye_r;
        float gaze_y = ey + (expr_surp ? 0.0f : (real_eye ? 0.04f : 0.02f) * eh);
        float phi_ir = anime ? 0.56f : (real_eye ? 0.46f : 0.49f);
        float phi_pu = phi_ir * (anime ? 0.45f : 0.39f);
        float phis[7] = { 0.0f, phi_pu, eng_lerpf(phi_pu, phi_ir, 0.46f), phi_ir * 0.92f, phi_ir * 1.05f, 0.68f, 0.90f };
        uint32_t eb[7][26];
        eng_vec3_t ebn[7][26];

        for (int rv = 0; rv < 7; rv++) {
            float phi = phis[rv];
            float sp = sinf(phi), cp = cosf(phi);
            float cor_bulge = (phi <= phi_ir * 1.05f)
                            ? (hr * 0.011f * cosf((phi / (phi_ir * 1.05f)) * ENG_HUMAN_PI * 0.5f)) : 0.0f;
            for (int j = 0; j <= n_eu; j++) {
                float th = ((float)j / (float)n_eu) * 2.0f * ENG_HUMAN_PI;
                float ct = cosf(th), st = sinf(th);
                float px = ex + eye_r * sp * ct;
                float py = gaze_y + eye_r * sp * st;
                float pz = ez_c - eye_r * cp - cor_bulge;
                if (rv >= 5) {
                    /* Tuck outer sclera beyond the lid aperture smoothly behind the orbital rim so it never peeks under the cheek */
                    float u_loc = eng_clampf((px - ex) / fmaxf(ew, 1e-4f), -1.0f, 1.0f);
                    float env_l = fmaxf(0.0f, 1.0f - u_loc * u_loc);
                    float y_hi_ap = ey + eh * env_l + 0.010f * hr;
                    float y_lo_ap = ey - eh * low_k * env_l - 0.008f * hr;
                    if (rv == 6 || py > y_hi_ap || py < y_lo_ap) {
                        pz = fmaxf(pz, head_front_z(hs, px, py) + 0.006f * hr);
                    }
                }
                eng_vec3_t n = eng_v3_norm(eng_v3(sp * ct, sp * st, -cp));
                eng_vec4_t c = sclera_hi;
                float ao = 1.0f;
                if (rv <= 1) {
                    c = pupil_c;
                } else if (rv <= 3) {
                    float fiber = hi_eye ? ((j & 1) ? 1.11f : 0.90f) : 1.0f;
                    float glow  = (rv == 2 ? (1.14f - 0.18f * st) : (0.90f - 0.28f * st)) * fiber;
                    float lid_s = (st > 0.20f) ? (1.0f - 0.30f * (st - 0.20f) / 0.80f) : 1.0f;
                    c = (eng_vec4_t){eng_clampf(iris_base.x * glow * lid_s, 0.0f, 1.0f),
                                     eng_clampf(iris_base.y * glow * lid_s, 0.0f, 1.0f),
                                     eng_clampf(iris_base.z * glow * lid_s, 0.0f, 1.0f), 1.0f};
                } else if (rv == 4) {
                    float lim = anime ? 0.44f : 0.30f;
                    c = (eng_vec4_t){iris_base.x * lim, iris_base.y * lim, iris_base.z * lim, 1.0f};
                } else {
                    /* Sclera naturally shadows under upper eyelid & at socket corners; warm pink medial caruncle */
                    ao = eng_clampf(1.0f - 0.22f * fmaxf(st, 0.0f) - 0.16f * (rv == 6 ? 1.0f : 0.35f), 0.56f, 1.0f);
                    if (!anime && !wood && -sgn * ct > 0.68f && fabsf(st) < 0.48f) {
                        float cf = eng_clampf((-sgn * ct - 0.68f) / 0.32f, 0.0f, 1.0f) * 0.72f;
                        c = (eng_vec4_t){eng_lerpf(sclera_hi.x, 0.86f, cf), eng_lerpf(sclera_hi.y, 0.44f, cf), eng_lerpf(sclera_hi.z, 0.46f, cf), 1.0f};
                    }
                }
                ebn[rv][j] = n;
                eb[rv][j] = hmesh_push_v(ctx->md, eng_v3(px, py, pz), n, gloss_uv, gloss_uv,
                                         shade_col(ctx, c, eng_v3(px, py, pz), n, ao), HB_HEAD, HB_HEAD, 1.0f);
            }
        }
        for (int rv = 0; rv < 6; rv++) {
            for (int j = 0; j < n_eu; j++) {
                eng_vec3_t nr = eng_v3_norm(eng_v3_add(ebn[rv][j], ebn[rv + 1][j]));
                if (rv == 0) {
                    push_oriented_tri(ctx->md, eb[0][0], eb[1][j], eb[1][j + 1], nr);
                } else {
                    push_oriented_tri(ctx->md, eb[rv][j], eb[rv + 1][j], eb[rv][j + 1], nr);
                    push_oriented_tri(ctx->md, eb[rv][j + 1], eb[rv + 1][j], eb[rv + 1][j + 1], nr);
                }
            }
        }
        /* Subtle spherical corneal catchlight resting right on the corneal dome */
        float gl_r = eye_r * (anime ? 0.12f : 0.052f);
        float gl_x = ex - eye_r * 0.13f, gl_y = gaze_y + eye_r * 0.11f;
        float gl_z = eye_sphere_z(ex, gaze_y, ez_c, eye_r, gl_x, gl_y) - hr * 0.0115f;
        eng_vec3_t gn0 = eng_v3_norm(eng_v3(-0.15f, 0.15f, -0.97f));
        uint32_t gc = hmesh_push_v(ctx->md, eng_v3(gl_x, gl_y, gl_z), gn0, gloss_uv, gloss_uv, glint_c, HB_HEAD, HB_HEAD, 1.0f);
        uint32_t grv[7];
        for (int j = 0; j <= 6; j++) {
            float a = ((float)j / 6.0f) * 2.0f * ENG_HUMAN_PI;
            float gx = gl_x + cosf(a) * gl_r, gy = gl_y + sinf(a) * gl_r;
            float gz = eye_sphere_z(ex, gaze_y, ez_c, eye_r, gx, gy) - hr * 0.011f;
            grv[j] = hmesh_push_v(ctx->md, eng_v3(gx, gy, gz), gn0, gloss_uv, gloss_uv, glint_c, HB_HEAD, HB_HEAD, 1.0f);
        }
        for (int j = 0; j < 6; j++) push_oriented_tri(ctx->md, gc, grv[j], grv[j + 1], gn0);

        /* 2b. True 3D Volumetric Wrapping Upper Eyelid Hood (5 Rows: Inner Margin -> Lid Thickness Shelf -> Tarsal Dome -> Supratarsal Crease -> Brow Blend) */
        float lid_u = ctx->use_atlas ? (side < 0 ? 0.20f : 0.30f) : 0.96f;
        float lid_v = ctx->use_atlas ? 0.22f : 0.96f;
        eng_vec3_t ul_p[5][26], ul_n[5][26];
        uint32_t   ul_v[5][26];
        float      ul_ao[5] = { 0.44f, 0.88f, 1.03f, 0.70f, 1.00f };
        for (int k = 0; k <= n_eye; k++) {
            float u = ((float)k / (float)n_eye) * 2.12f - 1.06f;
            float uc = eng_clampf(u, -1.0f, 1.0f);
            float env = fmaxf(0.0f, 1.0f - uc * uc);
            float px = ex + sgn * u * ew;
            float y_up = ey + uc * tilt * eh + eh * env * (1.0f - 0.10f * uc);
            float lid_t = hr * (anime ? 0.014f : 0.028f) * (0.25f + 0.75f * env);
            float y2 = y_up + eh * (0.48f + 0.08f * fem) * (0.30f + 0.70f * env);
            float y3 = y_up + eh * (0.80f + 0.12f * fem) * (0.35f + 0.65f * env);
            float y4 = y3 + eh * 0.64f;

            float zb0 = eye_sphere_z(ex, gaze_y, ez_c, eye_r, px, y_up);
            float zb2 = eye_sphere_z(ex, gaze_y, ez_c, eye_r, px, y2);
            float zb3 = eye_sphere_z(ex, gaze_y, ez_c, eye_r, px, y3);
            float zh1 = head_front_z(hs, px, y_up);
            float zh2 = head_front_z(hs, px, y2);
            float zh3 = head_front_z(hs, px, y3);
            float zh4 = head_front_z(hs, px, y4);

            ul_p[0][k] = eng_v3(px, y_up - 0.002f * hr, zb0 - 0.0025f * hr);
            ul_p[1][k] = eng_v3(px, y_up + 0.002f * hr, fminf(zb0, zh1) - lid_t);
            ul_p[2][k] = eng_v3(px, y2,                 fminf(zb2, zh2) - lid_t * 1.18f);
            ul_p[3][k] = eng_v3(px, y3,                 fminf(zb3 - 0.004f * hr, zh3 - 0.004f * hr));
            ul_p[4][k] = eng_v3(px, y4,                 zh4 + 0.0015f * hr);
        }
        for (int r = 0; r < 5; r++) {
            int rp = r > 0 ? r - 1 : 0, rn = r < 4 ? r + 1 : 4;
            for (int k = 0; k <= n_eye; k++) {
                int kp = k > 0 ? k - 1 : 0, kn = k < n_eye ? k + 1 : n_eye;
                eng_vec3_t du = eng_v3_sub(ul_p[r][kn], ul_p[r][kp]);
                eng_vec3_t dv = eng_v3_sub(ul_p[rn][k], ul_p[rp][k]);
                eng_vec3_t n = (sgn > 0.0f) ? eng_v3_cross(dv, du) : eng_v3_cross(du, dv);
                n = eng_v3_norm(eng_v3_len(n) > 1e-7f ? n : eng_v3(0.0f, r == 0 ? -0.55f : 0.15f, -0.85f));
                ul_n[r][k] = n;
                ul_v[r][k] = hmesh_push_v(ctx->md, ul_p[r][k], n, lid_u, lid_v,
                                          shade_col(ctx, skin_vc, ul_p[r][k], n, ul_ao[r]), HB_HEAD, HB_HEAD, 1.0f);
            }
        }
        for (int r = 0; r < 4; r++) {
            for (int k = 0; k < n_eye; k++) {
                eng_vec3_t nr = eng_v3_norm(eng_v3_add(ul_n[r][k], ul_n[r + 1][k]));
                push_oriented_tri(ctx->md, ul_v[r][k], ul_v[r + 1][k], ul_v[r][k + 1], nr);
                push_oriented_tri(ctx->md, ul_v[r][k + 1], ul_v[r + 1][k], ul_v[r + 1][k + 1], nr);
            }
        }

        /* 2c. True 3D Volumetric Wrapping Lower Eyelid + Glossy Tear Waterline + Tarsal Cushion (4 Rows) */
        eng_vec3_t ll_p[4][26], ll_n[4][26];
        uint32_t   ll_v[4][26];
        float      ll_ao[4] = { 0.96f, 1.05f, 0.96f, 1.00f };
        for (int k = 0; k <= n_eye; k++) {
            float u = ((float)k / (float)n_eye) * 2.12f - 1.06f;
            float uc = eng_clampf(u, -1.0f, 1.0f);
            float env = fmaxf(0.0f, 1.0f - uc * uc);
            float px = ex + sgn * u * ew;
            float y_lo = ey + uc * tilt * eh - eh * low_k * env;
            float lid_t = hr * (anime ? 0.010f : 0.021f) * (0.25f + 0.75f * env);
            float y2 = y_lo - eh * 0.42f * (0.30f + 0.70f * env);
            float y3 = y2 - eh * 0.56f;

            float zb0 = eye_sphere_z(ex, gaze_y, ez_c, eye_r, px, y_lo);
            float zb2 = eye_sphere_z(ex, gaze_y, ez_c, eye_r, px, y2);
            float zh1 = head_front_z(hs, px, y_lo);
            float zh2 = head_front_z(hs, px, y2);
            float zh3 = head_front_z(hs, px, y3);

            ll_p[0][k] = eng_v3(px, y_lo + 0.002f * hr, zb0 - 0.0025f * hr);
            ll_p[1][k] = eng_v3(px, y_lo - 0.002f * hr, fminf(zb0, zh1) - lid_t * 0.85f);
            ll_p[2][k] = eng_v3(px, y2,                 fminf(zb2, zh2) - lid_t * 0.96f);
            ll_p[3][k] = eng_v3(px, y3,                 zh3 + 0.0015f * hr);
        }
        for (int r = 0; r < 4; r++) {
            int rp = r > 0 ? r - 1 : 0, rn = r < 3 ? r + 1 : 3;
            for (int k = 0; k <= n_eye; k++) {
                int kp = k > 0 ? k - 1 : 0, kn = k < n_eye ? k + 1 : n_eye;
                eng_vec3_t du = eng_v3_sub(ll_p[r][kn], ll_p[r][kp]);
                eng_vec3_t dv = eng_v3_sub(ll_p[rn][k], ll_p[rp][k]);
                eng_vec3_t n = (sgn > 0.0f) ? eng_v3_cross(du, dv) : eng_v3_cross(dv, du);
                n = eng_v3_norm(eng_v3_len(n) > 1e-7f ? n : eng_v3(0.0f, r == 0 ? 0.58f : -0.18f, -0.85f));
                ll_n[r][k] = n;
                eng_vec4_t lc = (r == 0 && !anime && !wood) ? tear_c : skin_vc;
                float lu = (r == 0 && !anime && !wood) ? gloss_uv : lid_u;
                float lv = (r == 0 && !anime && !wood) ? gloss_uv : lid_v;
                ll_v[r][k] = hmesh_push_v(ctx->md, ll_p[r][k], n, lu, lv,
                                          shade_col(ctx, lc, ll_p[r][k], n, ll_ao[r]), HB_HEAD, HB_HEAD, 1.0f);
            }
        }
        for (int r = 0; r < 3; r++) {
            for (int k = 0; k < n_eye; k++) {
                eng_vec3_t nr = eng_v3_norm(eng_v3_add(ll_n[r][k], ll_n[r + 1][k]));
                push_oriented_tri(ctx->md, ll_v[r][k], ll_v[r + 1][k], ll_v[r][k + 1], nr);
                push_oriented_tri(ctx->md, ll_v[r][k + 1], ll_v[r + 1][k], ll_v[r + 1][k + 1], nr);
            }
        }

        /* 2d. 3D Curling Upper Eyelash Fringe projecting out from the outer upper lid rim (ul_p[1]) */
        float lash_h = eh * (anime ? 0.28f : (0.17f + 0.13f * fem));
        uint32_t ls_in[26], ls_out[26];
        eng_vec3_t n_lash = eng_v3_norm(eng_v3(sgn * 0.14f, 0.35f, -0.92f));
        for (int k = 0; k <= n_eye; k++) {
            float t = (float)k / (float)n_eye;
            float env = sinf(t * ENG_HUMAN_PI);
            float wing = (t > 0.80f) ? ((t - 0.80f) * (anime ? 1.8f : 1.3f * fem) * eh) : 0.0f;
            eng_vec3_t p0 = ul_p[1][k];
            float thick = lash_h * (0.24f + 0.76f * env);
            eng_vec3_t p1 = eng_v3(p0.x + sgn * wing * 0.35f, p0.y + thick * 0.65f + wing * 0.55f, p0.z - hr * (0.012f + 0.009f * fem) * env);
            ls_in[k]  = hmesh_push_v(ctx->md, eng_v3(p0.x, p0.y - 0.0015f * hr, p0.z - 0.0015f * hr), n_lash, 0.96f, 0.96f, lash_c, HB_HEAD, HB_HEAD, 1.0f);
            ls_out[k] = hmesh_push_v(ctx->md, p1, n_lash, 0.96f, 0.96f, lash_c, HB_HEAD, HB_HEAD, 1.0f);
            if (ctx->detail >= 4 && !wood && k >= 3 && k <= n_eye - 1 && (k % 2 == 0)) {
                float fl = eh * (0.15f + 0.18f * fem) * (0.45f + 0.55f * t);
                eng_vec3_t tip = eng_v3(p1.x + sgn * fl * 0.40f, p1.y + fl * 0.75f, p1.z - fl * 0.45f);
                uint32_t lt0 = hmesh_push_v(ctx->md, eng_v3(p0.x - ew * 0.022f, p0.y, p0.z - 0.002f * hr), n_lash, 0.96f, 0.96f, lash_c, HB_HEAD, HB_HEAD, 1.0f);
                uint32_t lt1 = hmesh_push_v(ctx->md, eng_v3(p0.x + ew * 0.022f, p0.y, p0.z - 0.002f * hr), n_lash, 0.96f, 0.96f, lash_c, HB_HEAD, HB_HEAD, 1.0f);
                uint32_t lt2 = hmesh_push_v(ctx->md, tip, n_lash, 0.96f, 0.96f, lash_c, HB_HEAD, HB_HEAD, 1.0f);
                push_oriented_tri(ctx->md, lt0, lt2, lt1, n_lash);
            }
        }
        for (int k = 0; k < n_eye; k++) {
            push_oriented_tri(ctx->md, ls_in[k], ls_out[k], ls_in[k + 1], n_lash);
            push_oriented_tri(ctx->md, ls_in[k + 1], ls_out[k], ls_out[k + 1], n_lash);
        }

        /* 2e. True 3D Raised Eyebrow Hair Ridge (3-Row Prism welded cleanly onto brow bone) */
        int n_br = (ctx->detail >= 3) ? 14 : 8;
        float br_y0 = ey + eh * (anime ? 1.56f : 1.92f) + (expr_surp ? hr * 0.055f : 0.0f) + (expr_smirk && side > 0 ? hr * 0.040f : 0.0f);
        float br_slope = expr_scowl ? 0.12f : (expr_weary ? -0.08f : (expr_smile ? 0.015f : 0.028f));
        float br_th = hr * (0.050f - 0.013f * fem + 0.018f * fmaxf(brow, 0.0f));
        float br_d  = hr * (0.022f - 0.005f * fem + 0.008f * fmaxf(brow, 0.0f));
        eng_vec3_t n_bu = eng_v3_norm(eng_v3(sgn * 0.10f,  0.55f, -0.82f));
        eng_vec3_t n_bm = eng_v3_norm(eng_v3(sgn * 0.12f,  0.04f, -0.99f));
        eng_vec3_t n_bd = eng_v3_norm(eng_v3(sgn * 0.10f, -0.55f, -0.82f));
        uint32_t bw_lo[16], bw_md[16], bw_hi[16];
        for (int k = 0; k <= n_br; k++) {
            float t = (float)k / (float)n_br;
            float u = -0.92f + t * 2.10f;
            float arch = sinf(powf(t, 0.85f) * ENG_HUMAN_PI) * hr * (0.028f + 0.020f * fem);
            float by = br_y0 + arch + (t - 0.4f) * br_slope * hr;
            float taper = (t < 0.15f) ? (0.55f + 3.0f * t) : (t > 0.62f ? fmaxf(0.10f, 1.0f - (t - 0.62f) * 2.3f) : 1.0f);
            float px = ex + sgn * u * ew;
            float y0 = by - br_th * 0.46f * taper;
            float y1 = by + br_th * 0.54f * taper;
            float z0 = head_front_z(hs, px, y0) + 0.001f * hr;
            float zm = head_front_z(hs, px, by) - br_d * taper;
            float z1 = head_front_z(hs, px, y1) + 0.001f * hr;
            bw_lo[k] = hmesh_push_v(ctx->md, eng_v3(px, y0, z0), n_bd, 0.96f, 0.96f, shade_col(ctx, brow_c, eng_v3(px, y0, z0), n_bd, 0.88f), HB_HEAD, HB_HEAD, 1.0f);
            bw_md[k] = hmesh_push_v(ctx->md, eng_v3(px, by, zm), n_bm, 0.96f, 0.96f, shade_col(ctx, brow_c, eng_v3(px, by, zm), n_bm, 1.04f), HB_HEAD, HB_HEAD, 1.0f);
            bw_hi[k] = hmesh_push_v(ctx->md, eng_v3(px, y1, z1), n_bu, 0.96f, 0.96f, shade_col(ctx, brow_c, eng_v3(px, y1, z1), n_bu, 0.98f), HB_HEAD, HB_HEAD, 1.0f);
        }
        for (int k = 0; k < n_br; k++) {
            push_oriented_tri(ctx->md, bw_lo[k], bw_md[k], bw_lo[k + 1], n_bd);
            push_oriented_tri(ctx->md, bw_lo[k + 1], bw_md[k], bw_md[k + 1], n_bd);
            push_oriented_tri(ctx->md, bw_md[k], bw_hi[k], bw_md[k + 1], n_bu);
            push_oriented_tri(ctx->md, bw_md[k + 1], bw_hi[k], bw_hi[k + 1], n_bu);
        }
    }

    /* 3. True 3D Volumetric Tubular Rolled Lips + Recessed Oral Cavity + Curved 3D Teeth Arch */
    float my = eng_lerpf(nose_base_y, hc.y - hs->c_drop, 0.36f);
    float mw = fw * (chibi ? 0.19f : (anime ? 0.21f : (0.30f - 0.02f * fem))) * (expr_surp ? 0.66f : (expr_smile ? 1.08f : 1.0f));
    float lip_h = hr * (anime ? 0.030f : (0.048f + 0.022f * fem));
    float lip_uv = (ctx->detail >= 2 && !wood && !anime && ctx->use_atlas) ? 0.92f : 0.96f;

    eng_vec4_t lip_base = wood ? (eng_vec4_t){0.58f, 0.41f, 0.26f, 1.0f}
                        : (noir ? (eng_vec4_t){0.42f, 0.40f, 0.44f, 1.0f}
                                : (eng_vec4_t){
                                      eng_lerpf(dna->skin_rgb.x, 0.80f, 0.20f + 0.46f * fem),
                                      eng_lerpf(dna->skin_rgb.y, 0.26f, 0.20f + 0.46f * fem),
                                      eng_lerpf(dna->skin_rgb.z, 0.32f, 0.20f + 0.46f * fem), 1.0f});
    eng_vec4_t lip_up_c = {lip_base.x * 0.88f, lip_base.y * 0.84f, lip_base.z * 0.86f, 1.0f};
    eng_vec4_t lip_lo_c = {eng_clampf(lip_base.x * 1.07f, 0.0f, 1.0f), eng_clampf(lip_base.y * 1.04f, 0.0f, 1.0f), eng_clampf(lip_base.z * 1.05f, 0.0f, 1.0f), 1.0f};
    eng_vec4_t oral_c   = {lip_base.x * 0.24f, lip_base.y * 0.14f, lip_base.z * 0.16f, 1.0f};
    eng_vec4_t teeth_c  = wood ? (eng_vec4_t){0.82f, 0.68f, 0.48f, 1.0f} : (eng_vec4_t){0.96f, 0.95f, 0.92f, 1.0f};

    static const int k_mseg[6] = { 8, 10, 14, 16, 20, 24 };
    int nm = k_mseg[di];
    float gap_max = expr_surp ? (hr * 0.072f) : (expr_smile ? (hr * 0.028f) : (hr * 0.006f));
    eng_vec3_t ul_pts[4][26], ul_nrm[4][26], ll_pts[5][26], ll_nrm[5][26];
    uint32_t   ul_vid[4][26], ll_vid[5][26], o_ui[26], o_li[26], t_top[26], t_bot[26];
    eng_vec4_t cu_arr[26], cl_arr[26];

    for (int k = 0; k <= nm; k++) {
        float u = ((float)k / (float)nm) * 2.0f - 1.0f;
        float env = fmaxf(0.0f, 1.0f - u * u);
        float dy = expr_smile ? (u * u * hr * 0.048f)
                 : (expr_smirk ? ((0.038f * u + 0.018f * u * u) * hr)
                 : (expr_scowl ? (-u * u * hr * 0.040f)
                 : (expr_weary ? (-u * u * hr * 0.022f) : (u * u * hr * 0.008f))));
        float px = hc.x + u * mw;
        float gap = gap_max * env;
        float bow = expr_surp ? 1.0f : (1.0f - 0.24f * expf(-u * u * 34.0f) + 0.18f * expf(-((fabsf(u) - 0.25f) * (fabsf(u) - 0.25f)) * 28.0f));
        float tub = 1.0f + 0.16f * expf(-u * u * 18.0f); /* central upper lip tubercle pillow */
        float pil = 1.0f + 0.12f * expf(-((fabsf(u) - 0.22f) * (fabsf(u) - 0.22f)) * 22.0f); /* twin lower lip fullness pillows */
        float up_h = lip_h * (anime && !expr_surp ? 0.50f : 0.90f) * env * bow;
        float lo_h = lip_h * (anime && !expr_surp ? 0.70f : 1.12f) * powf(env, 1.12f);

        float y_ut = my + dy + gap * 0.5f + up_h;
        float y_um = my + dy + gap * 0.5f + up_h * 0.44f;
        float y_ui = my + dy + gap * 0.5f;
        float y_li = my + dy - gap * 0.5f;
        float y_lm = my + dy - gap * 0.5f - lo_h * 0.44f;
        float y_lu = my + dy - gap * 0.5f - lo_h * 0.80f;
        float y_lb = my + dy - gap * 0.5f - lo_h;

        float sw_u = hr * (anime ? 0.022f : (0.042f + 0.010f * fem)) * env * tub;
        float sw_l = hr * (anime ? 0.024f : (0.046f + 0.011f * fem)) * env * pil;
        float corner_tuck = (1.0f - env) * 0.010f * hr;
        float zut = head_front_z(hs, px, y_ut) + 0.0015f * hr + corner_tuck;
        float zum = head_front_z(hs, px, y_um) - sw_u * 1.06f + corner_tuck;
        float zui = head_front_z(hs, px, y_ui) - sw_u * 0.82f + corner_tuck;
        float zli = head_front_z(hs, px, y_li) - sw_l * 0.78f + corner_tuck;
        float zlm = head_front_z(hs, px, y_lm) - sw_l * 1.12f + corner_tuck;
        float zlu = head_front_z(hs, px, y_lu) - sw_l * 0.56f + corner_tuck;
        float zlb = head_front_z(hs, px, y_lb) + 0.0015f * hr + corner_tuck;
        float z_in_tuck = head_front_z(hs, px, my + dy) + (expr_smile || expr_surp ? 0.014f : -0.006f) * hr * env + corner_tuck;

        /* 4-row Upper Lip tube: top vermilion border -> Cupid's bow crest -> lower lip face -> inner wet tuck */
        ul_pts[0][k] = eng_v3(px, y_ut, zut);
        ul_pts[1][k] = eng_v3(px, y_um, zum);
        ul_pts[2][k] = eng_v3(px, y_ui, zui);
        ul_pts[3][k] = eng_v3(px, y_ui + 0.003f * hr * env, z_in_tuck);

        /* 5-row Lower Lip pillow: inner wet tuck -> upward catchlight shelf -> full crest -> under-roll -> mentolabial weld */
        ll_pts[0][k] = eng_v3(px, y_li - 0.003f * hr * env, z_in_tuck);
        ll_pts[1][k] = eng_v3(px, y_li, zli);
        ll_pts[2][k] = eng_v3(px, y_lm, zlm);
        ll_pts[3][k] = eng_v3(px, y_lu, zlu);
        ll_pts[4][k] = eng_v3(px, y_lb, zlb);

        float fade = 0.55f + 0.45f * sqrtf(env);
        cu_arr[k] = wood ? lip_up_c : (eng_vec4_t){eng_lerpf(dna->skin_rgb.x, lip_up_c.x, fade), eng_lerpf(dna->skin_rgb.y, lip_up_c.y, fade), eng_lerpf(dna->skin_rgb.z, lip_up_c.z, fade), 1.0f};
        cl_arr[k] = wood ? lip_lo_c : (eng_vec4_t){eng_lerpf(dna->skin_rgb.x, lip_lo_c.x, fade), eng_lerpf(dna->skin_rgb.y, lip_lo_c.y, fade), eng_lerpf(dna->skin_rgb.z, lip_lo_c.z, fade), 1.0f};

        /* Recessed Dark Oral Cavity + Curved 3D Upper Teeth Arch tucked cleanly behind rolled lips */
        float zor = head_front_z(hs, px, my + dy) + ((expr_smile || expr_surp) ? 0.010f : -0.009f) * hr * env - 0.002f * hr;
        eng_vec3_t n_in = eng_v3_norm(eng_v3(u * 0.25f, 0.0f, -0.96f));
        o_ui[k] = hmesh_push_v(ctx->md, eng_v3(px, y_ui + 0.003f * hr * env, zor), n_in, 0.96f, 0.96f, oral_c, HB_JAW, HB_HEAD, 0.85f);
        o_li[k] = hmesh_push_v(ctx->md, eng_v3(px, y_li - 0.003f * hr * env, zor), n_in, 0.96f, 0.96f, oral_c, HB_JAW, HB_HEAD, 0.85f);
        if (expr_smile) {
            float t_env = fmaxf(0.0f, 1.0f - (u / 0.58f) * (u / 0.58f));
            float yt_lo = eng_lerpf(y_ui, y_li, 0.62f * t_env);
            float zth = zor - 0.010f * hr * t_env;
            eng_vec4_t tc_hi = {teeth_c.x * 0.84f, teeth_c.y * 0.83f, teeth_c.z * 0.82f, 1.0f};
            t_top[k] = hmesh_push_v(ctx->md, eng_v3(px, y_ui + 0.002f * hr, zth), n_in, gloss_uv, gloss_uv, tc_hi, HB_JAW, HB_HEAD, 0.85f);
            t_bot[k] = hmesh_push_v(ctx->md, eng_v3(px, yt_lo, zth - 0.002f * hr), n_in, gloss_uv, gloss_uv, teeth_c, HB_JAW, HB_HEAD, 0.85f);
        }
    }
    float ul_ao_r[4] = { 1.02f, 1.00f, 0.88f, 0.55f };
    for (int r = 0; r < 4; r++) {
        int rp = r > 0 ? r - 1 : 0, rn = r < 3 ? r + 1 : 3;
        for (int k = 0; k <= nm; k++) {
            int kp = k > 0 ? k - 1 : 0, kn = k < nm ? k + 1 : nm;
            eng_vec3_t du = eng_v3_sub(ul_pts[r][kn], ul_pts[r][kp]);
            eng_vec3_t dv = eng_v3_sub(ul_pts[rn][k], ul_pts[rp][k]);
            eng_vec3_t n = eng_v3_cross(du, dv);
            n = eng_v3_norm(eng_v3_len(n) > 1e-7f ? n : eng_v3(0.0f, r < 2 ? 0.25f : -0.55f, -0.82f));
            ul_nrm[r][k] = n;
            ul_vid[r][k] = hmesh_push_v(ctx->md, ul_pts[r][k], n, lip_uv, lip_uv,
                                        shade_col(ctx, cu_arr[k], ul_pts[r][k], n, ul_ao_r[r]), HB_JAW, HB_HEAD, 0.85f);
        }
    }
    float ll_ao_r[5] = { 0.60f, 1.06f, 1.04f, 0.82f, 0.90f };
    for (int r = 0; r < 5; r++) {
        int rp = r > 0 ? r - 1 : 0, rn = r < 4 ? r + 1 : 4;
        for (int k = 0; k <= nm; k++) {
            int kp = k > 0 ? k - 1 : 0, kn = k < nm ? k + 1 : nm;
            eng_vec3_t du = eng_v3_sub(ll_pts[r][kn], ll_pts[r][kp]);
            eng_vec3_t dv = eng_v3_sub(ll_pts[rn][k], ll_pts[rp][k]);
            eng_vec3_t n = eng_v3_cross(du, dv);
            n = eng_v3_norm(eng_v3_len(n) > 1e-7f ? n : eng_v3(0.0f, r <= 1 ? 0.58f : -0.50f, -0.82f));
            ll_nrm[r][k] = n;
            ll_vid[r][k] = hmesh_push_v(ctx->md, ll_pts[r][k], n, lip_uv, lip_uv,
                                        shade_col(ctx, cl_arr[k], ll_pts[r][k], n, ll_ao_r[r]), HB_JAW, HB_HEAD, 0.85f);
        }
    }
    int th_pad = nm / 5;
    for (int k = 0; k < nm; k++) {
        for (int r = 0; r < 3; r++) {
            eng_vec3_t nr = eng_v3_norm(eng_v3_add(ul_nrm[r][k], ul_nrm[r + 1][k]));
            push_oriented_tri(ctx->md, ul_vid[r][k], ul_vid[r + 1][k], ul_vid[r][k + 1], nr);
            push_oriented_tri(ctx->md, ul_vid[r][k + 1], ul_vid[r + 1][k], ul_vid[r + 1][k + 1], nr);
        }
        for (int r = 0; r < 4; r++) {
            eng_vec3_t nr = eng_v3_norm(eng_v3_add(ll_nrm[r][k], ll_nrm[r + 1][k]));
            push_oriented_tri(ctx->md, ll_vid[r][k], ll_vid[r + 1][k], ll_vid[r][k + 1], nr);
            push_oriented_tri(ctx->md, ll_vid[r][k + 1], ll_vid[r + 1][k], ll_vid[r + 1][k + 1], nr);
        }
        push_front_tri(ctx->md, o_li[k], o_ui[k], o_li[k + 1]);
        push_front_tri(ctx->md, o_li[k + 1], o_ui[k], o_ui[k + 1]);
        if (expr_smile && k >= th_pad && k < nm - th_pad) {
            push_front_tri(ctx->md, t_bot[k], t_top[k], t_bot[k + 1]);
            push_front_tri(ctx->md, t_bot[k + 1], t_top[k], t_top[k + 1]);
        }
    }

    /* 4. Sleek Conformal Round Spectacles / Gold Monocle / Eyepatch (after face_vstart -> razor-sharp on inked styles!) */
    const char *ac = dna->accessory;
    if (strcmp(ac, "glasses") == 0 || strcmp(ac, "monocle") == 0 || strcmp(ac, "eyepatch") == 0) {
        bool is_patch = strcmp(ac, "eyepatch") == 0;
        eng_vec4_t fc = is_patch ? (eng_vec4_t){0.09f, 0.09f, 0.11f, 1.0f}
                      : (strcmp(ac, "monocle") == 0 ? (eng_vec4_t){0.92f, 0.76f, 0.26f, 1.0f}
                                                    : (eng_vec4_t){0.14f, 0.15f, 0.19f, 1.0f});
        int start = (strcmp(ac, "glasses") == 0) ? 0 : 1;
        float rx_o = ew * 1.24f, ry_o = eh * 1.42f;
        float rim_t = hr * 0.028f;
        float gz = head_front_z(hs, hc.x + ex_mag * 0.6f, ey) - hr * 0.140f;
        eng_vec3_t gn = eng_v3(0.0f, 0.0f, -1.0f);
        for (int s = start; s < 2; s++) {
            float gx = hc.x + (s == 0 ? -1.0f : 1.0f) * ex_mag;
            if (is_patch) {
                uint32_t pc = hmesh_push_v(ctx->md, eng_v3(gx, ey, gz), gn, 0.96f, 0.96f, fc, HB_HEAD, HB_HEAD, 1.0f);
                uint32_t pr[13];
                for (int j = 0; j <= 12; j++) {
                    float a = ((float)j / 12.0f) * 2.0f * ENG_HUMAN_PI;
                    pr[j] = hmesh_push_v(ctx->md, eng_v3(gx + cosf(a) * rx_o * 0.96f, ey + sinf(a) * ry_o * 1.05f, gz), gn, 0.96f, 0.96f, fc, HB_HEAD, HB_HEAD, 1.0f);
                }
                for (int j = 0; j < 12; j++) push_front_tri(ctx->md, pc, pr[j], pr[j + 1]);
            } else {
                uint32_t r_in[15], r_out[15];
                for (int j = 0; j <= 14; j++) {
                    float a = ((float)j / 14.0f) * 2.0f * ENG_HUMAN_PI;
                    float ca = cosf(a), sa = sinf(a);
                    r_in[j]  = hmesh_push_v(ctx->md, eng_v3(gx + ca * rx_o, ey + sa * ry_o, gz), gn, 0.96f, 0.96f, fc, HB_HEAD, HB_HEAD, 1.0f);
                    r_out[j] = hmesh_push_v(ctx->md, eng_v3(gx + ca * (rx_o + rim_t), ey + sa * (ry_o + rim_t), gz), gn, 0.96f, 0.96f, fc, HB_HEAD, HB_HEAD, 1.0f);
                }
                for (int j = 0; j < 14; j++) {
                    push_front_tri(ctx->md, r_in[j], r_out[j], r_in[j + 1]);
                    push_front_tri(ctx->md, r_in[j + 1], r_out[j], r_out[j + 1]);
                }
            }
        }
        if (strcmp(ac, "glasses") == 0) {
            float bx0 = hc.x - (ex_mag - rx_o), bx1 = hc.x + (ex_mag - rx_o);
            uint32_t b0 = hmesh_push_v(ctx->md, eng_v3(bx0, ey + ry_o * 0.18f, gz), gn, 0.96f, 0.96f, fc, HB_HEAD, HB_HEAD, 1.0f);
            uint32_t b1 = hmesh_push_v(ctx->md, eng_v3(bx1, ey + ry_o * 0.18f, gz), gn, 0.96f, 0.96f, fc, HB_HEAD, HB_HEAD, 1.0f);
            uint32_t b2 = hmesh_push_v(ctx->md, eng_v3(bx1, ey + ry_o * 0.18f + rim_t, gz), gn, 0.96f, 0.96f, fc, HB_HEAD, HB_HEAD, 1.0f);
            uint32_t b3 = hmesh_push_v(ctx->md, eng_v3(bx0, ey + ry_o * 0.18f + rim_t, gz), gn, 0.96f, 0.96f, fc, HB_HEAD, HB_HEAD, 1.0f);
            push_front_tri(ctx->md, b0, b1, b2);
            push_front_tri(ctx->md, b0, b2, b3);
        }
    }
}

/* --------------------------------------------------------------------------
 * Hair (14 Styles + Layered Feathered Hair Ribbons on detail >= 3), Beards & Hats
 * -------------------------------------------------------------------------- */
static void append_feathered_hair_locks(const hbuild_ctx_t *ctx, const eng_human_dna_t *dna,
                                        const head_surf_t *hs, eng_vec4_t hcol, float hu, float hv) {
    const char *h = dna->hair;
    if (strcmp(h, "bald") == 0 || strcmp(h, "buzz") == 0 || strcmp(h, "curly_afro") == 0 || strcmp(h, "mohawk") == 0) return;
    bool is_long = strcmp(h, "bob") == 0 || strcmp(h, "shoulder_wave") == 0 || strcmp(h, "long_straight") == 0 || strcmp(h, "braids") == 0;
    float drop = strcmp(h, "long_straight") == 0 ? hs->hr * 2.85f
               : (strcmp(h, "shoulder_wave") == 0 || strcmp(h, "braids") == 0 ? hs->hr * 1.98f
               : (strcmp(h, "bob") == 0 ? hs->hr * 1.15f : hs->hr * 0.58f));
    int n_locks = 6 + (ctx->detail - 3) * 5; /* 6, 11, 16 crown-rooted layered hair ribbons */
    hbuild_ctx_t hctx = *ctx;
    hctx.detail = 1; /* keep each individual strand tube sleek (8 slices) */
    for (int k = 0; k < n_locks; k++) {
        float fk = ((float)k + 0.5f) / (float)n_locks;
        /* Keep strands >= 60 deg away from face centerline so they frame the temples/sides/back cleanly! */
        float ang = (fk < 0.5f) ? (-1.05f - fk * 2.0f * 1.95f) : (1.05f + (fk - 0.5f) * 2.0f * 1.95f);
        float sa = sinf(ang), ca = cosf(ang);
        float wave = (strcmp(h, "shoulder_wave") == 0) ? (0.06f * hs->hr * sinf((float)k * 2.3f)) : (0.025f * hs->hr * sinf((float)k * 1.7f));
        /* Root tucked cleanly inside the crown scalp cap -> hugs skull dome -> drapes past jaw/shoulders -> tapered tip */
        static const float k_rpad[6] = { 0.24f, 0.78f, 1.09f, 1.13f, 1.16f, 1.12f };
        eng_vec3_t lp[6];
        float lry[6], lrz[6];
        for (int p = 0; p < 6; p++) {
            float tp = (float)p / 5.0f;
            float rp = k_rpad[p] + (is_long && p >= 3 ? 0.05f * (float)(p - 2) : 0.0f);
            float py = (p == 0) ? (hs->hc.y + hs->hr * 1.00f)
                     : (p == 1) ? (hs->hc.y + hs->hr * 0.78f)
                                : (hs->hc.y + hs->hr * 0.36f - ((float)(p - 2) / 3.0f) * (is_long ? drop : hs->hr * 0.65f));
            float sw = (p >= 2) ? (wave * sinf(tp * ENG_HUMAN_PI * 2.0f)) : 0.0f;
            float z_drape = (is_long && p >= 3) ? (((float)(p - 2) / 3.0f) * hs->hr * 0.14f) : 0.0f;
            lp[p] = eng_v3(hs->hc.x + sa * hs->cr_w * rp + sw, py, hs->hc.z - ca * hs->cr_d * rp + z_drape);
            float taper = (p == 0) ? 0.14f : ((p == 5) ? 0.08f : sinf((0.18f + 0.72f * tp) * ENG_HUMAN_PI));
            lry[p] = hs->hr * (is_long ? 0.12f : 0.085f) * taper;
            lrz[p] = hs->hr * 0.036f * taper;
        }
        float u_lock = ctx->use_atlas ? (0.56f + 0.28f * fk) : hu;
        append_curved_tube(&hctx, lp, lry, lrz, 6, 5, hcol, HB_HEAD, u_lock, hv);
    }
}

static void append_hair_beard_hat(const hbuild_ctx_t *ctx, const eng_human_dna_t *dna,
                                  const head_surf_t *hs) {
    eng_vec3_t hc = hs->hc;
    float hr = hs->hr;
    float cr_w = hs->cr_w;
    float cr_d = hs->cr_d;
    bool wood = (dna->style == ENG_HUMAN_WOODEN_MANNEQUIN);
    eng_vec4_t hcol = ctx->use_atlas ? (eng_vec4_t){1.0f, 1.0f, 1.0f, 1.0f}
                                     : (eng_vec4_t){dna->hair_rgb.x, dna->hair_rgb.y, dna->hair_rgb.z, 1.0f};
    float hu = ctx->use_atlas ? 0.70f : 0.96f;
    float hv = ctx->use_atlas ? 0.70f : 0.96f;
    const char *h = dna->hair;
    const char *ht = dna->hat;
    bool is_helmet = strcmp(ht, "helmet") == 0;
    bool hat_covers_crown = is_helmet || strcmp(ht, "hood") == 0 || strcmp(ht, "beanie") == 0 ||
                            strcmp(ht, "beret") == 0 || strcmp(ht, "cap") == 0 ||
                            strcmp(ht, "fedora") == 0 || strcmp(ht, "wizard_hat") == 0;

    if (strcmp(h, "bald") != 0) {
        if (!hat_covers_crown && strcmp(h, "curly_afro") == 0) {
            append_skinned_ellipsoid(ctx, eng_v3(hc.x, hc.y + hr * 0.72f, hc.z + hr * 0.20f),
                                     eng_v3(cr_w * 1.46f, hr * 0.92f, cr_d * 1.28f), 7, 12, hcol, HB_HEAD, hu, hv);
        } else if (!hat_covers_crown && strcmp(h, "mohawk") == 0) {
            loft_ring_t mk[3] = {
                {eng_v3(hc.x, hc.y + hr * 0.80f, hc.z - hr * 0.04f), hr * 0.16f, cr_d * 0.94f, HB_HEAD, HB_HEAD, 1.0f, hv, hcol, 0.2f},
                {eng_v3(hc.x, hc.y + hr * 1.24f, hc.z + hr * 0.02f), hr * 0.14f, cr_d * 0.84f, HB_HEAD, HB_HEAD, 1.0f, hv, hcol, 0.2f},
                {eng_v3(hc.x, hc.y + hr * 1.50f, hc.z + hr * 0.08f), hr * 0.05f, cr_d * 0.56f, HB_HEAD, HB_HEAD, 1.0f, hv, hcol, 0.1f}
            };
            append_lofted_tube(ctx, mk, 3, hu, hu, false, true);
        } else if (!is_helmet) {
            /* Anatomical Scalp + Open Forehead Hairline Cap!
               When wearing a hat, keeps temples/sideburns/nape hair cleanly tucked beneath the hat crown! */
            bool is_buzz = strcmp(h, "buzz") == 0;
            float pad = hat_covers_crown ? 0.99f : (is_buzz ? 1.045f : 1.11f);
            float top_mul = hat_covers_crown ? 0.52f : (1.03f * pad);
            int hsl = hs->slices;
            uint32_t hbase = (uint32_t)ctx->md->vert_count;
            int hstr = hsl + 1;
            int hrings = (ctx->detail >= 3) ? 8 : 5;
            for (int r = 0; r <= hrings; r++) {
                float ft = (float)r / (float)hrings;
                for (int i = 0; i <= hsl; i++) {
                    float a = ((float)i / (float)hsl - 0.5f) * 2.0f * ENG_HUMAN_PI;
                    float s = sinf(a), ca = cosf(a);
                    float y_edge = (ca > 0.0f)
                                 ? (hc.y + hr * ((hat_covers_crown ? 0.34f : 0.52f) * ca + 0.06f * (1.0f - ca)))
                                 : (hc.y + hr * (0.06f - 0.44f * (-ca)));
                    float y_top = hc.y + hr * top_mul;
                    float dome_t = hat_covers_crown ? ft : sinf(ft * (ENG_HUMAN_PI * 0.5f));
                    float py = eng_lerpf(y_edge, y_top, dome_t);
                    float crown_taper = hat_covers_crown ? 1.0f : cosf(powf(ft, 1.35f) * (ENG_HUMAN_PI * 0.485f));
                    float rrx = cr_w * pad * (1.01f - 0.04f * (1.0f - ft)) * crown_taper;
                    float rrz = cr_d * pad * (1.01f - 0.04f * (1.0f - ft)) * crown_taper;
                    float zc  = hc.z + hr * 0.03f * (1.0f - ft);
                    eng_vec3_t p = eng_v3(hc.x + s * rrx, py, zc - ca * rrz);
                    eng_vec3_t n = eng_v3_norm(eng_v3(s * crown_taper, 0.20f + 0.80f * sinf(ft * (ENG_HUMAN_PI * 0.5f)), -ca * crown_taper));
                    float u_hair = ctx->use_atlas ? (0.54f + 0.32f * ((float)i / (float)hsl)) : hu;
                    float v_hair = ctx->use_atlas ? (0.54f + 0.32f * (1.0f - ft)) : hv;
                    hmesh_push_v(ctx->md, p, n, u_hair, v_hair, shade_col(ctx, hcol, p, n, 0.95f + 0.07f * ft), HB_HEAD, HB_HEAD, 1.0f);
                }
            }
            for (int r = 0; r < hrings; r++) {
                for (int i = 0; i < hsl; i++) {
                    uint32_t a = hbase + (uint32_t)(r * hstr + i);
                    uint32_t b = hbase + (uint32_t)((r + 1) * hstr + i);
                    hmesh_push_tri(ctx->md, a, b, a + 1u);
                    hmesh_push_tri(ctx->md, b, b + 1u, a + 1u);
                }
            }
        }

        /* Arched Center-Part Curtain Locks hugging the front hairline seamlessly! */
        bool has_temple_sweep = !wood && (strcmp(h, "bob") == 0 || strcmp(h, "shoulder_wave") == 0 ||
                                          strcmp(h, "long_straight") == 0 || strcmp(h, "braids") == 0 ||
                                          strcmp(h, "twin_tails") == 0);
        if (!hat_covers_crown && has_temple_sweep) {
            hbuild_ctx_t tctx = *ctx;
            if (tctx.detail > 2) tctx.detail = 2;
            for (int s = 0; s < 2; s++) {
                float sgn = (s == 0 ? -1.0f : 1.0f);
                eng_vec3_t fp[5] = {
                    eng_v3(hc.x + sgn * cr_w * 0.04f, hc.y + hr * 0.58f, hc.z - cr_d * 0.98f),
                    eng_v3(hc.x + sgn * cr_w * 0.50f, hc.y + hr * 0.48f, hc.z - cr_d * 0.90f),
                    eng_v3(hc.x + sgn * cr_w * 0.90f, hc.y + hr * 0.24f, hc.z - cr_d * 0.60f),
                    eng_v3(hc.x + sgn * cr_w * 1.04f, hc.y - hr * 0.06f, hc.z - cr_d * 0.34f),
                    eng_v3(hc.x + sgn * cr_w * 1.00f, hc.y - hr * 0.38f, hc.z - cr_d * 0.14f)
                };
                float fry[5] = { hr * 0.08f, hr * 0.14f, hr * 0.15f, hr * 0.13f, hr * 0.06f };
                float frz[5] = { hr * 0.06f, hr * 0.09f, hr * 0.11f, hr * 0.10f, hr * 0.05f };
                append_curved_tube(&tctx, fp, fry, frz, 5, 6, hcol, HB_HEAD, hu, hv);
            }
        }
        if (!hat_covers_crown && !wood && ctx->detail >= 3 && ctx->shade_mode != HSHADE_FLAT) {
            append_feathered_hair_locks(ctx, dna, hs, hcol, hu, hv);
        }

        if (!is_helmet && (strcmp(h, "bob") == 0 || strcmp(h, "shoulder_wave") == 0 ||
                           strcmp(h, "long_straight") == 0 || strcmp(h, "braids") == 0)) {
            bool is_wave = strcmp(h, "shoulder_wave") == 0 || strcmp(h, "long_straight") == 0;
            float drop = strcmp(h, "bob") == 0 ? hr * 1.25f : (strcmp(h, "shoulder_wave") == 0 ? hr * 2.15f : hr * 3.05f);
            float bw = strcmp(h, "braids") == 0 ? hr * 0.22f : hr * 0.32f;
            float wv = is_wave ? hr * 0.16f : 0.0f;
            loft_ring_t back_h[4] = {
                {eng_v3(hc.x, hc.y + hr * 0.34f - drop,        hc.z + cr_d * 0.88f + wv), cr_w * (is_wave ? 1.14f : 0.80f), hr * 0.24f, HB_HEAD, HB_CHEST, 0.35f, hv, hcol, 0.15f},
                {eng_v3(hc.x, hc.y + hr * 0.34f - drop * 0.62f, hc.z + cr_d * 0.92f),      cr_w * (is_wave ? 1.18f : 0.92f), hr * 0.30f, HB_HEAD, HB_CHEST, 0.68f, hv, hcol, 0.15f},
                {eng_v3(hc.x, hc.y + hr * 0.36f - drop * 0.28f, hc.z + cr_d * 0.78f),      cr_w * 1.06f,                     hr * 0.36f, HB_HEAD, HB_HEAD,  1.0f,  hv, hcol, 0.15f},
                {eng_v3(hc.x, hc.y + hr * 0.56f,                hc.z + cr_d * 0.46f),      cr_w * 0.98f,                     hr * 0.42f, HB_HEAD, HB_HEAD,  1.0f,  hv, hcol, 0.15f}
            };
            append_lofted_tube(ctx, back_h, 4, hu, hu, true, true);
            for (int s = 0; s < 2; s++) {
                float sgn = (s == 0 ? -1.0f : 1.0f);
                float sx = sgn * (cr_w * 0.94f);
                loft_ring_t side_h[4] = {
                    {eng_v3(hc.x + sx * 1.20f, hc.y + hr * 0.22f - drop * 0.86f, hc.z - hr * (is_wave ? 0.18f : -0.06f)), bw * 0.52f, hr * 0.24f, HB_HEAD, HB_CHEST, 0.40f, hv, hcol, 0.1f},
                    {eng_v3(hc.x + sx * 1.14f, hc.y + hr * 0.26f - drop * 0.52f, hc.z + hr * 0.06f),                       bw * 0.90f, hr * 0.35f, HB_HEAD, HB_CHEST, 0.78f, hv, hcol, 0.1f},
                    {eng_v3(hc.x + sx * 1.04f, hc.y + hr * 0.32f - drop * 0.20f, hc.z + hr * 0.14f),                       bw * 0.96f, hr * 0.38f, HB_HEAD, HB_HEAD,  1.0f,  hv, hcol, 0.1f},
                    {eng_v3(hc.x + sx * 0.80f, hc.y + hr * 0.64f,                hc.z + hr * 0.16f),                       bw * 0.86f, hr * 0.42f, HB_HEAD, HB_HEAD,  1.0f,  hv, hcol, 0.1f}
                };
                append_lofted_tube(ctx, side_h, 4, hu, hu, true, true);
            }
        } else if (strcmp(h, "ponytail") == 0) {
            loft_ring_t pt[3] = {
                {eng_v3(hc.x, hc.y - hr * 1.15f, hc.z + cr_d * 1.25f), hr * 0.14f, hr * 0.14f, HB_HEAD, HB_CHEST, 0.5f, hv, hcol, 0.0f},
                {eng_v3(hc.x, hc.y - hr * 0.25f, hc.z + cr_d * 1.22f), hr * 0.32f, hr * 0.30f, HB_HEAD, HB_HEAD,  1.0f, hv, hcol, 0.0f},
                {eng_v3(hc.x, hc.y + hr * 0.42f, hc.z + cr_d * 0.92f), hr * 0.24f, hr * 0.24f, HB_HEAD, HB_HEAD,  1.0f, hv, hcol, 0.0f}
            };
            append_lofted_tube(ctx, pt, 3, hu, hu, true, true);
        } else if (!is_helmet && strcmp(h, "twin_tails") == 0) {
            for (int s = 0; s < 2; s++) {
                float sx = (s == 0 ? -1.0f : 1.0f) * cr_w * 1.16f;
                loft_ring_t tt[3] = {
                    {eng_v3(hc.x + sx * 1.12f, hc.y - hr * 1.12f, hc.z + hr * 0.42f), hr * 0.13f, hr * 0.13f, HB_HEAD, HB_CHEST, 0.5f, hv, hcol, 0.0f},
                    {eng_v3(hc.x + sx * 1.08f, hc.y - hr * 0.24f, hc.z + hr * 0.44f), hr * 0.28f, hr * 0.28f, HB_HEAD, HB_HEAD,  1.0f, hv, hcol, 0.0f},
                    {eng_v3(hc.x + sx * 0.94f, hc.y + hr * 0.42f, hc.z + hr * 0.38f), hr * 0.20f, hr * 0.20f, HB_HEAD, HB_HEAD,  1.0f, hv, hcol, 0.0f}
                };
                append_lofted_tube(ctx, tt, 3, hu, hu, true, true);
            }
        } else if (!hat_covers_crown && strcmp(h, "bun") == 0) {
            append_skinned_prim_sphere(ctx, eng_v3(hc.x, hc.y + hr * 0.90f, hc.z + cr_d * 0.74f), hr * 0.44f, 5, 8, hcol, HB_HEAD, hu, hv);
        } else if (!hat_covers_crown && strcmp(h, "spiky_locks") == 0) {
            for (int k = 0; k < 5; k++) {
                float fk = ((float)k - 2.0f) * 0.48f;
                float bx = hc.x + fk * cr_w * 0.72f;
                float bz = hc.z - cr_d * (0.58f - fabsf(fk) * 0.24f);
                float h_tip = hr * (1.28f - fabsf(fk) * 0.20f);
                loft_ring_t sp[3] = {
                    {eng_v3(bx,                   hc.y + hr * 0.64f, bz),                hr * 0.24f, hr * 0.26f, HB_HEAD, HB_HEAD, 1.0f, hv, hcol, 0.0f},
                    {eng_v3(bx + fk * hr * 0.28f, hc.y + hr * 0.96f, bz - hr * 0.18f),   hr * 0.14f, hr * 0.15f, HB_HEAD, HB_HEAD, 1.0f, hv, hcol, 0.0f},
                    {eng_v3(bx + fk * hr * 0.52f, hc.y + h_tip,      bz - hr * 0.36f),   hr * 0.03f, hr * 0.03f, HB_HEAD, HB_HEAD, 1.0f, hv, hcol, 0.0f}
                };
                append_lofted_tube(ctx, sp, 3, hu, hu, false, true);
            }
            for (int k = -1; k <= 1; k++) {
                float bx = hc.x + (float)k * cr_w * 0.34f;
                eng_vec3_t fs[3] = {
                    eng_v3(bx, hc.y + hr * 0.68f, head_front_z(hs, bx, hc.y + hr * 0.56f) - hr * 0.05f),
                    eng_v3(bx + (float)k * hr * 0.05f, hc.y + hr * 0.48f, head_front_z(hs, bx, hc.y + hr * 0.46f) - hr * 0.07f),
                    eng_v3(bx + (float)k * hr * 0.08f, hc.y + hr * 0.32f, head_front_z(hs, bx, hc.y + hr * 0.32f) - hr * 0.04f)
                };
                float sry[3] = { hr * 0.14f, hr * 0.09f, hr * 0.02f };
                float srz[3] = { hr * 0.09f, hr * 0.06f, hr * 0.02f };
                append_curved_tube(ctx, fs, sry, srz, 3, 5, hcol, HB_HEAD, hu, hv);
            }
        } else if (!hat_covers_crown && (strcmp(h, "side_part") == 0 || strcmp(h, "short_crop") == 0)) {
            bool sp = (strcmp(h, "side_part") == 0);
            float ox = sp ? hr * 0.14f : 0.0f;
            loft_ring_t quiff[3] = {
                {eng_v3(hc.x + ox, hc.y + hr * 0.64f, hc.z - cr_d * 0.36f), cr_w * 0.88f, cr_d * 0.76f, HB_HEAD, HB_HEAD, 1.0f, hv, hcol, 0.1f},
                {eng_v3(hc.x + ox, hc.y + hr * 0.98f, hc.z - cr_d * 0.42f), cr_w * 0.72f, cr_d * 0.62f, HB_HEAD, HB_HEAD, 1.0f, hv, hcol, 0.1f},
                {eng_v3(hc.x + ox, hc.y + hr * 1.14f, hc.z - cr_d * 0.32f), cr_w * 0.30f, cr_d * 0.30f, HB_HEAD, HB_HEAD, 1.0f, hv, hcol, 0.1f}
            };
            append_lofted_tube(ctx, quiff, 3, hu, hu, false, true);
            if (sp) {
                eng_vec3_t sw[4] = {
                    eng_v3(hc.x - cr_w * 0.62f, hc.y + hr * 0.60f, head_front_z(hs, hc.x - cr_w * 0.58f, hc.y + hr * 0.54f) - hr * 0.05f),
                    eng_v3(hc.x - cr_w * 0.10f, hc.y + hr * 0.56f, head_front_z(hs, hc.x, hc.y + hr * 0.54f) - hr * 0.08f),
                    eng_v3(hc.x + cr_w * 0.46f, hc.y + hr * 0.48f, head_front_z(hs, hc.x + cr_w * 0.44f, hc.y + hr * 0.48f) - hr * 0.07f),
                    eng_v3(hc.x + cr_w * 0.88f, hc.y + hr * 0.28f, hc.z - cr_d * 0.56f)
                };
                float wry[4] = { hr * 0.13f, hr * 0.16f, hr * 0.15f, hr * 0.09f };
                float wrz[4] = { hr * 0.09f, hr * 0.12f, hr * 0.11f, hr * 0.07f };
                append_curved_tube(ctx, sw, wry, wrz, 4, 6, hcol, HB_HEAD, hu, hv);
            }
        }
    }

    /* Sculpted Facial Hair (U-shaped sideburn-to-chin wrap -> zero horizontal jaw split!) */
    const char *bd = dna->beard;
    if (strcmp(bd, "mustache") == 0 || strcmp(bd, "full_beard") == 0) {
        eng_vec3_t mp[7];
        float mry[7], mrz[7];
        float mw = cr_w * 0.36f;
        for (int k = 0; k < 7; k++) {
            float u = ((float)k / 3.0f) - 1.0f;
            float px = hc.x + u * mw;
            float py = hc.y - hr * (0.33f + 0.08f * u * u);
            mp[k] = eng_v3(px, py, head_front_z(hs, px, py) - hr * 0.038f * (1.0f - 0.45f * u * u));
            float tp = 1.0f - 0.65f * u * u;
            mry[k] = hr * 0.058f * tp;
            mrz[k] = hr * 0.048f * tp;
        }
        append_curved_tube(ctx, mp, mry, mrz, 7, 6, hcol, HB_HEAD, hu, hv);
    }
    if (strcmp(bd, "goatee") == 0) {
        float cy = hc.y - hs->c_drop * 0.92f;
        loft_ring_t gt[3] = {
            {eng_v3(hc.x, cy - hr * 0.18f, head_front_z(hs, hc.x, cy) + hr * 0.05f),             hr * 0.11f, hr * 0.10f, HB_JAW, HB_JAW, 1.0f, hv, hcol, 0.0f},
            {eng_v3(hc.x, cy,              head_front_z(hs, hc.x, cy) + hr * 0.05f),             hr * 0.21f, hr * 0.15f, HB_JAW, HB_JAW, 1.0f, hv, hcol, 0.1f},
            {eng_v3(hc.x, hc.y - hs->c_drop * 0.72f, head_front_z(hs, hc.x, hc.y - hs->c_drop * 0.72f) + hr * 0.06f), hr * 0.18f, hr * 0.13f, HB_JAW, HB_JAW, 1.0f, hv, hcol, 0.1f}
        };
        append_lofted_tube(ctx, gt, 3, hu, hu, true, true);
    } else if (strcmp(bd, "full_beard") == 0) {
        /* Conformal U-shaped sideburn-to-chin beard shell (climbs cheeks to ears, dips cleanly below lips!) */
        int nb = 14;
        uint32_t fbase = (uint32_t)ctx->md->vert_count;
        int bstr = nb + 1;
        for (int r = 0; r <= 3; r++) {
            float ft = (float)r / 3.0f; /* 0 = lush beard bottom, 1 = flush upper cheek/chin border */
            for (int i = 0; i <= nb; i++) {
                float u = ((float)i / (float)nb) * 2.0f - 1.0f; /* -1 = right ear, 0 = chin center, +1 = left ear */
                float a = u * 1.48f;
                float s = sinf(a), ca = cosf(a);
                float y_hi = eng_lerpf(hc.y - hs->c_drop * 0.70f, hc.y - hr * 0.02f, u * u);
                float y_lo = eng_lerpf(hc.y - hs->c_drop - hr * 0.18f, hc.y - hr * 0.36f, u * u);
                float py = eng_lerpf(y_lo, y_hi, ft);
                /* Bulge thickest in the middle of the beard (ft=0.35), tuck flush into skin at ft=1.0 and ft=0.0! */
                float puff = sinf(ft * ENG_HUMAN_PI) * hr * (0.14f - 0.06f * u * u) + (1.0f - ft) * hr * 0.04f;
                float rx_j = eng_lerpf(hs->jaw_w * 0.96f, hs->cheek_w * 0.98f, u * u) + puff;
                float rz_j = cr_d * 0.92f + puff;
                eng_vec3_t p = eng_v3(hc.x + s * rx_j, py, hc.z + hr * 0.04f - ca * rz_j);
                eng_vec3_t n = eng_v3_norm(eng_v3(s, -0.35f * (1.0f - ft), -ca));
                hmesh_push_v(ctx->md, p, n, hu, hv, shade_col(ctx, hcol, p, n, 0.92f + 0.08f * ft), HB_JAW, HB_HEAD, 1.0f - 0.5f * u * u);
            }
        }
        for (int r = 0; r < 3; r++) {
            for (int i = 0; i < nb; i++) {
                uint32_t a = fbase + (uint32_t)(r * bstr + i);
                uint32_t b = fbase + (uint32_t)((r + 1) * bstr + i);
                hmesh_push_tri(ctx->md, a, b, a + 1u);
                hmesh_push_tri(ctx->md, b, b + 1u, a + 1u);
            }
        }
        /* Solid under-beard tuck cap closing bottom edge cleanly back into neck */
        uint32_t b_ctr = hmesh_push_v(ctx->md, eng_v3(hc.x, hc.y - hs->c_drop * 0.85f, hc.z - cr_d * 0.25f),
                                      eng_v3(0, -1, 0), hu, hv, shade_col(ctx, hcol, hc, eng_v3(0, -1, 0), 0.84f), HB_JAW, HB_HEAD, 0.8f);
        for (int i = 0; i < nb; i++) {
            hmesh_push_tri(ctx->md, b_ctr, fbase + (uint32_t)(i + 1), fbase + (uint32_t)i);
        }
    } else if (strcmp(bd, "mutton_chops") == 0) {
        for (int s = 0; s < 2; s++) {
            float sx = (s == 0 ? -1.0f : 1.0f) * hs->jaw_w * 0.95f;
            loft_ring_t mc[3] = {
                {eng_v3(hc.x + sx * 0.92f, hc.y - hr * 0.60f, hc.z - hr * 0.30f), hr * 0.13f, hr * 0.24f, HB_JAW, HB_JAW,  1.0f, hv, hcol, 0.1f},
                {eng_v3(hc.x + sx,         hc.y - hr * 0.32f, hc.z - hr * 0.20f), hr * 0.16f, hr * 0.28f, HB_JAW, HB_HEAD, 0.7f, hv, hcol, 0.1f},
                {eng_v3(hc.x + sx * 1.02f, hc.y - hr * 0.02f, hc.z - hr * 0.10f), hr * 0.11f, hr * 0.20f, HB_HEAD, HB_HEAD, 1.0f, hv, hcol, 0.1f}
            };
            append_lofted_tube(ctx, mc, 3, hu, hu, true, true);
        }
    }

    /* Headwear (8 distinct rounded hats/helmets/crowns) seated naturally on brow/crown */
    eng_vec4_t hat_col = {dna->accent_rgb.x, dna->accent_rgb.y, dna->accent_rgb.z, 1.0f};
    if (strcmp(ht, "crown") == 0) {
        eng_vec4_t gold = {0.95f, 0.78f, 0.22f, 1.0f};
        loft_ring_t cr[3] = {
            {eng_v3(hc.x, hc.y + hr * 0.72f, hc.z), cr_w * 1.06f, cr_d * 1.06f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, gold, 0.0f},
            {eng_v3(hc.x, hc.y + hr * 1.06f, hc.z), cr_w * 1.14f, cr_d * 1.14f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, gold, 0.0f},
            {eng_v3(hc.x, hc.y + hr * 1.12f, hc.z), cr_w * 0.96f, cr_d * 0.96f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, gold, 0.0f}
        };
        append_lofted_tube(ctx, cr, 3, 0.96f, 0.96f, false, true);
        for (int p = -2; p <= 2; p++) {
            float pa = (float)p * 0.55f;
            float px = hc.x + sinf(pa) * cr_w * 1.06f;
            float pz = hc.z - cosf(pa) * cr_d * 1.06f;
            loft_ring_t pk[2] = {
                {eng_v3(px, hc.y + hr * 1.04f, pz), hr * 0.14f, hr * 0.14f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, gold, 0.0f},
                {eng_v3(px, hc.y + hr * 1.38f, pz), hr * 0.03f, hr * 0.03f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, gold, 0.0f}
            };
            append_lofted_tube(ctx, pk, 2, 0.96f, 0.96f, false, true);
        }
    } else if (is_helmet) {
        eng_vec4_t stl = wood ? (eng_vec4_t){0.62f, 0.46f, 0.30f, 1.0f} : (eng_vec4_t){0.66f, 0.70f, 0.76f, 1.0f};
        loft_ring_t hlm[4] = {
            {eng_v3(hc.x, hc.y + hr * 0.34f, hc.z + hr * 0.08f), cr_w * 1.16f, cr_d * 1.12f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, stl, 0.10f},
            {eng_v3(hc.x, hc.y + hr * 0.72f, hc.z + hr * 0.04f), cr_w * 1.18f, cr_d * 1.16f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, stl, 0.10f},
            {eng_v3(hc.x, hc.y + hr * 1.04f, hc.z + hr * 0.02f), cr_w * 0.88f, cr_d * 0.90f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, stl, 0.08f},
            {eng_v3(hc.x, hc.y + hr * 1.20f, hc.z + hr * 0.02f), cr_w * 0.28f, cr_d * 0.28f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, stl, 0.04f}
        };
        append_lofted_tube(ctx, hlm, 4, 0.96f, 0.96f, false, true);
        for (int s = -1; s <= 1; s += 2) {
            append_skinned_prim_box(ctx, eng_v3(hc.x + (float)s * cr_w * 1.04f, hc.y - hr * 0.08f, hc.z - hr * 0.08f),
                                    eng_v3(hr * 0.15f, hr * 0.64f, cr_d * 0.94f), stl, HB_HEAD, 0.96f, 0.96f);
        }
    } else if (strcmp(ht, "fedora") == 0) {
        eng_vec4_t dk = {dna->bottom_rgb.x * 0.85f, dna->bottom_rgb.y * 0.85f, dna->bottom_rgb.z * 0.85f, 1.0f};
        loft_ring_t brim[3] = {
            {eng_v3(hc.x, hc.y + hr * 0.56f, hc.z - hr * 0.04f), cr_w * 1.62f, cr_d * 1.68f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, dk, 0.0f},
            {eng_v3(hc.x, hc.y + hr * 0.64f, hc.z - hr * 0.02f), cr_w * 1.64f, cr_d * 1.70f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, dk, 0.0f},
            {eng_v3(hc.x, hc.y + hr * 0.66f, hc.z),              cr_w * 1.07f, cr_d * 1.10f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.0f}
        };
        append_lofted_tube(ctx, brim, 3, 0.96f, 0.96f, true, false);
        loft_ring_t crown_f[4] = {
            {eng_v3(hc.x, hc.y + hr * 0.64f, hc.z), cr_w * 1.08f, cr_d * 1.11f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.05f},
            {eng_v3(hc.x, hc.y + hr * 0.82f, hc.z), cr_w * 1.06f, cr_d * 1.09f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, dk, 0.05f},
            {eng_v3(hc.x, hc.y + hr * 1.24f, hc.z), cr_w * 0.90f, cr_d * 0.96f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, dk, 0.10f},
            {eng_v3(hc.x, hc.y + hr * 1.34f, hc.z), cr_w * 0.52f, cr_d * 0.62f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, dk, 0.10f}
        };
        append_lofted_tube(ctx, crown_f, 4, 0.96f, 0.96f, false, true);
    } else if (strcmp(ht, "wizard_hat") == 0) {
        loft_ring_t wb[3] = {
            {eng_v3(hc.x, hc.y + hr * 0.56f, hc.z), cr_w * 1.85f, cr_d * 1.85f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.0f},
            {eng_v3(hc.x, hc.y + hr * 0.66f, hc.z), cr_w * 1.86f, cr_d * 1.86f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.0f},
            {eng_v3(hc.x, hc.y + hr * 0.72f, hc.z), cr_w * 1.06f, cr_d * 1.06f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.0f}
        };
        append_lofted_tube(ctx, wb, 3, 0.96f, 0.96f, true, false);
        loft_ring_t cone[4] = {
            {eng_v3(hc.x, hc.y + hr * 0.70f, hc.z),              cr_w * 1.06f, cr_d * 1.06f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.0f},
            {eng_v3(hc.x, hc.y + hr * 1.40f, hc.z + hr * 0.14f), cr_w * 0.64f, cr_d * 0.64f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.0f},
            {eng_v3(hc.x, hc.y + hr * 2.04f, hc.z + hr * 0.38f), cr_w * 0.28f, cr_d * 0.28f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.0f},
            {eng_v3(hc.x, hc.y + hr * 2.50f, hc.z + hr * 0.68f), hr * 0.04f,   hr * 0.04f,   HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.0f}
        };
        append_lofted_tube(ctx, cone, 4, 0.96f, 0.96f, false, true);
    } else if (strcmp(ht, "beret") == 0) {
        loft_ring_t br[4] = {
            {eng_v3(hc.x,             hc.y + hr * 0.50f, hc.z + hr * 0.04f), cr_w * 1.08f, cr_d * 1.08f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.0f},
            {eng_v3(hc.x + hr * 0.18f, hc.y + hr * 0.78f, hc.z + hr * 0.10f), cr_w * 1.28f, cr_d * 1.24f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.0f},
            {eng_v3(hc.x + hr * 0.22f, hc.y + hr * 1.00f, hc.z + hr * 0.12f), cr_w * 1.02f, cr_d * 0.98f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.0f},
            {eng_v3(hc.x + hr * 0.18f, hc.y + hr * 1.08f, hc.z + hr * 0.10f), cr_w * 0.28f, cr_d * 0.28f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.0f}
        };
        append_lofted_tube(ctx, br, 4, 0.96f, 0.96f, false, true);
    } else if (strcmp(ht, "hood") == 0) {
        loft_ring_t cowl[4] = {
            {eng_v3(hc.x, hc.y - hr * 0.50f, hc.z + cr_d * 0.52f), cr_w * 1.20f, cr_d * 0.68f, HB_HEAD, HB_CHEST, 0.5f, 0.96f, hat_col, 0.05f},
            {eng_v3(hc.x, hc.y + hr * 0.42f, hc.z + cr_d * 0.42f), cr_w * 1.22f, cr_d * 0.78f, HB_HEAD, HB_HEAD,  1.0f, 0.96f, hat_col, 0.05f},
            {eng_v3(hc.x, hc.y + hr * 0.98f, hc.z + cr_d * 0.22f), cr_w * 1.10f, cr_d * 0.96f, HB_HEAD, HB_HEAD,  1.0f, 0.96f, hat_col, 0.05f},
            {eng_v3(hc.x, hc.y + hr * 1.22f, hc.z + cr_d * 0.44f), cr_w * 0.26f, cr_d * 0.34f, HB_HEAD, HB_HEAD,  1.0f, 0.96f, hat_col, 0.0f}
        };
        append_lofted_tube(ctx, cowl, 4, 0.96f, 0.96f, false, true);
    } else if (strcmp(ht, "cap") == 0 || strcmp(ht, "beanie") == 0) {
        loft_ring_t hd[4] = {
            {eng_v3(hc.x, hc.y + hr * 0.38f, hc.z + hr * 0.04f), cr_w * 1.10f, cr_d * 1.10f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.05f},
            {eng_v3(hc.x, hc.y + hr * 0.74f, hc.z + hr * 0.04f), cr_w * 1.12f, cr_d * 1.12f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.05f},
            {eng_v3(hc.x, hc.y + hr * 1.02f, hc.z + hr * 0.04f), cr_w * 0.78f, cr_d * 0.78f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.05f},
            {eng_v3(hc.x, hc.y + hr * 1.14f, hc.z + hr * 0.06f), cr_w * 0.24f, cr_d * 0.24f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.0f}
        };
        append_lofted_tube(ctx, hd, 4, 0.96f, 0.96f, false, true);
        if (strcmp(ht, "cap") == 0) {
            loft_ring_t bill[2] = {
                {eng_v3(hc.x, hc.y + hr * 0.44f, hc.z - cr_d * 1.05f), cr_w * 0.88f, cr_d * 0.52f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.1f},
                {eng_v3(hc.x, hc.y + hr * 0.52f, hc.z - cr_d * 1.00f), cr_w * 0.88f, cr_d * 0.50f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.1f}
            };
            append_lofted_tube(ctx, bill, 2, 0.96f, 0.96f, true, true);
        }
    }
}

/* --------------------------------------------------------------------------
 * Procedural Albedo, Micro-Pore Normal, Dual-Roughness & SSS Atlas (64..1024px)
 * -------------------------------------------------------------------------- */
static uint32_t h_hash2(uint32_t x, uint32_t y, uint32_t s) {
    uint32_t h = x * 374761393u + y * 668265263u + s * 2246822519u;
    h = (h ^ (h >> 13u)) * 1274126177u;
    return h ^ (h >> 16u);
}

static float h_vnoise(float x, float y, uint32_t s) {
    int ix = (int)floorf(x), iy = (int)floorf(y);
    float fx = x - (float)ix, fy = y - (float)iy;
    fx = fx * fx * (3.0f - 2.0f * fx);
    fy = fy * fy * (3.0f - 2.0f * fy);
    float v00 = (float)(h_hash2((uint32_t)ix,       (uint32_t)iy,       s) & 0xFFFFu) * (1.0f / 65535.0f);
    float v10 = (float)(h_hash2((uint32_t)(ix + 1), (uint32_t)iy,       s) & 0xFFFFu) * (1.0f / 65535.0f);
    float v01 = (float)(h_hash2((uint32_t)ix,       (uint32_t)(iy + 1), s) & 0xFFFFu) * (1.0f / 65535.0f);
    float v11 = (float)(h_hash2((uint32_t)(ix + 1), (uint32_t)(iy + 1), s) & 0xFFFFu) * (1.0f / 65535.0f);
    return eng_lerpf(eng_lerpf(v00, v10, fx), eng_lerpf(v01, v11, fx), fy);
}

static void put_px_sss(uint8_t *al, uint8_t *pb, int sz, int x, int y,
                       float r, float g, float b, float nx, float ny, float rough, float sss) {
    if (x < 0 || y < 0 || x >= sz || y >= sz) return;
    size_t idx = ((size_t)y * (size_t)sz + (size_t)x) * 4u;
    al[idx + 0] = (uint8_t)(eng_clampf(r, 0.0f, 1.0f) * 255.0f);
    al[idx + 1] = (uint8_t)(eng_clampf(g, 0.0f, 1.0f) * 255.0f);
    al[idx + 2] = (uint8_t)(eng_clampf(b, 0.0f, 1.0f) * 255.0f);
    al[idx + 3] = 255u;
    pb[idx + 0] = (uint8_t)(eng_clampf(nx * 0.5f + 0.5f, 0.0f, 1.0f) * 255.0f);
    pb[idx + 1] = (uint8_t)(eng_clampf(ny * 0.5f + 0.5f, 0.0f, 1.0f) * 255.0f);
    /* Encode per-texel hemoglobin SSS in nr_map.z < 0.50 (reconstructed in forward.frag; >=0.50 = non-SSS) */
    pb[idx + 2] = (sss > 0.01f) ? (uint8_t)(eng_clampf(0.50f - 0.40f * sss, 0.08f, 0.49f) * 255.0f) : 240u;
    pb[idx + 3] = (uint8_t)(eng_clampf(rough, 0.05f, 1.0f) * 255.0f);
}

static void synth_human_atlas(const eng_human_dna_t *dna, int sz, uint8_t *al, uint8_t *pb) {
    int half = sz / 2;
    bool anime = (dna->style == ENG_HUMAN_ANIME_CEL || dna->style == ENG_HUMAN_CHIBI_TACTICS);
    bool wood  = (dna->style == ENG_HUMAN_WOODEN_MANNEQUIN);
    bool ps1   = (dna->style == ENG_HUMAN_PS1_RETRO);
    bool hi_pbr = (dna->detail >= ENG_HUMAN_DETAIL_SCULPTED) && !ps1 && !wood;
    float skin_sss_base = (wood || ps1) ? 0.0f : (hi_pbr ? 0.78f : 0.42f);
    float freq = (float)sz / 128.0f;
    uint32_t pseed = (uint32_t)(dna->seed ^ 0x504F5245ull);

    /* Precompute 1D Gaussian LUTs for face chromophore zones -> zero inner-loop expf() on 1024x1024! */
    float fx_chk[513], fy_chk[513], fx_tz[513];
    int lcap = half <= 512 ? half : 512;
    for (int i = 0; i < lcap; i++) {
        float t = (((float)i + 0.5f) / (float)half) * 2.0f - 1.0f;
        float at = fabsf(t);
        fx_chk[i] = expf(-(at - 0.26f) * (at - 0.26f) * 20.0f);
        fy_chk[i] = expf(-(t - 0.14f) * (t - 0.14f) * 20.0f);
        fx_tz[i]  = expf(-t * t * 10.0f);
    }

    for (int y = 0; y < sz; y++) {
        float v = ((float)y + 0.5f) / (float)sz;
        int ly = (y < lcap) ? y : (lcap - 1);
        float fy = (v - 0.25f) / 0.25f;
        for (int x = 0; x < sz; x++) {
            float u = ((float)x + 0.5f) / (float)sz;
            if (x < half && y < half) {
                int lx = (x < lcap) ? x : (lcap - 1);
                float fx = (u - 0.25f) / 0.25f;
                float cheek = fx_chk[lx] * fy_chk[ly];
                float blush = (anime || dna->style == ENG_HUMAN_CARICATURE) ? 0.14f : (0.055f + 0.045f * dna->sex_bias);
                float r = dna->skin_rgb.x + blush * cheek;
                float g = dna->skin_rgb.y - blush * 0.40f * cheek;
                float b = dna->skin_rgb.z - blush * 0.40f * cheek;
                float nx = 0.0f, ny = 0.0f, rough = 0.56f;
                float sss = skin_sss_base;

                if (hi_pbr && !anime) {
                    /* 3-zone dermatological chromophores: golden forehead, crimson mid-face/ears, vascular jaw */
                    if (fy < -0.16f) {
                        float fh_w = eng_clampf((-0.16f - fy) * 1.4f, 0.0f, 1.0f);
                        r += 0.022f * fh_w; g += 0.015f * fh_w; b -= 0.008f * fh_w;
                    } else if (fy > 0.22f) {
                        float jw_c = eng_clampf((fy - 0.22f) * 1.4f, 0.0f, 1.0f) * (1.0f - 0.65f * dna->sex_bias);
                        r -= 0.018f * jw_c; g -= 0.005f * jw_c; b += 0.014f * jw_c;
                    }
                    /* Ear rim (|fx|>0.82) & central nose bridge extra hemoglobin scatter */
                    float ear_nose = (fabsf(fx) > 0.82f) ? 0.85f : (fx_tz[lx] * (fy > -0.10f && fy < 0.20f ? 0.65f : 0.0f));
                    r += 0.026f * ear_nose; g -= 0.010f * ear_nose; b -= 0.010f * ear_nose;
                    sss = eng_clampf(skin_sss_base + 0.16f * fmaxf(cheek, ear_nose), 0.0f, 0.96f);

                    /* Epidermal cellular micro-pore normal relief + melanin micro-mottling + T-zone oil sheen */
                    float ps = 0.24f + 0.05f * (float)(dna->detail - 3);
                    float p0 = h_vnoise((float)x * ps, (float)y * ps, pseed);
                    float px1 = h_vnoise((float)(x + 1) * ps, (float)y * ps, pseed);
                    float py1 = h_vnoise((float)x * ps, (float)(y + 1) * ps, pseed);
                    float mottle = (h_vnoise((float)x * 0.055f, (float)y * 0.055f, pseed ^ 0x99u) - 0.5f) * 0.036f;
                    r += mottle * r; g += mottle * 0.9f * g; b += mottle * 0.85f * b;
                    nx = (p0 - px1) * 0.28f;
                    ny = (p0 - py1) * 0.28f;
                    float tzone = fx_tz[lx] * (fy < 0.22f ? 1.0f : 0.4f);
                    rough = eng_lerpf(0.56f, 0.45f, tzone) + (1.0f - p0) * 0.05f;
                }
                if (strcmp(dna->beard, "stubble") == 0 && fy > 0.34f && fabsf(fx) < 0.38f) {
                    float st_y = eng_clampf((fy - 0.34f) / 0.14f, 0.0f, 1.0f);
                    float st_x = eng_clampf((0.38f - fabsf(fx)) / 0.12f, 0.0f, 1.0f);
                    float st_w = st_y * st_x * (((x ^ y) & 1) ? 0.16f : 0.06f);
                    r *= (1.0f - st_w); g *= (1.0f - st_w); b *= (1.0f - st_w);
                    rough = eng_lerpf(rough, 0.72f, st_y * st_x);
                }
                put_px_sss(al, pb, sz, x, y, r, g, b, nx, ny, rough, sss);
            } else if (x >= half && y < half) {
                /* Upper garment woven cloth / ribbed swimwear / brushed armor */
                int gx = (int)((float)x / fmaxf(freq, 1.0f));
                int gy = (int)((float)y / fmaxf(freq, 1.0f));
                bool is_swim = strcmp(dna->top, "bikini_top") == 0;
                bool is_metal = strcmp(dna->top, "armor_cuirass") == 0 || strcmp(dna->top, "eva_suit") == 0;
                float weave = ((gx + gy) & 1) ? 1.025f : 0.965f;
                float seam = (!is_swim && fabsf(u - 0.74f) < 0.012f && v > 0.10f) ? 0.85f : 1.0f;
                float nx = ((gx & 1) ? 0.06f : -0.06f);
                float ny = (hi_pbr && !is_metal) ? (((gy & 1) ? 0.05f : -0.05f)) : 0.0f;
                float rough = is_metal ? 0.26f : (is_swim ? 0.38f : 0.82f);
                put_px_sss(al, pb, sz, x, y, dna->top_rgb.x * weave * seam, dna->top_rgb.y * weave * seam,
                           dna->top_rgb.z * weave * seam, nx, ny, rough, 0.0f);
            } else if (x < half && y >= half) {
                /* Lower garment twill / swimwear lycra */
                int gx = (int)((float)x / fmaxf(freq, 1.0f));
                int gy = (int)((float)y / fmaxf(freq, 1.0f));
                bool is_swim = strcmp(dna->bottom, "bikini_bottom") == 0;
                float twill = (((gx + gy * 2) & 3) == 0) ? 0.94f : 1.02f;
                float nx = (hi_pbr && is_swim) ? (sinf((float)x * 0.45f) * 0.06f) : 0.0f;
                put_px_sss(al, pb, sz, x, y, dna->bottom_rgb.x * twill, dna->bottom_rgb.y * twill,
                           dna->bottom_rgb.z * twill, nx, ((gy & 1) ? 0.05f : -0.05f), is_swim ? 0.38f : 0.84f, 0.0f);
            } else {
                /* Hair strands + bottom-right material micro-swatches [0.90..1.0]^2:
                   [0.90..0.94]=satin lip+SSS (0.92), [0.94..0.975]=matte white (0.96), [0.975..1.0]=wet cornea (0.985) */
                if (u >= 0.90f && v >= 0.90f) {
                    if (u >= 0.975f && v >= 0.975f) {
                        put_px_sss(al, pb, sz, x, y, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.06f, 0.0f);
                    } else if (u < 0.94f && v < 0.94f && hi_pbr) {
                        float crease = sinf((float)x * 0.65f) * 0.07f;
                        put_px_sss(al, pb, sz, x, y, 1.0f, 1.0f, 1.0f, crease, 0.0f, 0.28f, 0.86f);
                    } else {
                        put_px_sss(al, pb, sz, x, y, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.64f, 0.0f);
                    }
                } else {
                    float sx = (float)x / fmaxf(freq, 1.0f);
                    float fine = hi_pbr ? (0.08f * sinf((float)x * 0.95f + (float)y * 0.12f)) : 0.0f;
                    float root_ao = hi_pbr ? (0.86f + 0.18f * eng_clampf((v - 0.50f) / 0.38f, 0.0f, 1.0f)) : 1.0f;
                    float strand = (0.86f + 0.24f * (0.5f + 0.5f * sinf(sx * 1.4f)) + fine) * root_ao;
                    put_px_sss(al, pb, sz, x, y, dna->hair_rgb.x * strand, dna->hair_rgb.y * strand,
                               dna->hair_rgb.z * strand, sinf(sx) * (hi_pbr ? 0.24f : 0.14f), 0.0f, hi_pbr ? 0.34f : 0.42f, 0.0f);
                }
            }
        }
    }
}

/* --------------------------------------------------------------------------
 * Single-Pass Skinned Inverted-Hull Ink Outline Shell (Zero Extra Draw Calls!)
 * -------------------------------------------------------------------------- */
static void append_inverted_hull_outline(eng_mesh_data_t *md, float thickness, size_t detail_vstart) {
    if (!md || thickness <= 0.0005f || md->vert_count == 0 || md->idx_count == 0) return;
    size_t orig_v = md->vert_count;
    size_t orig_i = md->idx_count;
    if (!hmesh_grow_verts(md, orig_v) || !hmesh_grow_idx(md, orig_i)) return;
    for (size_t i = 0; i < orig_v; i++) {
        eng_vertex_t vt = md->verts[i];
        float t = (i >= detail_vstart) ? 0.0006f : thickness;
        vt.pos[0] += vt.norm[0] * t;
        vt.pos[1] += vt.norm[1] * t;
        vt.pos[2] += vt.norm[2] * t;
        vt.norm[0] = -vt.norm[0]; vt.norm[1] = -vt.norm[1]; vt.norm[2] = -vt.norm[2];
        vt.uv[0] = 0.96f; vt.uv[1] = 0.96f;
        vt.color[0] = 0.05f; vt.color[1] = 0.04f; vt.color[2] = 0.07f; vt.color[3] = 1.0f;
        md->verts[orig_v + i] = vt;
    }
    md->vert_count += orig_v;
    for (size_t i = 0; i + 2 < orig_i; i += 3) {
        md->indices[orig_i + i + 0] = (uint32_t)orig_v + md->indices[i + 0];
        md->indices[orig_i + i + 1] = (uint32_t)orig_v + md->indices[i + 2];
        md->indices[orig_i + i + 2] = (uint32_t)orig_v + md->indices[i + 1];
    }
    md->idx_count += orig_i;
}

/* --------------------------------------------------------------------------
 * High-Realism Anatomical Body, 5-Finger Hand & 5-Toe Foot Builders (detail >= 3)
 * -------------------------------------------------------------------------- */
typedef struct {
    float y_hips, torso_h, y_neck, slouch_z, belly_z, bust_z, s_sc;
    float pelv_rx, pelv_rz, waist_rx, waist_rz, chest_rx, chest_rz, sh_hw, trap_rx, col_rx;
    float cloth_pad, fem, musc, fat, expose;
    bool is_bikini_top;
} torso_anat_t;

static eng_vec3_t eval_sculpted_torso_pt(const torso_anat_t *ta, float yt, float a) {
    /* Smooth 7-station spline base interpolated at normalized torso height yt in [0..1] */
    static const float ky[7] = { 0.04f, 0.15f, 0.36f, 0.64f, 0.86f, 0.94f, 1.00f };
    float rx_k[7] = {
        eng_lerpf(ta->pelv_rx, ta->waist_rx, 0.65f) + ta->cloth_pad * 0.6f,
        ta->waist_rx + ta->cloth_pad,
        eng_lerpf(ta->waist_rx, ta->chest_rx, 0.36f) + ta->cloth_pad,
        ta->chest_rx + ta->cloth_pad,
        ta->sh_hw * 0.96f + ta->cloth_pad,
        ta->trap_rx,
        ta->col_rx
    };
    float rz_k[7] = {
        eng_lerpf(ta->pelv_rz, ta->waist_rz, 0.65f) + ta->cloth_pad * 0.6f,
        ta->waist_rz + ta->cloth_pad,
        eng_lerpf(ta->waist_rz, ta->chest_rz, 0.36f) + ta->cloth_pad,
        ta->chest_rz + ta->cloth_pad,
        ta->chest_rz * 0.80f + ta->cloth_pad,
        ta->chest_rz * 0.54f + ta->cloth_pad * 0.4f,
        ta->col_rx * 0.95f
    };
    float cz_k[7] = {
        ta->belly_z * 0.45f, ta->belly_z * 0.65f, ta->belly_z,
        ta->slouch_z * 0.6f + ta->bust_z, ta->slouch_z * 0.9f, ta->slouch_z, ta->slouch_z
    };
    int seg = 0;
    while (seg < 5 && yt > ky[seg + 1]) seg++;
    float lt = eng_clampf((yt - ky[seg]) / fmaxf(ky[seg + 1] - ky[seg], 1e-4f), 0.0f, 1.0f);
    int s0 = seg > 0 ? seg - 1 : 0, s1 = seg, s2 = seg + 1, s3 = seg + 2 < 7 ? seg + 2 : 6;
    float rx = fmaxf(cr_f(rx_k[s0], rx_k[s1], rx_k[s2], rx_k[s3], lt), 0.005f);
    float rz = fmaxf(cr_f(rz_k[s0], rz_k[s1], rz_k[s2], rz_k[s3], lt), 0.005f);
    float cz = cr_f(cz_k[s0], cz_k[s1], cz_k[s2], cz_k[s3], lt);
    float py = ta->y_hips + yt * ta->torso_h;

    float s = sinf(a), ca = cosf(a); /* ca > 0 = front (-Z), ca < 0 = back (+Z) */
    float sq = 1.0f + 0.18f * 0.14f * fabsf(s * ca);
    float px = s * rx * sq;
    float pz = cz - ca * rz * sq;

    float aa = fabsf(a);
    float ex = ta->expose;
    if (ca > 0.05f) {
        /* 1. Seamless Teardrop Mammary Volume (female) & Sculpted Pectoral Plates (male) */
        if (ta->fem > 0.15f) {
            float dy_b = (yt >= 0.58f) ? ((yt - 0.58f) / 0.23f) : ((0.58f - yt) / 0.125f);
            float v_tear = (dy_b < 1.3f) ? expf(-dy_b * dy_b * 2.1f) : 0.0f;
            float u_lobe = expf(-((aa - 0.42f) * (aa - 0.42f) * 12.5f));
            float bust_d = (0.014f + 0.052f * ta->fem + 0.016f * ta->fat * ta->fem) * ta->s_sc * (ta->is_bikini_top ? 1.0f : 0.72f);
            pz -= bust_d * v_tear * u_lobe * ca;
            px += (s >= 0.0f ? 1.0f : -1.0f) * bust_d * 0.22f * v_tear * u_lobe;
        }
        if (ta->fem < 0.85f && ex > 0.25f) {
            float pec_y = expf(-((yt - 0.68f) * (yt - 0.68f) * 46.0f));
            float pec_x = (aa > 0.06f && aa < 0.82f) ? sinf(((aa - 0.06f) / 0.76f) * ENG_HUMAN_PI) : 0.0f;
            pz -= (0.010f + 0.022f * ta->musc) * (1.0f - ta->fem) * ex * ta->s_sc * pec_y * pec_x;
        }
        /* 2. Clavicles & Suprasternal Jugular Hollow */
        float clav = expf(-((yt - 0.885f) * (yt - 0.885f) * 320.0f)) * (aa > 0.12f && aa < 0.88f ? sinf(((aa - 0.12f) / 0.76f) * ENG_HUMAN_PI) : 0.0f);
        float jug  = expf(-(aa * aa * 45.0f + (yt - 0.89f) * (yt - 0.89f) * 280.0f));
        pz -= (0.008f * clav - 0.009f * jug) * ex * ta->s_sc;

        /* 3. Linea Alba, Recessed Navel & Toned Abdominals / Costal Arch */
        float tone = ta->musc * (1.0f - 0.65f * ta->fat) * ex;
        float linea = expf(-aa * aa * 75.0f) * (yt > 0.16f && yt < 0.62f ? 1.0f : 0.0f);
        float navel = ta->is_bikini_top ? expf(-(aa * aa * 180.0f + (yt - 0.22f) * (yt - 0.22f) * 520.0f)) : 0.0f;
        float abs_r = (yt > 0.22f && yt < 0.54f && aa > 0.06f && aa < 0.42f)
                    ? (0.5f + 0.5f * cosf((yt - 0.22f) * 58.0f)) * sinf(((aa - 0.06f) / 0.36f) * ENG_HUMAN_PI) : 0.0f;
        pz += (0.006f * linea * ex + 0.012f * navel - 0.009f * tone * abs_r) * ta->s_sc;
    } else if (ca < -0.05f) {
        /* 4. Vertebral Spine Furrow & Scapulae on Back (+Z, a near +-pi) */
        float ba = ENG_HUMAN_PI - aa;
        float spine_g = expf(-ba * ba * 52.0f) * (yt > 0.12f && yt < 0.86f ? 1.0f : 0.0f);
        float scap = expf(-((ba - 0.42f) * (ba - 0.42f) * 18.0f + (yt - 0.70f) * (yt - 0.70f) * 42.0f));
        pz += (-0.011f * spine_g + 0.010f * scap * (0.4f + 0.6f * ta->musc)) * ex * ta->s_sc;
    }
    return eng_v3(px, py, pz);
}

/* Articulated 5-finger sculpted hand (metacarpal palm + opposable thumb + 4 cascade-curled fingers + fingernails) */
static void append_articulated_hand(const hbuild_ctx_t *ctx, int side_idx, float dir,
                                    eng_vec3_t wr, float arm_r, float s_sc, float fem,
                                    float hand_mult, float a_hand,
                                    eng_vec4_t hand_c, bool gloved, float su, float sv) {
    uint8_t b_fa  = (side_idx == 0) ? HB_TWIST_FA_L : HB_TWIST_FA_R;
    uint8_t b_ha  = (side_idx == 0) ? HB_HAND_L     : HB_HAND_R;
    uint8_t b_fg0 = (side_idx == 0) ? HB_FING_L0    : HB_FING_R0;
    uint8_t b_ft0 = (side_idx == 0) ? HB_FTIP_L0    : HB_FTIP_R0;

    /* Scale hand length with stature (not bicep bulk!) while matching wrist ring seamlessly to forearm wrist */
    float hl = (0.090f - 0.008f * fem) * s_sc * hand_mult * eng_lerpf(1.0f, a_hand, 0.45f);
    float wri_rx = arm_r * 0.63f;
    float wri_rz = arm_r * 0.71f;
    eng_vec4_t vc = (ctx->use_atlas && !gloved) ? (eng_vec4_t){1, 1, 1, 1} : hand_c;
    float hu = (ctx->use_atlas && !gloved) ? su : 0.96f;
    float hv = (ctx->use_atlas && !gloved) ? sv : 0.96f;

    hbuild_ctx_t pctx = *ctx;
    if (pctx.slices > 20) pctx.slices = 20;
    if (pctx.subdiv > 2) pctx.subdiv = 2;

    /* 1. Contoured Metacarpal Palm (seamless transition from forearm wrist to arched knuckle bridge) */
    loft_ring_t palm[4] = {
        {eng_v3(wr.x + dir * 0.015f * hl, wr.y - hl * 0.82f, wr.z - 0.02f * hl), hl * 0.17f, hl * 0.42f, b_ha, b_ha, 1.0f, hv, vc, 0.28f},
        {eng_v3(wr.x + dir * 0.010f * hl, wr.y - hl * 0.50f, wr.z - 0.02f * hl), eng_lerpf(wri_rx, hl * 0.18f, 0.70f), eng_lerpf(wri_rz, hl * 0.41f, 0.72f), b_ha, b_ha, 1.0f, hv, vc, 0.22f},
        {eng_v3(wr.x,                     wr.y - hl * 0.18f, wr.z - 0.01f * hl), eng_lerpf(wri_rx, hl * 0.19f, 0.35f), eng_lerpf(wri_rz, hl * 0.36f, 0.35f), b_ha, b_ha, 1.0f, hv, vc, 0.14f},
        {eng_v3(wr.x,                     wr.y + hl * 0.04f, wr.z),              wri_rx,     wri_rz,     b_ha, b_fa, 0.55f, hv, vc, 0.10f}
    };
    append_lofted_tube(&pctx, palm, 4, hu, hu, true, false);
    /* Thenar thumb muscle cushion on front-inner palm */
    append_skinned_ellipsoid(&pctx, eng_v3(wr.x - dir * 0.08f * hl, wr.y - hl * 0.38f, wr.z - hl * 0.25f),
                             eng_v3(hl * 0.14f, hl * 0.24f, hl * 0.18f), 4, 6, vc, b_ha, hu, hv);

    /* 2. Opposable Thumb (f=0) + 4 Gracefully Adducted Cascade-Curled Fingers (Index..Pinky, f=1..4) */
    static const float k_flen[5] = { 0.52f, 0.72f, 0.80f, 0.75f, 0.60f };
    static const float k_frad[5] = { 0.102f, 0.086f, 0.090f, 0.084f, 0.072f };
    int fsegs = (ctx->detail >= 5) ? 8 : 6;
    eng_vec4_t nail_c = {0.95f, 0.84f, 0.82f, 1.0f};
    float nail_uv = ctx->use_atlas ? 0.985f : 0.96f;

    for (int f = 0; f < 5; f++) {
        uint8_t bf_p = (uint8_t)(b_fg0 + f);
        uint8_t bf_d = (uint8_t)(b_ft0 + f);
        eng_vec3_t fp[4];
        float fr[4];
        float r0 = hl * k_frad[f];
        float fl = hl * k_flen[f];
        if (f == 0) {
            /* Thumb angled forward (-Z) and naturally opposed inward */
            fp[0] = eng_v3(wr.x - dir * 0.06f * hl, wr.y - hl * 0.34f, wr.z - hl * 0.30f);
            fp[1] = eng_v3(wr.x - dir * 0.04f * hl, wr.y - hl * 0.56f, wr.z - hl * 0.48f);
            fp[2] = eng_v3(wr.x - dir * 0.07f * hl, wr.y - hl * 0.74f, wr.z - hl * 0.58f);
            fp[3] = eng_v3(wr.x - dir * 0.12f * hl, wr.y - hl * 0.88f, wr.z - hl * 0.62f);
        } else {
            float uf = ((float)(f - 1) / 3.0f) * 2.0f - 1.0f; /* -1 = index (-Z), +1 = pinky (+Z) */
            float kz = wr.z - 0.02f * hl + uf * hl * 0.31f;
            float ky = wr.y - hl * (0.78f + 0.05f * uf * uf);
            float kx = wr.x + dir * 0.015f * hl;
            float curl = (0.14f + 0.05f * (float)(f - 1)) * hl; /* natural relaxed inward finger curve */
            fp[0] = eng_v3(kx,                      ky,             kz);
            fp[1] = eng_v3(kx - dir * curl * 0.26f, ky - fl * 0.42f, kz - 0.015f * hl);
            fp[2] = eng_v3(kx - dir * curl * 0.66f, ky - fl * 0.76f, kz - 0.030f * hl);
            fp[3] = eng_v3(kx - dir * curl * 1.05f, ky - fl * 1.00f, kz - 0.040f * hl);
        }
        fr[0] = r0 * 1.04f; fr[1] = r0 * 0.93f; fr[2] = r0 * 0.80f; fr[3] = r0 * 0.58f;

        uint32_t vbase = (uint32_t)ctx->md->vert_count;
        int stride = fsegs + 1;
        for (int p = 0; p < 4; p++) {
            eng_vec3_t tan = eng_v3_norm(eng_v3_sub(fp[p < 3 ? p + 1 : 3], fp[p > 0 ? p - 1 : 0]));
            eng_vec3_t ref = (fabsf(tan.z) < 0.85f) ? eng_v3(0, 0, -1) : eng_v3(0, 1, 0);
            eng_vec3_t b1 = eng_v3_norm(eng_v3_cross(ref, tan));
            eng_vec3_t b2 = eng_v3_norm(eng_v3_cross(tan, b1));
            uint8_t jb0 = (p >= 2) ? bf_d : bf_p;
            uint8_t jb1 = (p == 0) ? b_ha : bf_p;
            float jw0   = (p == 0) ? 0.65f : 1.0f;
            for (int j = 0; j <= fsegs; j++) {
                float a = ((float)j / (float)fsegs) * 2.0f * ENG_HUMAN_PI;
                float ca = cosf(a), sa = sinf(a);
                eng_vec3_t n = eng_v3_norm(eng_v3_add(eng_v3_scale(b1, ca), eng_v3_scale(b2, sa)));
                eng_vec3_t pt = eng_v3_add(fp[p], eng_v3_scale(n, fr[p]));
                hmesh_push_v(ctx->md, pt, n, hu, hv, shade_col(ctx, vc, pt, n, 1.0f), jb0, jb1, jw0);
            }
        }
        for (int p = 0; p < 3; p++) {
            for (int j = 0; j < fsegs; j++) {
                uint32_t a = vbase + (uint32_t)(p * stride + j);
                uint32_t b = vbase + (uint32_t)((p + 1) * stride + j);
                hmesh_push_tri(ctx->md, a, a + 1u, b);
                hmesh_push_tri(ctx->md, b, a + 1u, b + 1u);
            }
        }
        /* Rounded fingertip cap */
        eng_vec3_t tip_dir = eng_v3_norm(eng_v3_sub(fp[3], fp[2]));
        eng_vec3_t tip_pt = eng_v3_add(fp[3], eng_v3_scale(tip_dir, fr[3] * 0.65f));
        uint32_t tc = hmesh_push_v(ctx->md, tip_pt, tip_dir, hu, hv, shade_col(ctx, vc, tip_pt, tip_dir, 1.0f), bf_d, bf_d, 1.0f);
        uint32_t ring3 = vbase + (uint32_t)(3 * stride);
        for (int j = 0; j < fsegs; j++) {
            hmesh_push_tri(ctx->md, tc, ring3 + (uint32_t)(j + 1), ring3 + (uint32_t)j);
        }
        /* Crisp separate dorsal keratin fingernail plate on near_realistic (zero cross-quadrant UV bleed!) */
        if (!gloved && ctx->detail >= 5) {
            eng_vec3_t dn = eng_v3_norm(eng_v3(dir, 0.15f, f == 0 ? -0.35f : 0.0f));
            eng_vec3_t lat = eng_v3_norm(eng_v3_cross(tip_dir, dn));
            eng_vec3_t nb0 = eng_v3_add(eng_v3_lerp(fp[2], fp[3], 0.18f), eng_v3_scale(dn, fr[2] * 0.96f));
            eng_vec3_t nb1 = eng_v3_add(eng_v3_lerp(fp[2], fp[3], 0.95f), eng_v3_scale(dn, fr[3] * 0.98f));
            float nw0 = fr[2] * 0.62f, nw1 = fr[3] * 0.56f;
            eng_vec4_t nc = shade_col(ctx, nail_c, nb1, dn, 1.02f);
            uint32_t n0 = hmesh_push_v(ctx->md, eng_v3_sub(nb0, eng_v3_scale(lat, nw0)), dn, nail_uv, nail_uv, nc, bf_d, bf_d, 1.0f);
            uint32_t n1 = hmesh_push_v(ctx->md, eng_v3_add(nb0, eng_v3_scale(lat, nw0)), dn, nail_uv, nail_uv, nc, bf_d, bf_d, 1.0f);
            uint32_t n2 = hmesh_push_v(ctx->md, eng_v3_add(nb1, eng_v3_scale(lat, nw1)), dn, nail_uv, nail_uv, nc, bf_d, bf_d, 1.0f);
            uint32_t n3 = hmesh_push_v(ctx->md, eng_v3_sub(nb1, eng_v3_scale(lat, nw1)), dn, nail_uv, nail_uv, nc, bf_d, bf_d, 1.0f);
            hmesh_push_tri(ctx->md, n0, n2, n1);
            hmesh_push_tri(ctx->md, n0, n3, n2);
        }
    }
}

/* --------------------------------------------------------------------------
 * Master 10-Style x 6-Detail-Tier (60-Stage) Procedural Human Builder
 * -------------------------------------------------------------------------- */
static bool gen_human_internal(const eng_human_dna_t *dna_in, eng_human_asset_t *out,
                               bool skip_tex, int force_use_atlas) {
    if (!out) return false;
    memset(out, 0, sizeof(*out));
    eng_mesh_data_init(&out->mesh);
    eng_skeleton_init(&out->skeleton);

    eng_human_dna_t dna;
    if (dna_in) dna = *dna_in;
    else eng_human_dna_init(42ull, ENG_HUMAN_REALISTIC_LOWRES, &dna);
    if (dna.style < 0 || dna.style >= ENG_HUMAN_STYLE_COUNT) dna.style = ENG_HUMAN_REALISTIC_LOWRES;
    if (dna.detail < 0 || dna.detail >= ENG_HUMAN_DETAIL_COUNT) dna.detail = ENG_HUMAN_DETAIL_LOW;

    const human_style_spec_t *st = &k_styles[dna.style];
    float c_amp = eng_clampf(dna.caricature, 0.0f, 1.0f);
    eng_human_archetype_t arch = dna.archetype;
    if (arch == ENG_ARCH_AUTO && c_amp > 0.25f) {
        arch = (eng_human_archetype_t)(2 + (int)(eng_seed_derive(dna.seed, 0x41524348u, 0) % 6u));
    }

    /* Archetype silhouette multipliers scaled by caricature strength */
    float a_sh = 1.0f, a_chest = 1.0f, a_belly = 0.0f, a_leg = 1.0f, a_arm = 1.0f, a_head = 1.0f, a_hand = 1.0f;
    if (arch == ENG_ARCH_BRUTE)   { a_sh = 1.38f; a_chest = 1.35f; a_leg = 0.84f; a_hand = 1.35f; dna.jaw_width = fmaxf(dna.jaw_width, 0.7f); }
    if (arch == ENG_ARCH_LANKY)   { a_sh = 0.80f; a_leg = 1.18f; a_arm = 1.15f; a_head = 0.90f; dna.nose_len = fmaxf(dna.nose_len, 0.6f); }
    if (arch == ENG_ARCH_POMPOUS) { a_chest = 1.28f; a_belly = 0.35f; a_head = 1.12f; a_leg = 0.86f; dna.chin_len = fmaxf(dna.chin_len, 0.5f); }
    if (arch == ENG_ARCH_SLY)     { a_sh = 0.88f; a_head = 1.08f; dna.posture_slouch += 0.20f * c_amp; dna.nose_len = fmaxf(dna.nose_len, 0.75f); dna.ear_size = fmaxf(dna.ear_size, 0.65f); }
    if (arch == ENG_ARCH_JOLLY)   { a_belly = 0.45f; dna.fat = fmaxf(dna.fat, 0.65f); a_head = 1.15f; dna.cheek_width = fmaxf(dna.cheek_width, 0.7f); }
    if (arch == ENG_ARCH_GAUNT)   { a_sh = 0.86f; a_chest = 0.80f; a_leg = 1.12f; dna.fat *= 0.3f; dna.brow_ridge = fmaxf(dna.brow_ridge, 0.65f); }

    a_sh    = eng_lerpf(1.0f, a_sh,    c_amp);
    a_chest = eng_lerpf(1.0f, a_chest, c_amp);
    a_leg   = eng_lerpf(1.0f, a_leg,   c_amp);
    a_arm   = eng_lerpf(1.0f, a_arm,   c_amp);
    a_head  = eng_lerpf(1.0f, a_head,  c_amp);
    a_hand  = eng_lerpf(1.0f, a_hand,  c_amp);

    /* Age & style height computation */
    float age = eng_clampf(dna.age_years > 1.0f ? dna.age_years : 28.0f, 6.0f, 85.0f);
    float age_h_mult = (age < 18.0f) ? (0.58f + 0.42f * (age - 6.0f) / 12.0f)
                                     : (age > 60.0f ? (1.0f - 0.05f * (age - 60.0f) / 25.0f) : 1.0f);
    float age_head_mult = (age < 18.0f) ? (1.0f + 0.28f * (18.0f - age) / 12.0f) : 1.0f;
    float base_h = (dna.height_m > 0.4f ? dna.height_m : 1.74f) * age_h_mult;
    if (dna.style == ENG_HUMAN_CHIBI_TACTICS) base_h *= 0.68f;
    if (dna.style == ENG_HUMAN_NOIR_ANGULAR)  base_h *= 1.08f;

    bool is_chibi = (dna.style == ENG_HUMAN_CHIBI_TACTICS);
    bool is_anime = (dna.style == ENG_HUMAN_ANIME_CEL || is_chibi);
    float head_h = (base_h / st->heads_tall) * age_head_mult * a_head;
    float head_r = head_h * 0.50f;
    float neck_h = head_h * (is_chibi ? 0.04f : (is_anime ? 0.14f : 0.18f));
    float rem_h  = fmaxf(base_h - head_h - neck_h, base_h * 0.42f);
    float leg_h  = rem_h * (is_chibi ? 0.42f : 0.56f) * a_leg;
    float torso_h = fmaxf(rem_h - leg_h, base_h * 0.22f);
    float plinth_h = ((dna.plinth == 1) || (dna.plinth < 0 && st->default_plinth)) ? 0.08f : 0.0f;

    /* Anatomical body widths from sex_bias (0=male..1=female), muscle & fat */
    float fem  = eng_clampf(dna.sex_bias, 0.0f, 1.0f);
    float musc = eng_clampf(dna.muscle, 0.0f, 1.0f);
    float fat  = eng_clampf(dna.fat, 0.0f, 1.0f);
    float s_sc = base_h / 1.74f;

    float sh_hw    = (0.215f - 0.032f * fem + 0.042f * musc + 0.028f * fat) * st->shoulder_mult * a_sh * s_sc;
    float chest_rx = (0.172f - 0.020f * fem + 0.036f * musc + 0.052f * fat) * st->shoulder_mult * a_chest * s_sc;
    float chest_rz = (0.118f - 0.006f * fem + 0.024f * musc + 0.056f * fat) * a_chest * s_sc;
    float waist_rx = (0.138f - 0.026f * fem - 0.010f * musc + 0.092f * fat) * st->waist_mult * s_sc;
    float waist_rz = (0.100f - 0.012f * fem - 0.006f * musc + 0.102f * fat + 0.05f * a_belly * c_amp) * st->waist_mult * s_sc;
    float hip_rx   = (0.154f + 0.034f * fem + 0.008f * musc + 0.072f * fat) * st->hip_mult * s_sc;
    float hip_rz   = (0.112f + 0.018f * fem + 0.008f * musc + 0.066f * fat) * st->hip_mult * s_sc;
    float thigh_r  = (0.072f + 0.010f * fem + 0.016f * musc + 0.036f * fat) * st->limb_mult * s_sc;
    float calf_r   = (0.048f - 0.003f * fem + 0.010f * musc + 0.018f * fat) * st->limb_mult * s_sc;
    float arm_r    = (0.045f - 0.006f * fem + 0.018f * musc + 0.022f * fat) * st->limb_mult * s_sc;
    float arm_len  = torso_h * 1.18f * a_arm;

    float y_hips  = plinth_h + leg_h;
    float y_spine = y_hips + torso_h * 0.42f;
    float y_chest = y_hips + torso_h * 0.82f;
    float y_neck  = y_hips + torso_h;
    float slouch_z = -dna.posture_slouch * torso_h * 0.25f;
    float y_head  = y_neck + neck_h + head_r * (is_chibi ? 0.56f : (is_anime ? 0.64f : (0.72f - 0.05f * fem)));

    /* 1. Build 20 Core Bones (0..19) + Optional 26 Twist/Finger/Toe Bones (20..45 <= 48 WebGL2 cap!) */
    eng_skeleton_t *sk = &out->skeleton;
    int b_hips  = eng_skeleton_add_bone(sk, "hips",  -1,     eng_v3(0.0f, y_hips, 0.0f), eng_quat_identity(), eng_v3(1, 1, 1));
    int b_spine = eng_skeleton_add_bone(sk, "spine", b_hips, eng_v3(0.0f, y_spine - y_hips, slouch_z * 0.35f), eng_quat_identity(), eng_v3(1, 1, 1));
    int b_chest = eng_skeleton_add_bone(sk, "chest", b_spine,eng_v3(0.0f, y_chest - y_spine, slouch_z * 0.45f), eng_quat_identity(), eng_v3(1, 1, 1));
    int b_neck  = eng_skeleton_add_bone(sk, "neck",  b_chest,eng_v3(0.0f, y_neck - y_chest, slouch_z * 0.20f), eng_quat_identity(), eng_v3(1, 1, 1));
    int b_head  = eng_skeleton_add_bone(sk, "head",  b_neck, eng_v3(0.0f, y_head - y_neck, 0.0f), eng_quat_identity(), eng_v3(1, 1, 1));
    int b_jaw   = eng_skeleton_add_bone(sk, "jaw",   b_head, eng_v3(0.0f, -head_r * 0.45f, -head_r * 0.20f), eng_quat_identity(), eng_v3(1, 1, 1));

    float arm_splay_el = (0.042f + 0.035f * fat) * s_sc;
    float arm_splay_wr = 0.022f * s_sc;
    float ax_sh_mag = sh_hw * 0.82f + arm_r * 0.14f;
    float y_sh_off = torso_h * 0.048f;

    int b_sh_l = eng_skeleton_add_bone(sk, "shoulder_l", b_chest, eng_v3(-sh_hw * 0.50f, y_sh_off, 0.0f), eng_quat_identity(), eng_v3(1, 1, 1));
    int b_ar_l = eng_skeleton_add_bone(sk, "upper_arm_l", b_sh_l, eng_v3(-(ax_sh_mag - sh_hw * 0.50f), 0.0f, 0.0f), eng_quat_identity(), eng_v3(1, 1, 1));
    int b_fa_l = eng_skeleton_add_bone(sk, "forearm_l",  b_ar_l,  eng_v3(-arm_splay_el, -arm_len * 0.48f, 0.018f * s_sc), eng_quat_identity(), eng_v3(1, 1, 1));
    int b_ha_l = eng_skeleton_add_bone(sk, "hand_l",     b_fa_l,  eng_v3(-arm_splay_wr, -arm_len * 0.48f, -0.044f * s_sc), eng_quat_identity(), eng_v3(1, 1, 1));

    int b_sh_r = eng_skeleton_add_bone(sk, "shoulder_r", b_chest, eng_v3( sh_hw * 0.50f, y_sh_off, 0.0f), eng_quat_identity(), eng_v3(1, 1, 1));
    int b_ar_r = eng_skeleton_add_bone(sk, "upper_arm_r", b_sh_r, eng_v3( (ax_sh_mag - sh_hw * 0.50f), 0.0f, 0.0f), eng_quat_identity(), eng_v3(1, 1, 1));
    int b_fa_r = eng_skeleton_add_bone(sk, "forearm_r",  b_ar_r,  eng_v3( arm_splay_el, -arm_len * 0.48f, 0.018f * s_sc), eng_quat_identity(), eng_v3(1, 1, 1));
    int b_ha_r = eng_skeleton_add_bone(sk, "hand_r",     b_fa_r,  eng_v3( arm_splay_wr, -arm_len * 0.48f, -0.044f * s_sc), eng_quat_identity(), eng_v3(1, 1, 1));

    float hip_x = hip_rx * 0.56f;
    float leg_seg = leg_h * 0.5f;
    int b_hl = eng_skeleton_add_bone(sk, "hip_l",   b_hips, eng_v3(-hip_x, 0.0f, 0.0f), eng_quat_identity(), eng_v3(1, 1, 1));
    int b_kl = eng_skeleton_add_bone(sk, "knee_l",  b_hl,   eng_v3(0.0f, -leg_seg, 0.0f), eng_quat_identity(), eng_v3(1, 1, 1));
    int b_al = eng_skeleton_add_bone(sk, "ankle_l", b_kl,   eng_v3(0.0f, -leg_seg, 0.0f), eng_quat_identity(), eng_v3(1, 1, 1));

    int b_hr = eng_skeleton_add_bone(sk, "hip_r",   b_hips, eng_v3( hip_x, 0.0f, 0.0f), eng_quat_identity(), eng_v3(1, 1, 1));
    int b_kr = eng_skeleton_add_bone(sk, "knee_r",  b_hr,   eng_v3(0.0f, -leg_seg, 0.0f), eng_quat_identity(), eng_v3(1, 1, 1));
    int b_ar = eng_skeleton_add_bone(sk, "ankle_r", b_kr,   eng_v3(0.0f, -leg_seg, 0.0f), eng_quat_identity(), eng_v3(1, 1, 1));

    if (dna.detail >= ENG_HUMAN_DETAIL_SCULPTED) {
        float hl_b = (0.090f - 0.008f * fem) * s_sc * st->hand_mult * eng_lerpf(1.0f, a_hand, 0.45f);
        eng_skeleton_add_bone(sk, "forearm_twist_l", b_fa_l, eng_v3(-arm_splay_wr * 0.5f, -arm_len * 0.24f, -0.022f * s_sc), eng_quat_identity(), eng_v3(1, 1, 1));
        eng_skeleton_add_bone(sk, "forearm_twist_r", b_fa_r, eng_v3( arm_splay_wr * 0.5f, -arm_len * 0.24f, -0.022f * s_sc), eng_quat_identity(), eng_v3(1, 1, 1));
        eng_skeleton_add_bone(sk, "thigh_twist_l",   b_hl,   eng_v3(0.0f, -leg_seg * 0.5f, 0.0f), eng_quat_identity(), eng_v3(1, 1, 1));
        eng_skeleton_add_bone(sk, "thigh_twist_r",   b_hr,   eng_v3(0.0f, -leg_seg * 0.5f, 0.0f), eng_quat_identity(), eng_v3(1, 1, 1));
        for (int hs_i = 0; hs_i < 2; hs_i++) {
            int p_hand = (hs_i == 0) ? b_ha_l : b_ha_r;
            float sgn = (hs_i == 0) ? -1.0f : 1.0f;
            int fg_idx[5];
            for (int f = 0; f < 5; f++) {
                char bnm[20];
                snprintf(bnm, sizeof(bnm), "finger_%c%d", hs_i == 0 ? 'l' : 'r', f);
                eng_vec3_t off = (f == 0) ? eng_v3(-sgn * 0.06f * hl_b, -hl_b * 0.34f, -hl_b * 0.30f)
                                          : eng_v3(sgn * 0.015f * hl_b, -hl_b * 0.78f, (((float)(f - 1) / 3.0f) * 2.0f - 1.0f) * hl_b * 0.31f);
                fg_idx[f] = eng_skeleton_add_bone(sk, bnm, p_hand, off, eng_quat_identity(), eng_v3(1, 1, 1));
            }
            for (int f = 0; f < 5; f++) {
                char bnm[20];
                snprintf(bnm, sizeof(bnm), "ftip_%c%d", hs_i == 0 ? 'l' : 'r', f);
                eng_skeleton_add_bone(sk, bnm, fg_idx[f], eng_v3(0.0f, -hl_b * 0.36f, f == 0 ? -hl_b * 0.26f : 0.0f), eng_quat_identity(), eng_v3(1, 1, 1));
            }
        }
        eng_skeleton_add_bone(sk, "toe_l", b_al, eng_v3(0.0f, -0.05f * s_sc, -0.07f * s_sc), eng_quat_identity(), eng_v3(1, 1, 1));
        eng_skeleton_add_bone(sk, "toe_r", b_ar, eng_v3(0.0f, -0.05f * s_sc, -0.07f * s_sc), eng_quat_identity(), eng_v3(1, 1, 1));
    }
    eng_skeleton_compute_inv_bind(sk);

    out->bone_head   = (uint8_t)b_head;
    out->bone_chest  = (uint8_t)b_chest;
    out->bone_hand_l = (uint8_t)b_ha_l;
    out->bone_hand_r = (uint8_t)b_ha_r;

    /* 2. Configure 2-Bone IK Leg Gait + Upper-Body Arm Swing / Breathing / Head Look */
    out->gait.stride_length = leg_h * 0.68f;
    out->gait.step_height   = leg_h * 0.20f;
    out->gait.cycle_hz      = is_chibi ? 2.2f : 1.65f;
    out->gait.limb_count    = 2u;
    out->gait.hip_bone[0]   = (uint8_t)b_hl; out->gait.knee_bone[0] = (uint8_t)b_kl; out->gait.ankle_bone[0] = (uint8_t)b_al;
    out->gait.hip_bone[1]   = (uint8_t)b_hr; out->gait.knee_bone[1] = (uint8_t)b_kr; out->gait.ankle_bone[1] = (uint8_t)b_ar;
    out->gait.rest_foot_offset[0] = eng_v3(-hip_x, plinth_h, 0.0f);
    out->gait.rest_foot_offset[1] = eng_v3( hip_x, plinth_h, 0.0f);
    out->gait.pole_dir[0] = eng_v3(0.0f, 0.0f, -1.0f);
    out->gait.pole_dir[1] = eng_v3(0.0f, 0.0f, -1.0f);
    out->gait.phase_offset[0] = 0.0f;
    out->gait.phase_offset[1] = 0.5f;
    out->gait.chest_bone     = (uint8_t)b_chest;
    out->gait.head_bone      = (uint8_t)b_head;
    out->gait.jaw_bone       = (uint8_t)b_jaw;
    out->gait.arm_l_bone     = (uint8_t)b_ar_l;
    out->gait.forearm_l_bone = (uint8_t)b_fa_l;
    out->gait.arm_r_bone     = (uint8_t)b_ar_r;
    out->gait.forearm_r_bone = (uint8_t)b_fa_r;

    /* 3. Determine Material Palette & Atlas Policy */
    bool use_atlas = (force_use_atlas >= 0) ? (force_use_atlas != 0)
                   : ((dna.use_atlas == 1) || (dna.use_atlas < 0 && st->default_atlas));
    bool is_mannequin = (dna.style == ENG_HUMAN_WOODEN_MANNEQUIN);
    if (is_mannequin) {
        float wv = 0.88f + 0.18f * (float)(dna.seed % 5u) * 0.25f;
        dna.skin_rgb   = eng_v3(0.80f * wv, 0.64f * wv, 0.45f * wv);
        dna.top_rgb    = eng_v3(0.73f * wv, 0.56f * wv, 0.38f * wv);
        dna.bottom_rgb = eng_v3(0.65f * wv, 0.49f * wv, 0.33f * wv);
        dna.hair_rgb   = eng_v3(0.46f * wv, 0.32f * wv, 0.20f * wv);
        dna.accent_rgb = eng_v3(0.56f * wv, 0.38f * wv, 0.22f * wv);
        dna.shoe_rgb   = eng_v3(0.42f * wv, 0.29f * wv, 0.18f * wv);
    }

    eng_vec4_t skin_raw = {dna.skin_rgb.x, dna.skin_rgb.y, dna.skin_rgb.z, 1.0f};
    eng_vec4_t skin_vc  = use_atlas ? (eng_vec4_t){1, 1, 1, 1} : skin_raw;
    eng_vec4_t top_vc   = use_atlas ? (eng_vec4_t){1, 1, 1, 1} : (eng_vec4_t){dna.top_rgb.x, dna.top_rgb.y, dna.top_rgb.z, 1.0f};
    eng_vec4_t bot_vc   = use_atlas ? (eng_vec4_t){1, 1, 1, 1} : (eng_vec4_t){dna.bottom_rgb.x, dna.bottom_rgb.y, dna.bottom_rgb.z, 1.0f};
    eng_vec4_t acc_vc   = {dna.accent_rgb.x, dna.accent_rgb.y, dna.accent_rgb.z, 1.0f};
    eng_vec4_t shoe_vc  = {dna.shoe_rgb.x, dna.shoe_rgb.y, dna.shoe_rgb.z, 1.0f};
    eng_vec4_t brass    = {0.90f, 0.74f, 0.28f, 1.0f};

    int det = (int)dna.detail;
    int max_sl = (det <= 2) ? 32 : (det == 3 ? 38 : (det == 4 ? 46 : 54));
    int sl = st->slices * (det <= 2 ? (det + 1) : 3 + (det - 2));
    if (det >= 3 && sl < max_sl - 8) sl = max_sl - 6;
    if (sl > max_sl) sl = max_sl;
    hbuild_ctx_t ctx = {
        .md = &out->mesh,
        .slices = sl,
        .detail = det,
        .subdiv = (det <= 2) ? (det + 1) : (3 + (det - 2)),
        .shade_mode = st->shade_mode,
        .use_atlas = use_atlas,
        .total_h = base_h + plinth_h
    };
    /* Cylindrical limbs/neck/garments look C2-smooth at calibrated slice counts -> AA ~16k..30k tri sweet spot! */
    hbuild_ctx_t limb_ctx = ctx;
    if (det >= 3) {
        int lsl = 20 + (det - 3) * 6;
        if (limb_ctx.slices > lsl) limb_ctx.slices = lsl;
        limb_ctx.subdiv = (det >= 5) ? 4 : 3;
    }
    bool hi_body = (det >= 3 && st->joint_mode == HJOINT_CONTINUOUS && st->shade_mode != HSHADE_FLAT);

    /* 4. Anatomical Pelvis/Glutes + Torso (Seamless Teardrop Bust, Clavicles, Navel & Spine on detail >= 3) */
    bool is_dress      = strcmp(dna.top, "dress") == 0 || strcmp(dna.top, "robe") == 0;
    bool is_coat       = strcmp(dna.top, "trenchcoat") == 0 || strcmp(dna.top, "jacket") == 0 || strcmp(dna.top, "hoodie") == 0;
    bool is_bare_top   = strcmp(dna.top, "none") == 0 || strcmp(dna.top, "bare") == 0;
    bool is_bikini_top = strcmp(dna.top, "bikini_top") == 0;
    bool is_skin_top   = is_bikini_top || is_bare_top;
    bool is_bikini_bot = strcmp(dna.bottom, "bikini_bottom") == 0;
    bool is_tank       = strcmp(dna.top, "tank_top") == 0 || strcmp(dna.top, "vest") == 0 || is_skin_top;
    float cloth_pad    = is_skin_top ? 0.0f
                       : ((strcmp(dna.top, "armor_cuirass") == 0 || strcmp(dna.top, "eva_suit") == 0) ? 0.022f
                       : (is_coat ? 0.016f : 0.008f));
    float belly_z = -(0.068f * fat + 0.045f * a_belly * c_amp) * s_sc;
    float bust_z  = -(0.018f * musc + (is_skin_top ? 0.006f : 0.022f) * fem) * s_sc;

    float pelv_rx = fmaxf(hip_rx + cloth_pad * 0.5f, hip_x + thigh_r * 0.96f);
    float pelv_rz = fmaxf(hip_rz + cloth_pad * 0.5f, thigh_r * 1.02f);

    eng_vec4_t pelv_col = is_bikini_bot ? skin_vc : (is_dress ? top_vc : bot_vc);
    float pv0 = use_atlas ? (is_bikini_bot ? 0.12f : (is_dress ? 0.44f : 0.68f)) : 0.96f;
    float pv1 = use_atlas ? (is_bikini_bot ? 0.12f : (is_dress ? 0.36f : 0.60f)) : 0.96f;
    float pv2 = use_atlas ? (is_bikini_bot ? 0.12f : (is_dress ? 0.28f : 0.54f)) : 0.96f;
    if (hi_body) {
        /* Sculpted pelvis with rounded posterior gluteus maximus hemispheres & intergluteal cleft */
        int n_pr = 8 + (det - 3) * 2;
        float pu0 = use_atlas ? (is_bikini_bot ? 0.10f : (is_dress ? 0.52f : 0.04f)) : 0.96f;
        float pu1 = use_atlas ? (is_bikini_bot ? 0.16f : (is_dress ? 0.96f : 0.46f)) : 0.96f;
        eng_vec3_t pgrid[16][65];
        for (int r = 0; r <= n_pr; r++) {
            float ft = (float)r / (float)n_pr;
            float py = eng_lerpf(y_hips - torso_h * 0.16f, y_hips + torso_h * 0.09f, ft);
            float arch = sinf(ft * ENG_HUMAN_PI);
            float rrx = eng_lerpf(pelv_rx * 0.90f, waist_rx + cloth_pad * 0.85f, ft * ft) + 0.016f * s_sc * arch;
            float rrz = eng_lerpf(pelv_rz * 0.88f, waist_rz + cloth_pad * 0.85f, ft * ft) + 0.016f * s_sc * arch;
            float cz = belly_z * 0.48f * ft;
            for (int i = 0; i <= sl; i++) {
                float a = ((float)i / (float)sl - 0.5f) * 2.0f * ENG_HUMAN_PI;
                float s = sinf(a), ca = cosf(a);
                float ba = ENG_HUMAN_PI - fabsf(a);
                float glute = (ca < 0.0f) ? (expf(-((ba - 0.38f) * (ba - 0.38f) * 14.0f)) * sinf(ft * ENG_HUMAN_PI)) : 0.0f;
                float cleft = (ca < -0.5f && is_bikini_bot) ? expf(-ba * ba * 65.0f) * sinf(ft * ENG_HUMAN_PI) : 0.0f;
                float gl_z = (0.022f + 0.018f * fem + 0.014f * musc) * s_sc * glute - 0.010f * s_sc * cleft;
                pgrid[r][i] = eng_v3(s * rrx, py, cz - ca * rrz + gl_z);
            }
        }
        uint32_t pbase = (uint32_t)out->mesh.vert_count;
        int pstr = sl + 1;
        for (int r = 0; r <= n_pr; r++) {
            int rp = r > 0 ? r - 1 : 0, rn = r < n_pr ? r + 1 : n_pr;
            float ft = (float)r / (float)n_pr;
            float v_uv = eng_lerpf(pv0, pv2, ft);
            for (int i = 0; i <= sl; i++) {
                int ip = i > 0 ? i - 1 : sl - 1, in_i = i < sl ? i + 1 : 1;
                eng_vec3_t n = eng_v3_norm(eng_v3_cross(eng_v3_sub(pgrid[rn][i], pgrid[rp][i]), eng_v3_sub(pgrid[r][in_i], pgrid[r][ip])));
                float u_uv = eng_lerpf(pu0, pu1, (float)i / (float)sl);
                hmesh_push_v(&out->mesh, pgrid[r][i], n, u_uv, v_uv, shade_col(&ctx, pelv_col, pgrid[r][i], n, 1.0f),
                             HB_HIPS, HB_SPINE, 1.0f - 0.3f * ft);
            }
        }
        for (int r = 0; r < n_pr; r++) {
            for (int i = 0; i < sl; i++) {
                uint32_t a = pbase + (uint32_t)(r * pstr + i), b = pbase + (uint32_t)((r + 1) * pstr + i);
                hmesh_push_tri(&out->mesh, a, b, a + 1u);
                hmesh_push_tri(&out->mesh, b, b + 1u, a + 1u);
            }
        }
        uint32_t p_cap = hmesh_push_v(&out->mesh, eng_v3(0, y_hips - torso_h * 0.16f, 0), eng_v3(0, -1, 0), pu0, pv0,
                                      shade_col(&ctx, pelv_col, eng_v3(0, y_hips, 0), eng_v3(0, -1, 0), 0.85f), HB_HIPS, HB_HIPS, 1.0f);
        for (int i = 0; i < sl; i++) hmesh_push_tri(&out->mesh, p_cap, pbase + (uint32_t)i, pbase + (uint32_t)(i + 1));
    } else {
        loft_ring_t pelvis[3] = {
            {eng_v3(0, y_hips - torso_h * 0.16f, 0),              pelv_rx * 0.92f, pelv_rz * 0.90f, HB_HIPS, HB_HIPS,  1.0f, pv0, pelv_col, 0.15f},
            {eng_v3(0, y_hips - torso_h * 0.02f, 0),              pelv_rx,         pelv_rz,         HB_HIPS, HB_HIPS,  1.0f, pv1, pelv_col, 0.18f},
            {eng_v3(0, y_hips + torso_h * 0.09f, belly_z * 0.5f), waist_rx + cloth_pad * 0.85f, waist_rz + cloth_pad * 0.85f, HB_HIPS, HB_SPINE, 0.7f, pv2, pelv_col, 0.18f}
        };
        append_lofted_tube(&ctx, pelvis, 3,
                           use_atlas ? (is_bikini_bot ? 0.10f : (is_dress ? 0.52f : 0.04f)) : 0.96f,
                           use_atlas ? (is_bikini_bot ? 0.16f : (is_dress ? 0.96f : 0.46f)) : 0.96f, true, false);
    }

    if (is_bikini_bot) {
        /* Sleek V-front high-cut bikini briefs hugging the hips & sculpted glutes + side-tie strings & gold beads */
        float bpad = (hi_body ? 0.024f : 0.015f) * s_sc;
        float bu0 = use_atlas ? 0.04f : 0.96f, bu1 = use_atlas ? 0.46f : 0.96f;
        int bsl = ctx.slices < 8 ? 8 : ctx.slices;
        uint32_t bbase = (uint32_t)out->mesh.vert_count;
        int bstr = bsl + 1;
        float by_lo = y_hips - torso_h * 0.17f;
        float by_hi = y_hips + torso_h * 0.035f;
        for (int r = 0; r <= 5; r++) {
            float ft = (float)r / 5.0f;
            float arch = 4.0f * ft * (1.0f - ft);
            float rrx = eng_lerpf(pelv_rx * 0.92f, eng_lerpf(pelv_rx, waist_rx, 0.30f), ft) + bpad + 0.014f * s_sc * arch;
            float rrz = eng_lerpf(pelv_rz * 0.92f, eng_lerpf(pelv_rz, waist_rz, 0.30f), ft) + bpad + 0.014f * s_sc * arch;
            float rcz = belly_z * (0.28f * ft);
            float bv = use_atlas ? eng_lerpf(0.76f, 0.56f, ft) : 0.96f;
            for (int i = 0; i <= bsl; i++) {
                float a = ((float)i / (float)bsl - 0.5f) * 2.0f * ENG_HUMAN_PI;
                float s = sinf(a), c = -cosf(a);
                float sq = 1.0f + 0.18f * 0.14f * fabsf(s * c);
                float side = fabsf(s);
                float front = fmaxf(-c, 0.0f);
                float y_bot_a = by_lo + side * side * torso_h * 0.14f;
                float y_top_a = by_hi - front * torso_h * 0.038f + side * torso_h * 0.022f;
                float py = eng_lerpf(y_bot_a, y_top_a, ft);
                float gl_off = 0.0f;
                if (hi_body && c > 0.0f) {
                    float ba = ENG_HUMAN_PI - fabsf(a);
                    float pft = eng_clampf((py - (y_hips - torso_h * 0.16f)) / (torso_h * 0.25f), 0.0f, 1.0f);
                    gl_off = (0.022f + 0.018f * fem + 0.014f * musc) * s_sc * expf(-((ba - 0.38f) * (ba - 0.38f) * 14.0f)) * sinf(pft * ENG_HUMAN_PI);
                }
                eng_vec3_t p = eng_v3(s * rrx * sq, py, rcz + c * rrz * sq + gl_off);
                eng_vec3_t n = eng_v3_norm(eng_v3(s, 0.0f, c));
                float u = eng_lerpf(bu0, bu1, (float)i / (float)bsl);
                hmesh_push_v(&out->mesh, p, n, u, bv, shade_col(&ctx, bot_vc, p, n, 1.0f), HB_HIPS, HB_SPINE, 1.0f - 0.2f * ft);
            }
        }
        for (int r = 0; r < 5; r++) {
            for (int i = 0; i < bsl; i++) {
                uint32_t a = bbase + (uint32_t)(r * bstr + i);
                uint32_t b = bbase + (uint32_t)((r + 1) * bstr + i);
                hmesh_push_tri(&out->mesh, a, b, a + 1u);
                hmesh_push_tri(&out->mesh, b, b + 1u, a + 1u);
            }
        }
        for (int s = -1; s <= 1; s += 2) {
            float sgn = (float)s;
            float hx = sgn * (pelv_rx + 0.022f * s_sc);
            float hy = by_hi + torso_h * 0.012f;
            append_skinned_ellipsoid(&ctx, eng_v3(hx, hy, 0.0f),
                                     eng_v3(0.012f * s_sc, 0.012f * s_sc, 0.016f * s_sc), 4, 6, acc_vc, HB_HIPS, 0.96f, 0.96f);
            eng_vec3_t tie[4] = {
                eng_v3(hx, hy, 0.0f),
                eng_v3(hx + sgn * 0.012f * s_sc, hy - 0.025f * s_sc, -0.014f * s_sc),
                eng_v3(hx + sgn * 0.018f * s_sc, hy - 0.060f * s_sc, -0.020f * s_sc),
                eng_v3(hx + sgn * 0.016f * s_sc, hy - 0.095f * s_sc, -0.016f * s_sc)
            };
            float tr[4] = { 0.0055f * s_sc, 0.0048f * s_sc, 0.0042f * s_sc, 0.0032f * s_sc };
            append_curved_tube(&ctx, tie, tr, tr, 4, 5, bot_vc, HB_HIPS, use_atlas ? 0.25f : 0.96f, use_atlas ? 0.65f : 0.96f);
        }
    }

    float neck_sc = is_chibi ? 0.56f : 1.0f;
    float col_rx  = fminf(head_r * 0.40f * neck_sc, sh_hw * 0.58f);
    float trap_rx = eng_lerpf(col_rx, sh_hw, 0.36f + 0.14f * musc) + cloth_pad * 0.4f;
    eng_vec4_t tor_col = is_skin_top ? skin_vc : top_vc;
    float tu0 = use_atlas ? (is_skin_top ? 0.10f : 0.52f) : 0.96f;
    float tu1 = use_atlas ? (is_skin_top ? 0.16f : 0.96f) : 0.96f;

    torso_anat_t ta = {
        .y_hips = y_hips, .torso_h = torso_h, .y_neck = y_neck, .slouch_z = slouch_z,
        .belly_z = belly_z, .bust_z = bust_z, .s_sc = s_sc,
        .pelv_rx = pelv_rx, .pelv_rz = pelv_rz, .waist_rx = waist_rx, .waist_rz = waist_rz,
        .chest_rx = chest_rx, .chest_rz = chest_rz, .sh_hw = sh_hw, .trap_rx = trap_rx, .col_rx = col_rx,
        .cloth_pad = cloth_pad, .fem = fem, .musc = musc, .fat = fat,
        .expose = is_skin_top ? 1.0f : (is_coat || strcmp(dna.top, "armor_cuirass") == 0 ? 0.25f : 0.55f),
        .is_bikini_top = is_skin_top
    };

    if (hi_body) {
        int n_tr = 22 + (det - 3) * 6; /* 22, 28, 34 vertical rings across torso */
        eng_vec3_t tgrid[48][65];
        for (int r = 0; r <= n_tr; r++) {
            float yt = 0.04f + 0.96f * ((float)r / (float)n_tr);
            for (int i = 0; i < sl; i++) {
                float a = ((float)i / (float)sl - 0.5f) * 2.0f * ENG_HUMAN_PI;
                tgrid[r][i] = eval_sculpted_torso_pt(&ta, yt, a);
            }
            tgrid[r][sl] = tgrid[r][0];
        }
        uint32_t tbase = (uint32_t)out->mesh.vert_count;
        int tstr = sl + 1;
        for (int r = 0; r <= n_tr; r++) {
            int rp = r > 0 ? r - 1 : 0, rn = r < n_tr ? r + 1 : n_tr;
            float ft = (float)r / (float)n_tr;
            float yt = 0.04f + 0.96f * ft;
            uint8_t b0 = (yt < 0.24f) ? HB_HIPS : (yt < 0.54f ? HB_SPINE : (yt < 0.92f ? HB_CHEST : HB_NECK));
            uint8_t b1 = (yt < 0.24f) ? HB_SPINE : (yt < 0.54f ? HB_CHEST : (yt < 0.92f ? HB_CHEST : HB_CHEST));
            float w0   = (yt < 0.24f) ? (1.0f - yt / 0.30f) : (yt < 0.54f ? (1.0f - (yt - 0.24f) / 0.38f) : 0.75f);
            float v_uv = use_atlas ? (is_skin_top ? eng_lerpf(0.42f, 0.14f, ft) : eng_lerpf(0.46f, 0.03f, ft)) : 0.96f;
            for (int i = 0; i <= sl; i++) {
                int ip = i > 0 ? i - 1 : sl - 1, in_i = i < sl ? i + 1 : 1;
                eng_vec3_t n = eng_v3_norm(eng_v3_cross(eng_v3_sub(tgrid[rn][i], tgrid[rp][i]), eng_v3_sub(tgrid[r][in_i], tgrid[r][ip])));
                float u_uv = use_atlas ? (is_skin_top ? (0.14f + 0.22f * ((float)i / (float)sl)) : eng_lerpf(tu0, tu1, (float)i / (float)sl)) : 0.96f;
                hmesh_push_v(&out->mesh, tgrid[r][i], n, u_uv, v_uv, shade_col(&ctx, tor_col, tgrid[r][i], n, 1.0f), b0, b1, w0);
            }
        }
        for (int r = 0; r < n_tr; r++) {
            for (int i = 0; i < sl; i++) {
                uint32_t a = tbase + (uint32_t)(r * tstr + i), b = tbase + (uint32_t)((r + 1) * tstr + i);
                hmesh_push_tri(&out->mesh, a, b, a + 1u);
                hmesh_push_tri(&out->mesh, b, b + 1u, a + 1u);
            }
        }
    } else {
        loft_ring_t torso[7] = {
            {eng_v3(0, y_hips + torso_h * 0.04f, belly_z * 0.45f),          eng_lerpf(pelv_rx, waist_rx, 0.65f) + cloth_pad * 0.6f, eng_lerpf(pelv_rz, waist_rz, 0.65f) + cloth_pad * 0.6f, HB_HIPS,  HB_SPINE, 0.7f, use_atlas ? (is_skin_top ? 0.12f : 0.46f) : 0.96f, tor_col, 0.16f},
            {eng_v3(0, y_hips + torso_h * 0.15f, belly_z * 0.65f),          waist_rx + cloth_pad,                                   waist_rz + cloth_pad,                                   HB_HIPS,  HB_SPINE, 0.5f, use_atlas ? (is_skin_top ? 0.12f : 0.40f) : 0.96f, tor_col, 0.16f},
            {eng_v3(0, y_hips + torso_h * 0.36f, belly_z),                  eng_lerpf(waist_rx, chest_rx, 0.36f) + cloth_pad,       eng_lerpf(waist_rz, chest_rz, 0.36f) + cloth_pad,       HB_SPINE, HB_CHEST, 0.6f, use_atlas ? (is_skin_top ? 0.12f : 0.30f) : 0.96f, tor_col, 0.18f},
            {eng_v3(0, y_hips + torso_h * 0.64f, slouch_z * 0.6f + bust_z), chest_rx + cloth_pad,                                   chest_rz + cloth_pad + (is_skin_top ? 0.002f : 0.032f) * fem * s_sc, HB_CHEST, HB_CHEST, 1.0f, use_atlas ? (is_skin_top ? 0.12f : 0.18f) : 0.96f, tor_col, 0.24f},
            {eng_v3(0, y_hips + torso_h * 0.86f, slouch_z * 0.9f),          sh_hw * 0.96f + cloth_pad,                              chest_rz * 0.80f + cloth_pad,                           HB_CHEST, HB_CHEST, 1.0f, use_atlas ? (is_skin_top ? 0.12f : 0.10f) : 0.96f, tor_col, 0.24f},
            {eng_v3(0, y_hips + torso_h * 0.94f, slouch_z),                 trap_rx,                                                chest_rz * 0.54f + cloth_pad * 0.4f,                    HB_CHEST, HB_NECK,  0.7f, use_atlas ? (is_skin_top ? 0.12f : 0.06f) : 0.96f, tor_col, 0.12f},
            {eng_v3(0, y_neck, slouch_z),                                   col_rx,                                                 col_rx * 0.95f,                                         HB_NECK,  HB_CHEST, 0.7f, use_atlas ? (is_skin_top ? 0.12f : 0.03f) : 0.96f, tor_col, 0.08f}
        };
        append_lofted_tube(&ctx, torso, 7, tu0, tu1, true, true);
    }

    /* Sculpted feminine bust & fitted halter bikini top */
    if (!is_mannequin && is_bikini_top) {
        float cu = use_atlas ? 0.74f : 0.96f;
        float cv = use_atlas ? 0.25f : 0.96f;
        if (hi_body) {
            /* Surface-conformal triangle halter bikini cups hugging the seamless teardrop breast surface! */
            int n_cu = 10, n_cv = 12;
            float nk_r = head_r * neck_sc * (0.38f - 0.05f * fem + 0.04f * musc + 0.06f * fat);
            hbuild_ctx_t sctx = limb_ctx;
            sctx.detail = 1;
            for (int s = -1; s <= 1; s += 2) {
                float sgn = (float)s;
                uint32_t cbase = (uint32_t)out->mesh.vert_count;
                int cstr = n_cu + 1;
                eng_vec3_t apex_p = eng_v3(0, 0, 0);
                for (int iv = 0; iv <= n_cv; iv++) {
                    float tv = (float)iv / (float)n_cv; /* 0 = underbust base, 1 = upper halter apex */
                    float yt = eng_lerpf(0.49f, 0.76f, tv);
                    float half_w = 0.34f * (1.0f - 0.86f * tv * tv);
                    float a_ctr  = sgn * eng_lerpf(0.43f, 0.35f, tv);
                    for (int iu = 0; iu <= n_cu; iu++) {
                        float tu = ((float)iu / (float)n_cu) * 2.0f - 1.0f;
                        float a = a_ctr + tu * half_w;
                        eng_vec3_t p0 = eval_sculpted_torso_pt(&ta, yt, a);
                        eng_vec3_t px1 = eval_sculpted_torso_pt(&ta, yt, a + 0.02f);
                        eng_vec3_t py1 = eval_sculpted_torso_pt(&ta, yt + 0.01f, a);
                        eng_vec3_t n = eng_v3_norm(eng_v3_cross(eng_v3_sub(py1, p0), eng_v3_sub(px1, p0)));
                        float lift = (0.0028f + 0.0022f * (1.0f - tu * tu) * sinf(tv * ENG_HUMAN_PI)) * s_sc;
                        eng_vec3_t pc = eng_v3_add(p0, eng_v3_scale(n, lift));
                        if (iv == n_cv && iu == n_cu / 2) apex_p = pc;
                        hmesh_push_v(&out->mesh, pc, n, use_atlas ? (0.58f + 0.30f * ((float)iu / (float)n_cu)) : cu, cv,
                                     shade_col(&ctx, top_vc, pc, n, 1.0f), HB_CHEST, HB_CHEST, 1.0f);
                    }
                }
                for (int iv = 0; iv < n_cv; iv++) {
                    for (int iu = 0; iu < n_cu; iu++) {
                        uint32_t a = cbase + (uint32_t)(iv * cstr + iu), b = cbase + (uint32_t)((iv + 1) * cstr + iu);
                        hmesh_push_tri(&out->mesh, a, b, a + 1u);
                        hmesh_push_tri(&out->mesh, b, b + 1u, a + 1u);
                    }
                }
                /* Conformal halter strap curving over collarbone and wrapping outside the lateral neck to the nape! */
                eng_vec3_t p_m1 = eval_sculpted_torso_pt(&ta, 0.85f, sgn * 0.34f);
                eng_vec3_t p_m2 = eval_sculpted_torso_pt(&ta, 0.94f, sgn * 0.48f);
                eng_vec3_t stp[6] = {
                    apex_p,
                    eng_v3(p_m1.x, p_m1.y, p_m1.z - 0.004f * s_sc),
                    eng_v3(p_m2.x, p_m2.y + 0.003f * s_sc, p_m2.z - 0.004f * s_sc),
                    eng_v3(sgn * (nk_r + 0.006f * s_sc), y_neck + neck_h * 0.10f, slouch_z - nk_r * 0.22f),
                    eng_v3(sgn * (nk_r * 0.80f),         y_neck + neck_h * 0.14f, slouch_z + nk_r * 0.78f),
                    eng_v3(0.0f,                         y_neck + neck_h * 0.15f, slouch_z + nk_r * 1.05f)
                };
                float sry[6] = { 0.009f * s_sc, 0.0075f * s_sc, 0.007f * s_sc, 0.0065f * s_sc, 0.006f * s_sc, 0.0055f * s_sc };
                float srz[6] = { 0.0045f * s_sc, 0.004f * s_sc, 0.004f * s_sc, 0.004f * s_sc, 0.004f * s_sc, 0.004f * s_sc };
                append_curved_tube(&sctx, stp, sry, srz, 6, 5, top_vc, HB_CHEST, cu, cv);
            }
            /* Conformal underbust band + gold center clasp */
            uint32_t ubase = (uint32_t)out->mesh.vert_count;
            for (int r = 0; r <= 1; r++) {
                float yt = (r == 0) ? 0.475f : 0.502f;
                for (int i = 0; i <= sl; i++) {
                    float a = ((float)i / (float)sl - 0.5f) * 2.0f * ENG_HUMAN_PI;
                    eng_vec3_t p = eval_sculpted_torso_pt(&ta, yt, a);
                    eng_vec3_t n = eng_v3_norm(eng_v3(sinf(a), 0.0f, -cosf(a)));
                    p = eng_v3_add(p, eng_v3_scale(n, 0.0032f * s_sc));
                    hmesh_push_v(&out->mesh, p, n, use_atlas ? eng_lerpf(0.54f, 0.94f, (float)i / (float)sl) : cu, cv,
                                 shade_col(&ctx, top_vc, p, n, 1.0f), HB_CHEST, HB_CHEST, 1.0f);
                }
            }
            for (int i = 0; i < sl; i++) {
                uint32_t a = ubase + (uint32_t)i, b = ubase + (uint32_t)(sl + 1 + i);
                hmesh_push_tri(&out->mesh, a, b, a + 1u);
                hmesh_push_tri(&out->mesh, b, b + 1u, a + 1u);
            }
            eng_vec3_t cl_p = eval_sculpted_torso_pt(&ta, 0.515f, 0.0f);
            append_skinned_ellipsoid(&ctx, eng_v3(0.0f, cl_p.y, cl_p.z - 0.007f * s_sc),
                                     eng_v3(0.015f * s_sc, 0.013f * s_sc, 0.009f * s_sc), 5, 8, acc_vc, HB_CHEST, 0.96f, 0.96f);
        } else {
            float bust_y   = y_hips + torso_h * 0.60f;
            float bust_sep = chest_rx * 0.39f;
            float bust_r   = (0.044f + 0.032f * fem + 0.014f * fat) * s_sc;
            float bust_z0  = slouch_z * 0.58f + bust_z - chest_rz * 0.66f;
            float su = use_atlas ? 0.12f : 0.96f;
            float sv = use_atlas ? 0.12f : 0.96f;

            float band_y0 = bust_y - bust_r * 0.96f;
            float band_y1 = bust_y - bust_r * 0.56f;
            float band_z  = eng_lerpf(belly_z, slouch_z * 0.6f + bust_z, 0.52f);
            float band_rx = eng_lerpf(waist_rx, chest_rx, 0.72f) + 0.014f * s_sc;
            float band_rz = eng_lerpf(waist_rz, chest_rz, 0.72f) + 0.016f * s_sc;
            loft_ring_t band[2] = {
                {eng_v3(0, band_y0, band_z), band_rx, band_rz, HB_CHEST, HB_SPINE, 0.7f, cv, top_vc, 0.20f},
                {eng_v3(0, band_y1, band_z), band_rx + 0.006f * s_sc, band_rz + 0.006f * s_sc, HB_CHEST, HB_CHEST, 1.0f, cv, top_vc, 0.20f}
            };
            append_lofted_tube(&ctx, band, 2, use_atlas ? 0.54f : 0.96f, use_atlas ? 0.94f : 0.96f, false, false);

            for (int s = -1; s <= 1; s += 2) {
                float sgn = (float)s;
                float bx = sgn * bust_sep;
                append_skinned_ellipsoid(&ctx, eng_v3(bx, bust_y + bust_r * 0.08f, bust_z0 + bust_r * 0.08f),
                                         eng_v3(bust_r * 1.02f, bust_r * 0.92f, bust_r * 0.92f), 6, 10, skin_vc, HB_CHEST, su, sv);
                loft_ring_t cup[4] = {
                    {eng_v3(bx * 0.96f, bust_y - bust_r * 0.74f, bust_z0 - bust_r * 0.24f), bust_r * 0.90f, bust_r * 0.72f, HB_CHEST, HB_CHEST, 1.0f, cv, top_vc, 0.08f},
                    {eng_v3(bx,         bust_y - bust_r * 0.06f, bust_z0 - bust_r * 0.30f), bust_r * 1.06f, bust_r * 0.88f, HB_CHEST, HB_CHEST, 1.0f, cv, top_vc, 0.08f},
                    {eng_v3(bx * 0.95f, bust_y + bust_r * 0.50f, bust_z0 - bust_r * 0.24f), bust_r * 0.76f, bust_r * 0.64f, HB_CHEST, HB_CHEST, 1.0f, cv, top_vc, 0.08f},
                    {eng_v3(bx * 0.88f, bust_y + bust_r * 0.92f, bust_z0 - bust_r * 0.20f), bust_r * 0.20f, bust_r * 0.18f, HB_CHEST, HB_CHEST, 1.0f, cv, top_vc, 0.05f}
                };
                append_lofted_tube(&ctx, cup, 4, cu, cu, true, true);

                eng_vec3_t stp[5] = {
                    eng_v3(bx * 0.88f, bust_y + bust_r * 0.82f, bust_z0 - bust_r * 0.34f),
                    eng_v3(bx * 0.80f, y_hips + torso_h * 0.78f, slouch_z + bust_z - chest_rz * 0.98f),
                    eng_v3(bx * 0.64f, y_hips + torso_h * 0.89f, slouch_z - chest_rz * 0.86f),
                    eng_v3(sgn * head_r * 0.40f, y_neck + neck_h * 0.06f, slouch_z - head_r * 0.34f),
                    eng_v3(sgn * head_r * 0.38f, y_neck + neck_h * 0.16f, slouch_z + head_r * 0.22f)
                };
                float st_ry[5] = { 0.011f * s_sc, 0.0085f * s_sc, 0.0080f * s_sc, 0.0075f * s_sc, 0.0070f * s_sc };
                float st_rz[5] = { 0.006f * s_sc, 0.0055f * s_sc, 0.0055f * s_sc, 0.0055f * s_sc, 0.0050f * s_sc };
                append_curved_tube(&ctx, stp, st_ry, st_rz, 5, 6, top_vc, HB_CHEST, cu, cv);
            }
            eng_vec3_t brg[3] = {
                eng_v3(-bust_sep * 0.62f, bust_y - bust_r * 0.22f, bust_z0 - bust_r * 0.78f),
                eng_v3(0.0f,              bust_y - bust_r * 0.24f, bust_z0 - bust_r * 0.86f),
                eng_v3( bust_sep * 0.62f, bust_y - bust_r * 0.22f, bust_z0 - bust_r * 0.78f)
            };
            float bry[3] = { 0.013f * s_sc, 0.011f * s_sc, 0.013f * s_sc };
            float brz[3] = { 0.008f * s_sc, 0.008f * s_sc, 0.008f * s_sc };
            append_curved_tube(&ctx, brg, bry, brz, 3, 5, top_vc, HB_CHEST, cu, cv);
            append_skinned_ellipsoid(&ctx, eng_v3(0.0f, bust_y - bust_r * 0.24f, bust_z0 - bust_r * 0.90f),
                                     eng_v3(0.017f * s_sc, 0.015f * s_sc, 0.011f * s_sc), 5, 8, acc_vc, HB_CHEST, 0.96f, 0.96f);
        }
    }

    /* Conformant lofted belt band around waist/belly (omitted on swimwear & bare-chested builds) */
    if (!is_skin_top && !is_bikini_bot) {
        loft_ring_t belt_r[2] = {
            {eng_v3(0, y_hips + torso_h * 0.05f, belly_z * 0.55f), waist_rx + cloth_pad + 0.011f * s_sc, waist_rz + cloth_pad + 0.011f * s_sc, HB_HIPS, HB_SPINE, 0.7f, 0.96f, acc_vc, 0.18f},
            {eng_v3(0, y_hips + torso_h * 0.14f, belly_z * 0.65f), waist_rx + cloth_pad + 0.011f * s_sc, waist_rz + cloth_pad + 0.011f * s_sc, HB_HIPS, HB_SPINE, 0.5f, 0.96f, acc_vc, 0.18f}
        };
        append_lofted_tube(&limb_ctx, belt_r, 2, 0.96f, 0.96f, false, false);
    }

    bool has_skirt = is_dress || strcmp(dna.bottom, "skirt_short") == 0 || strcmp(dna.bottom, "skirt_long") == 0;
    bool top_skirt = is_dress || strcmp(dna.top, "trenchcoat") == 0;
    if (has_skirt || top_skirt) {
        float sk_bot_y = (strcmp(dna.bottom, "skirt_long") == 0 || strcmp(dna.top, "robe") == 0)
                             ? (plinth_h + leg_h * 0.14f)
                             : (plinth_h + leg_h * 0.52f);
        float sk_top_y = y_hips + torso_h * 0.06f;
        eng_vec4_t sk_col = top_skirt ? top_vc : bot_vc;
        float sk_u0 = use_atlas ? (top_skirt ? 0.52f : 0.04f) : 0.96f;
        float sk_u1 = use_atlas ? (top_skirt ? 0.96f : 0.46f) : 0.96f;
        float sk_v0 = use_atlas ? (top_skirt ? 0.46f : 0.92f) : 0.96f;
        float sk_vm = use_atlas ? (top_skirt ? 0.30f : 0.74f) : 0.96f;
        float sk_v1 = use_atlas ? (top_skirt ? 0.14f : 0.56f) : 0.96f;
        loft_ring_t sk_r[3] = {
            {eng_v3(0, sk_bot_y, 0),                             hip_rx + 0.105f * s_sc,    hip_rz + 0.095f * s_sc,    HB_HIPS, HB_HIPS, 1.0f, sk_v0, sk_col, 0.10f},
            {eng_v3(0, eng_lerpf(sk_bot_y, sk_top_y, 0.55f), 0), hip_rx + 0.052f * s_sc,    hip_rz + 0.048f * s_sc,    HB_HIPS, HB_HIPS, 1.0f, sk_vm, sk_col, 0.12f},
            {eng_v3(0, sk_top_y, 0),                             hip_rx + cloth_pad * 0.9f, hip_rz + cloth_pad * 0.9f, HB_HIPS, HB_HIPS, 1.0f, sk_v1, sk_col, 0.15f}
        };
        append_lofted_tube(&limb_ctx, sk_r, 3, sk_u0, sk_u1, false, false);
    }
    if (strcmp(dna.accessory, "cape") == 0) {
        loft_ring_t cp[3] = {
            {eng_v3(0, plinth_h + leg_h * 0.32f, chest_rz + 0.12f * s_sc), sh_hw * 1.18f, 0.028f * s_sc, HB_CHEST, HB_HIPS,  0.5f, 0.96f, acc_vc, 0.2f},
            {eng_v3(0, y_hips + torso_h * 0.25f, chest_rz + 0.07f * s_sc), sh_hw * 1.02f, 0.026f * s_sc, HB_CHEST, HB_CHEST, 1.0f, 0.96f, acc_vc, 0.2f},
            {eng_v3(0, y_hips + torso_h * 0.86f, chest_rz * 0.88f),        sh_hw * 0.88f, 0.024f * s_sc, HB_CHEST, HB_CHEST, 1.0f, 0.96f, acc_vc, 0.2f}
        };
        append_lofted_tube(&limb_ctx, cp, 3, 0.96f, 0.96f, true, true);
    } else if (strcmp(dna.accessory, "scarf") == 0) {
        float sc_r = head_r * (is_chibi ? 0.44f : 0.62f);
        loft_ring_t sc[3] = {
            {eng_v3(0, y_neck - 0.025f * s_sc, slouch_z),                  sc_r * 1.08f, sc_r * 1.02f, HB_NECK, HB_CHEST, 0.6f, 0.96f, acc_vc, 0.05f},
            {eng_v3(0, y_neck + 0.020f * s_sc, slouch_z - 0.008f * s_sc),  sc_r * 1.02f, sc_r * 0.98f, HB_NECK, HB_NECK,  1.0f, 0.96f, acc_vc, 0.05f},
            {eng_v3(0, y_neck + 0.055f * s_sc, slouch_z),                  sc_r * 0.90f, sc_r * 0.88f, HB_NECK, HB_HEAD,  0.7f, 0.96f, acc_vc, 0.05f}
        };
        append_lofted_tube(&limb_ctx, sc, 3, 0.96f, 0.96f, true, true);
    } else if (strcmp(dna.accessory, "backpack") == 0) {
        append_skinned_prim_box(&ctx, eng_v3(0, y_spine + torso_h * 0.14f, chest_rz + 0.10f * s_sc),
                                eng_v3(chest_rx * 1.28f, torso_h * 0.54f, 0.15f * s_sc), acc_vc, HB_CHEST, 0.96f, 0.96f);
    }

    /* 5. Graceful Anatomical Neck (with Sternocleidomastoid V-cords on detail >= 3) + Head + Hair */
    float nk_lo = head_r * neck_sc * (0.38f - 0.05f * fem + 0.04f * musc + 0.06f * fat);
    float nk_hi = head_r * neck_sc * (0.32f - 0.04f * fem + 0.03f * musc + 0.05f * fat);
    loft_ring_t neck_r[3] = {
        {eng_v3(0, y_neck - 0.025f * s_sc, slouch_z),                                        nk_lo,                     nk_lo * 0.95f,                     HB_NECK, HB_CHEST, 0.6f, use_atlas ? 0.12f : 0.96f, skin_vc, 0.0f},
        {eng_v3(0, eng_lerpf(y_neck, y_head - head_r * 0.22f, 0.5f), slouch_z + head_r * 0.03f), eng_lerpf(nk_lo, nk_hi, 0.58f), eng_lerpf(nk_lo, nk_hi, 0.58f) * 0.95f, HB_NECK, HB_NECK, 1.0f, use_atlas ? 0.12f : 0.96f, skin_vc, 0.0f},
        {eng_v3(0, y_head - head_r * 0.22f, slouch_z + head_r * 0.08f),                      nk_hi,                     nk_hi * 0.96f,                     HB_NECK, HB_HEAD,  0.5f, use_atlas ? 0.12f : 0.96f, skin_vc, 0.0f}
    };
    append_lofted_tube(&limb_ctx, neck_r, hi_body ? 3 : 2, use_atlas ? 0.10f : 0.96f, use_atlas ? 0.16f : 0.96f, false, false);
    if (st->joint_mode == HJOINT_BALL) {
        append_skinned_prim_sphere(&ctx, eng_v3(0, y_neck + neck_h * 0.45f, slouch_z), nk_lo * 0.98f, 6, 8, brass, HB_NECK, 0.96f, 0.96f);
    }

    eng_vec3_t head_ctr = eng_v3(0.0f, y_head, slouch_z);
    head_surf_t hs;
    append_sculpted_head(&ctx, &dna, head_ctr, head_r, c_amp, skin_vc, &hs);
    append_hair_beard_hat(&limb_ctx, &dna, &hs);

    /* 6. Left & Right Arms (Deltoid/Biceps/Triceps/Forearm Twist + 5-Finger Articulated Hands on detail >= 3) */
    bool long_sleeve = is_coat || strcmp(dna.top, "armor_cuirass") == 0 || strcmp(dna.top, "eva_suit") == 0 || strcmp(dna.top, "robe") == 0;
    for (int s = 0; s < 2; s++) {
        float dir = (s == 0) ? -1.0f : 1.0f;
        uint8_t b_sh = (s == 0) ? HB_SHOULDER_L : HB_SHOULDER_R;
        uint8_t b_ua = (s == 0) ? HB_ARM_L      : HB_ARM_R;
        uint8_t b_fa = (s == 0) ? HB_FOREARM_L  : HB_FOREARM_R;
        uint8_t b_tw = (det >= 3) ? ((s == 0) ? HB_TWIST_FA_L : HB_TWIST_FA_R) : b_fa;
        uint8_t b_ha = (s == 0) ? HB_HAND_L     : HB_HAND_R;

        float ax_sh = dir * ax_sh_mag;
        float ax_el = ax_sh + dir * arm_splay_el;
        float ax_wr = ax_el + dir * arm_splay_wr;
        float y_sh = y_chest + y_sh_off;
        float y_el = y_sh - arm_len * 0.48f;
        float y_wr = y_el - arm_len * 0.48f;
        float z_sh = slouch_z;
        float z_el = slouch_z + 0.018f * s_sc;
        float z_wr = slouch_z - 0.026f * s_sc;

        eng_vec4_t sleeve_c = is_tank ? skin_vc : top_vc;
        float sl_u0 = use_atlas ? (is_tank ? 0.10f : 0.54f) : 0.96f;
        float sl_u1 = use_atlas ? (is_tank ? 0.16f : 0.94f) : 0.96f;
        float sl_v  = use_atlas ? (is_tank ? 0.12f : 0.25f) : 0.96f;
        eng_vec4_t fore_c = long_sleeve ? top_vc : skin_vc;
        float fo_u0 = (long_sleeve && use_atlas) ? 0.54f : (use_atlas ? 0.10f : 0.96f);
        float fo_u1 = (long_sleeve && use_atlas) ? 0.94f : (use_atlas ? 0.16f : 0.96f);
        float fo_v  = (long_sleeve && use_atlas) ? 0.25f : (use_atlas ? 0.12f : 0.96f);
        float delt_r = arm_r * (1.06f + 0.16f * musc);
        float bic_r  = arm_r * (0.98f + (hi_body ? 0.14f * musc : 0.0f));
        float brac_r = arm_r * (0.86f + (hi_body ? 0.08f * musc : 0.0f));

        if (st->joint_mode == HJOINT_CONTINUOUS) {
            if (!is_tank && !long_sleeve) {
                float ax_sl = eng_lerpf(ax_sh, ax_el, 0.58f);
                float y_sl  = eng_lerpf(y_sh, y_el, 0.58f);
                float z_sl  = eng_lerpf(z_sh, z_el, 0.58f);
                loft_ring_t up_arm[4] = {
                    {eng_v3(ax_sl, y_sl, z_sl),                                       arm_r * 1.02f,  arm_r * 1.00f,  b_ua, b_ua, 1.0f, sl_v, sleeve_c, 0.10f},
                    {eng_v3(eng_lerpf(ax_sh, ax_el, 0.25f), eng_lerpf(y_sh, y_el, 0.25f), z_sh), delt_r, delt_r * 0.96f, b_ua, b_ua, 1.0f, sl_v, sleeve_c, 0.12f},
                    {eng_v3(ax_sh, y_sh + arm_r * 0.12f, z_sh),                       delt_r * 1.02f, delt_r * 0.96f, b_sh, b_ua, 0.5f, sl_v, sleeve_c, 0.10f},
                    {eng_v3(ax_sh - dir * arm_r * 0.62f, y_sh + arm_r * 0.52f, z_sh), arm_r * 0.48f,  arm_r * 0.48f,  b_sh, HB_CHEST, 0.6f, sl_v, sleeve_c, 0.05f}
                };
                append_lofted_tube(&limb_ctx, up_arm, 4, sl_u0, sl_u1, true, true);
                loft_ring_t lo_arm[4] = {
                    {eng_v3(ax_wr, y_wr, z_wr),                                       arm_r * 0.62f, arm_r * 0.72f, b_tw, b_ha, 0.75f, fo_v, fore_c, 0.12f},
                    {eng_v3(eng_lerpf(ax_el, ax_wr, 0.35f), eng_lerpf(y_el, y_wr, 0.35f), eng_lerpf(z_el, z_wr, 0.35f)), brac_r, brac_r * 0.94f, b_fa, b_tw, 0.65f, fo_v, fore_c, 0.08f},
                    {eng_v3(ax_el, y_el, z_el),                                       arm_r * 0.84f, arm_r * 0.86f, b_ua, b_fa, 0.5f,  fo_v, fore_c, 0.08f},
                    {eng_v3(ax_sl, y_sl + 0.02f * s_sc, z_sl),                        bic_r * 0.94f, bic_r * 0.92f, b_ua, b_ua, 1.0f,  fo_v, fore_c, 0.08f}
                };
                append_lofted_tube(&limb_ctx, lo_arm, hi_body ? 4 : 3, fo_u0, fo_u1, true, true);
            } else {
                loft_ring_t ar[6] = {
                    {eng_v3(ax_wr, y_wr, z_wr),                                       arm_r * 0.64f,  arm_r * 0.72f,  b_tw, b_ha, 0.75f, sl_v, sleeve_c, 0.12f},
                    {eng_v3(eng_lerpf(ax_el, ax_wr, 0.35f), eng_lerpf(y_el, y_wr, 0.35f), eng_lerpf(z_el, z_wr, 0.35f)), brac_r, brac_r * 0.94f, b_fa, b_tw, 0.65f, sl_v, sleeve_c, 0.10f},
                    {eng_v3(ax_el, y_el, z_el),                                       arm_r * 0.84f,  arm_r * 0.88f,  b_ua, b_fa, 0.5f,  sl_v, sleeve_c, 0.10f},
                    {eng_v3(eng_lerpf(ax_sh, ax_el, 0.52f), eng_lerpf(y_sh, y_el, 0.52f), eng_lerpf(z_sh, z_el, 0.45f) - 0.005f * musc * s_sc), bic_r, bic_r * 1.02f, b_ua, b_ua, 1.0f, sl_v, sleeve_c, 0.12f},
                    {eng_v3(ax_sh, y_sh + arm_r * 0.10f, z_sh),                       delt_r * 1.02f, delt_r * 0.96f, b_sh, b_ua, 0.5f,  sl_v, sleeve_c, 0.10f},
                    {eng_v3(ax_sh - dir * arm_r * 0.68f, y_sh + arm_r * 0.46f, z_sh), arm_r * 0.46f,  arm_r * 0.46f,  b_sh, HB_CHEST, 0.6f, sl_v, sleeve_c, 0.05f}
                };
                append_lofted_tube(&limb_ctx, ar, 6, sl_u0, sl_u1, true, true);
            }
        } else {
            float gap = (st->joint_mode == HJOINT_BALL) ? arm_r * 0.48f : 0.0f;
            loft_ring_t ua[2] = {
                {eng_v3(ax_el, y_el + gap, z_el), arm_r * 0.86f, arm_r * 0.86f, b_ua, b_ua, 1.0f, sl_v, sleeve_c, 0.1f},
                {eng_v3(ax_sh, y_sh - gap, z_sh), arm_r * 1.04f, arm_r * 1.00f, b_ua, b_ua, 1.0f, sl_v, sleeve_c, 0.12f}
            };
            loft_ring_t fa[2] = {
                {eng_v3(ax_wr, y_wr + gap, z_wr), arm_r * 0.70f, arm_r * 0.68f, b_fa, b_fa, 1.0f, fo_v, fore_c, 0.1f},
                {eng_v3(ax_el, y_el - gap, z_el), arm_r * 0.84f, arm_r * 0.82f, b_fa, b_fa, 0.1f, fo_v, fore_c, 0.1f}
            };
            fa[1].w0 = 1.0f;
            append_lofted_tube(&limb_ctx, ua, 2, sl_u0, sl_u1, true, true);
            append_lofted_tube(&limb_ctx, fa, 2, fo_u0, fo_u1, true, true);
            if (st->joint_mode == HJOINT_BALL) {
                append_skinned_prim_sphere(&ctx, eng_v3(ax_sh, y_sh, z_sh), arm_r * 0.96f, 6, 8, brass, b_sh, 0.96f, 0.96f);
                append_skinned_prim_sphere(&ctx, eng_v3(ax_el, y_el, z_el), arm_r * 0.86f, 6, 8, brass, b_fa, 0.96f, 0.96f);
            }
        }

        bool gloved = strcmp(dna.top, "armor_cuirass") == 0 || strcmp(dna.top, "eva_suit") == 0;
        eng_vec4_t hand_c = gloved ? acc_vc : skin_raw;
        if (det >= 3 && !is_mannequin) {
            append_articulated_hand(&limb_ctx, s, dir, eng_v3(ax_wr, y_wr, z_wr), arm_r, s_sc, fem, st->hand_mult, a_hand, hand_c, gloved, 0.14f, 0.14f);
        } else {
            float hnd_s = arm_r * 1.08f * st->hand_mult * a_hand;
            loft_ring_t hd_r[3] = {
                {eng_v3(ax_wr, y_wr - hnd_s * 1.48f, z_wr - hnd_s * 0.10f), hnd_s * 0.38f, hnd_s * 0.44f, b_ha, b_ha, 1.0f, 0.96f, hand_c, 0.1f},
                {eng_v3(ax_wr, y_wr - hnd_s * 0.72f, z_wr - hnd_s * 0.06f), hnd_s * 0.56f, hnd_s * 0.68f, b_ha, b_ha, 1.0f, 0.96f, hand_c, 0.15f},
                {eng_v3(ax_wr, y_wr + hnd_s * 0.06f, z_wr),                 hnd_s * 0.46f, hnd_s * 0.50f, b_ha, b_fa, 0.7f, 0.96f, hand_c, 0.1f}
            };
            append_lofted_tube(&limb_ctx, hd_r, 3, 0.96f, 0.96f, true, true);
        }
    }

    /* 7. Left & Right Legs (Quadriceps/Patella/Twin Gastrocnemius + Sculpted 5-Toe Barefoot/Sandal Feet on detail >= 4) */
    bool shorts = strcmp(dna.bottom, "shorts") == 0 || strcmp(dna.bottom, "skirt_short") == 0;
    for (int s = 0; s < 2; s++) {
        float dir = (s == 0) ? -1.0f : 1.0f;
        float lx = dir * hip_x;
        uint8_t b_hp = (s == 0) ? HB_HIP_L   : HB_HIP_R;
        uint8_t b_tw = (det >= 3) ? ((s == 0) ? HB_TWIST_TH_L : HB_TWIST_TH_R) : b_hp;
        uint8_t b_kn = (s == 0) ? HB_KNEE_L  : HB_KNEE_R;
        uint8_t b_ak = (s == 0) ? HB_ANKLE_L : HB_ANKLE_R;
        uint8_t b_to = (det >= 3) ? ((s == 0) ? HB_TOE_L      : HB_TOE_R)      : b_ak;

        float y_kn = y_hips - leg_seg;
        float y_ak = plinth_h + 0.08f * s_sc;
        float bu0 = use_atlas ? (is_bikini_bot ? 0.10f : 0.04f) : 0.96f;
        float bu1 = use_atlas ? (is_bikini_bot ? 0.16f : 0.46f) : 0.96f;
        eng_vec4_t thigh_c = is_bikini_bot ? skin_vc : bot_vc;
        float tv_hi = use_atlas ? (is_bikini_bot ? 0.12f : 0.56f) : 0.96f;
        float tv_lo = use_atlas ? (is_bikini_bot ? 0.12f : 0.70f) : 0.96f;
        eng_vec4_t calf_c = (shorts || is_bikini_bot) ? skin_vc : bot_vc;
        float cu0 = ((shorts || is_bikini_bot) && use_atlas) ? 0.10f : bu0;
        float cu1 = ((shorts || is_bikini_bot) && use_atlas) ? 0.16f : bu1;
        float cv  = ((shorts || is_bikini_bot) && use_atlas) ? 0.12f : (use_atlas ? 0.78f : 0.96f);

        if (st->joint_mode == HJOINT_CONTINUOUS) {
            float top_tr = thigh_r * 0.98f;
            float gast_r = calf_r * (1.10f + (hi_body ? 0.08f * musc : 0.0f));
            if (shorts && !is_bikini_bot) {
                loft_ring_t th[2] = {
                    {eng_v3(lx, y_kn + leg_seg * 0.25f, 0), eng_lerpf(calf_r, thigh_r, 0.68f), eng_lerpf(calf_r, thigh_r, 0.68f), b_tw, b_hp, 0.7f, tv_lo, bot_vc, 0.12f},
                    {eng_v3(lx * 0.94f, y_hips - torso_h * 0.02f, 0), top_tr, top_tr, b_hp, HB_HIPS, 0.75f, tv_hi, bot_vc, 0.12f}
                };
                loft_ring_t cf[4] = {
                    {eng_v3(lx, y_ak, 0),                                       calf_r * 0.74f, calf_r * 0.80f, b_kn, b_ak, 0.75f, cv, calf_c, 0.08f},
                    {eng_v3(lx - dir * 0.004f * s_sc, eng_lerpf(y_ak, y_kn, 0.60f), 0.014f * s_sc), gast_r, gast_r * 1.04f, b_kn, b_kn, 1.0f, cv, calf_c, 0.12f},
                    {eng_v3(lx, y_kn, -0.006f * s_sc),                          calf_r * 0.96f, calf_r * 0.98f, b_tw, b_kn, 0.5f, cv, calf_c, 0.14f},
                    {eng_v3(lx, y_kn + leg_seg * 0.28f, -0.004f * s_sc),        eng_lerpf(calf_r, thigh_r, 0.54f), eng_lerpf(calf_r, thigh_r, 0.56f), b_tw, b_kn, 0.7f, cv, calf_c, 0.10f}
                };
                append_lofted_tube(&limb_ctx, th, 2, bu0, bu1, true, true);
                append_lofted_tube(&limb_ctx, cf, 4, cu0, cu1, true, true);
            } else {
                loft_ring_t lg[6] = {
                    {eng_v3(lx, y_ak, 0),                                       calf_r * 0.74f, calf_r * 0.80f, b_kn, b_ak, 0.75f, cv, calf_c, 0.10f},
                    {eng_v3(lx - dir * 0.004f * s_sc, eng_lerpf(y_ak, y_kn, 0.60f), 0.015f * s_sc), gast_r, gast_r * 1.04f, b_kn, b_kn, 1.0f, cv, calf_c, 0.14f},
                    {eng_v3(lx, y_kn, -0.007f * s_sc),                          eng_lerpf(calf_r, thigh_r, 0.42f), eng_lerpf(calf_r, thigh_r, 0.46f), b_tw, b_kn, 0.5f, tv_lo, thigh_c, 0.16f},
                    {eng_v3(lx, eng_lerpf(y_kn, y_hips, 0.42f), -0.008f * musc * s_sc), eng_lerpf(calf_r, thigh_r, 0.78f), eng_lerpf(calf_r, thigh_r, 0.82f), b_tw, b_hp, 0.7f, tv_lo, thigh_c, 0.14f},
                    {eng_v3(lx * 0.96f, eng_lerpf(y_kn, y_hips, 0.78f), 0.004f * s_sc), top_tr * 0.99f, top_tr * 1.02f, b_hp, b_hp, 1.0f, tv_hi, thigh_c, 0.12f},
                    {eng_v3(lx * 0.94f, y_hips - torso_h * 0.02f, 0),           top_tr, top_tr, b_hp, HB_HIPS, 0.75f, tv_hi, thigh_c, 0.12f}
                };
                append_lofted_tube(&limb_ctx, lg, 6, bu0, bu1, true, true);
            }
        } else {
            float gap = (st->joint_mode == HJOINT_BALL) ? calf_r * 0.52f : 0.0f;
            loft_ring_t th[2] = {
                {eng_v3(lx, y_kn + gap, 0), thigh_r * 0.82f, thigh_r * 0.82f, b_hp, b_hp, 1.0f, tv_lo, thigh_c, 0.1f},
                {eng_v3(lx, y_hips - gap, 0), thigh_r * 1.06f, thigh_r * 1.06f, b_hp, b_hp, 1.0f, tv_hi, thigh_c, 0.15f}
            };
            loft_ring_t cf[2] = {
                {eng_v3(lx, y_ak + gap, 0), calf_r * 0.80f, calf_r * 0.82f, b_kn, b_kn, 1.0f, cv, calf_c, 0.1f},
                {eng_v3(lx, y_kn - gap, 0), calf_r * 1.04f, calf_r * 1.04f, b_kn, b_kn, 0.1f, cv, calf_c, 0.1f}
            };
            append_lofted_tube(&limb_ctx, th, 2, bu0, bu1, true, true);
            append_lofted_tube(&limb_ctx, cf, 2, cu0, cu1, true, true);
            if (st->joint_mode == HJOINT_BALL) {
                append_skinned_prim_sphere(&ctx, eng_v3(lx, y_hips, 0), thigh_r * 0.90f, 6, 8, brass, b_hp, 0.96f, 0.96f);
                append_skinned_prim_sphere(&ctx, eng_v3(lx, y_kn, 0),   calf_r * 0.96f, 6, 8, brass, b_kn, 0.96f, 0.96f);
            }
        }

        /* Sculpted Foot / Shoe / 5-Toe Barefoot or Sandals */
        bool is_bare = strcmp(dna.shoes, "barefoot") == 0;
        bool is_sandal = strcmp(dna.shoes, "sandals") == 0;
        eng_vec4_t fc = (is_bare || (is_sandal && det >= 4)) ? ((use_atlas && det >= 3) ? skin_vc : skin_raw)
                      : (strcmp(dna.shoes, "sabatons") == 0 ? (is_mannequin ? shoe_vc : (eng_vec4_t){0.64f, 0.68f, 0.74f, 1.0f}) : shoe_vc);
        float f_uv = (use_atlas && det >= 3 && (is_bare || is_sandal)) ? 0.14f : 0.96f;
        float fw = calf_r * 0.95f * st->foot_mult;
        float fh = 0.088f * s_sc * (strcmp(dna.shoes, "tall_boots") == 0 ? 1.48f : 1.0f);
        float fl = 0.115f * s_sc * st->foot_mult;
        if (det >= 4 && !is_mannequin && (is_bare || is_sandal)) {
            /* Anatomical calcaneus heel + arch + metatarsal ball + 5 individual sculpted toes! */
            hbuild_ctx_t toe_ctx = limb_ctx;
            toe_ctx.detail = 1;
            loft_ring_t ft[4] = {
                {eng_v3(lx, plinth_h + fh * 0.06f, -fl * 0.56f), fw * 0.98f, fl * 0.72f, b_to, b_ak, 0.75f, f_uv, fc, 0.18f},
                {eng_v3(lx, plinth_h + fh * 0.26f, -fl * 0.34f), fw * 0.88f, fl * 0.88f, b_ak, b_to, 0.7f,  f_uv, fc, 0.14f},
                {eng_v3(lx, plinth_h + fh * 0.62f, -fl * 0.12f), calf_r * 0.82f, fl * 0.76f, b_ak, b_ak, 1.0f, f_uv, fc, 0.10f},
                {eng_v3(lx, plinth_h + fh,         -fl * 0.02f), calf_r * 0.80f, calf_r * 0.84f, b_ak, b_kn, 0.7f, f_uv, fc, 0.08f}
            };
            append_lofted_tube(&limb_ctx, ft, 4, f_uv, f_uv, true, true);
            for (int t = 0; t < 5; t++) {
                float ut = (float)t / 4.0f; /* 0 = medial big hallux (-dir), 1 = lateral pinky toe (+dir) */
                float tx = lx + dir * (ut * 2.0f - 1.0f) * fw * 0.74f;
                float tr = fw * (t == 0 ? 0.25f : (0.18f - 0.022f * (float)t));
                float tlen = fl * (t == 0 ? 0.44f : (0.38f - 0.045f * (float)t));
                float tz0 = -fl * (1.12f - 0.16f * ut * ut);
                eng_vec3_t tp[3] = {
                    eng_v3(tx, plinth_h + tr * 1.15f, tz0 + tlen * 0.35f),
                    eng_v3(tx, plinth_h + tr * 0.95f, tz0 - tlen * 0.20f),
                    eng_v3(tx, plinth_h + tr * 0.80f, tz0 - tlen * 0.65f)
                };
                float try_a[3] = { tr, tr * 0.92f, tr * 0.72f };
                append_curved_tube(&toe_ctx, tp, try_a, try_a, 3, 5, fc, b_to, f_uv, f_uv);
            }
            if (is_sandal) {
                append_skinned_prim_box(&limb_ctx, eng_v3(lx, plinth_h + 0.006f * s_sc, -fl * 0.56f),
                                        eng_v3(fw * 2.05f, 0.012f * s_sc, fl * 2.25f), shoe_vc, b_ak, 0.96f, 0.96f);
                append_skinned_ellipsoid(&limb_ctx, eng_v3(lx, plinth_h + fh * 0.34f, -fl * 0.72f),
                                         eng_v3(fw * 1.04f, 0.012f * s_sc, 0.022f * s_sc), 4, 8, shoe_vc, b_to, 0.96f, 0.96f);
            }
        } else {
            loft_ring_t ft[3] = {
                {eng_v3(lx, plinth_h,               -fl * 0.44f), fw * 1.04f, fl * 1.08f, b_to, b_ak, 0.8f, f_uv, fc, 0.12f},
                {eng_v3(lx, plinth_h + fh * 0.58f,  -fl * 0.36f), fw * 0.96f, fl * 0.98f, b_ak, b_ak, 1.0f, f_uv, fc, 0.10f},
                {eng_v3(lx, plinth_h + fh,          -fl * 0.06f), calf_r * 0.94f, calf_r * 0.94f, b_ak, b_kn, 0.7f, f_uv, fc, 0.08f}
            };
            append_lofted_tube(&limb_ctx, ft, 3, f_uv, f_uv, true, true);
        }
    }

    /* 8. Optional 28mm Tabletop Miniature Plinth Base */
    if (plinth_h > 0.01f) {
        eng_vec4_t base_c = {0.22f, 0.23f, 0.26f, 1.0f};
        float br = fmaxf(hip_rx * 2.1f, 0.34f);
        loft_ring_t pl_r[2] = {
            {eng_v3(0, 0.0f, 0),     br,         br,         HB_HIPS, HB_HIPS, 1.0f, 0.96f, base_c, 0.0f},
            {eng_v3(0, plinth_h, 0), br * 0.92f, br * 0.92f, HB_HIPS, HB_HIPS, 1.0f, 0.96f, base_c, 0.0f}
        };
        append_lofted_tube(&ctx, pl_r, 2, 0.96f, 0.96f, true, true);
    }

    /* 9. Sculpted 3D Facial Features */
    size_t face_vstart = out->mesh.vert_count;
    append_face_features(&ctx, &dna, &hs, c_amp);

    /* 10. Optional Single-Pass Skinned Inverted-Hull Ink Outline */
    float out_m = (dna.outline == 1) ? (st->outline_m > 0.001f ? st->outline_m : 0.009f)
                                     : ((dna.outline == 0) ? 0.0f : st->outline_m);
    if (out_m > 0.0005f) append_inverted_hull_outline(&out->mesh, out_m, face_vstart);

    /* 11. Synthesize Procedural Albedo + Micro-Pore/Roughness/SSS Atlas (up to 1024x1024 on near_realistic) */
    if (use_atlas && !skip_tex) {
        int base_sz = (st->atlas_size > 0 ? st->atlas_size : 128);
        int asz = (det <= 2) ? (base_sz * (1 << det))
                : (det == 3 ? (base_sz >= 128 ? 512 : 384)
                : (det == 4 ? (base_sz >= 128 ? 768 : 512)
                            : (base_sz >= 128 ? 1024 : 768)));
        out->tex_size = asz;
        out->nearest_tex = st->nearest_atlas;
        out->albedo_rgba = (uint8_t *)calloc((size_t)asz * (size_t)asz * 4u, 1u);
        out->pbr_rgba    = (uint8_t *)calloc((size_t)asz * (size_t)asz * 4u, 1u);
        if (out->albedo_rgba && out->pbr_rgba) {
            synth_human_atlas(&dna, asz, out->albedo_rgba, out->pbr_rgba);
        }
    }

    dna.height_m = base_h + plinth_h;
    out->dna = dna;
    return out->mesh.vert_count > 0;
}

bool eng_gen_human(const eng_human_dna_t *dna_in, eng_human_asset_t *out) {
    return gen_human_internal(dna_in, out, false, -1);
}

bool eng_gen_human_lods(const eng_human_dna_t *dna_in, eng_human_asset_t *out,
                        eng_mesh_data_t out_lods[4], int *out_lod_count) {
    if (!out || !out_lods || !out_lod_count) return false;
    memset(out_lods, 0, 4u * sizeof(eng_mesh_data_t));
    *out_lod_count = 0;
    if (!gen_human_internal(dna_in, out, false, -1)) return false;

    out_lods[0] = out->mesh;
    int cnt = 1;
    if (out->dna.detail >= ENG_HUMAN_DETAIL_SCULPTED) {
        static const eng_human_detail_t k_sub[3] = {
            ENG_HUMAN_DETAIL_HIGH, ENG_HUMAN_DETAIL_MEDIUM, ENG_HUMAN_DETAIL_LOW
        };
        int use_at = (out->albedo_rgba != NULL) ? 1 : 0;
        for (int i = 0; i < 3; i++) {
            eng_human_dna_t ld = out->dna;
            ld.detail = k_sub[i];
            eng_human_asset_t tmp;
            if (gen_human_internal(&ld, &tmp, true, use_at)) {
                out_lods[cnt++] = tmp.mesh;
            }
        }
    }
    *out_lod_count = cnt;
    return true;
}

void eng_human_asset_free(eng_human_asset_t *asset) {
    if (!asset) return;
    eng_mesh_data_free(&asset->mesh);
    free(asset->albedo_rgba);
    free(asset->pbr_rgba);
    asset->albedo_rgba = NULL;
    asset->pbr_rgba = NULL;
}
