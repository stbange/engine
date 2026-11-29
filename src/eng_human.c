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
    HB_HIP_R = 17, HB_KNEE_R = 18, HB_ANKLE_R = 19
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
    static const char *const k_det[ENG_HUMAN_DETAIL_COUNT] = {"low", "medium", "high"};
    return (detail >= 0 && detail < ENG_HUMAN_DETAIL_COUNT) ? k_det[detail] : k_det[0];
}

eng_human_detail_t eng_human_detail_from_str(const char *s) {
    if (!s || !s[0]) return ENG_HUMAN_DETAIL_LOW;
    if (strcmp(s, "medium") == 0 || strcmp(s, "mid") == 0 || strcmp(s, "mid_poly") == 0) return ENG_HUMAN_DETAIL_MEDIUM;
    if (strcmp(s, "high") == 0 || strcmp(s, "high_poly") == 0 || strcmp(s, "sculpted") == 0) return ENG_HUMAN_DETAIL_HIGH;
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
    loft_ring_t rings[32];
    int count = subdivide_rings(rings_in, count_in, ctx->subdiv, rings, 32);
    int sl = ctx->slices < 4 ? 4 : (ctx->slices > 32 ? 32 : ctx->slices);

    eng_vec3_t pts[32][33];
    float angs[33];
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
    if (rr > 20) rr = 20;
    if (ss > 28) ss = 28;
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
 * Sculpted Low-Poly Head (Cranium, Brow, Cheekbones, Jaw, Nose, Ears)
 * -------------------------------------------------------------------------- */
static float caric_amp(float d, float c, float gain) {
    float s = d < 0.0f ? -1.0f : 1.0f;
    float ad = fabsf(d);
    if (ad < 1e-4f) return 0.0f;
    return s * powf(ad, 1.0f - 0.35f * c) * (1.0f + c * gain);
}

static void append_sculpted_head(const hbuild_ctx_t *ctx, const eng_human_dna_t *dna,
                                 eng_vec3_t hc, float hr, float c_amp, eng_vec4_t skin_vcol) {
    float fem = dna->sex_bias;
    float jaw = caric_amp(dna->jaw_width, c_amp, 0.9f);
    float chin = caric_amp(dna->chin_len, c_amp, 0.85f);
    float cheek = caric_amp(dna->cheek_width, c_amp, 0.8f);
    float brow = caric_amp(dna->brow_ridge, c_amp, 0.9f);
    float nlen = caric_amp(dna->nose_len, c_amp, 1.15f);
    float nwid = caric_amp(dna->nose_width, c_amp, 0.9f);
    float ear_s = caric_amp(dna->ear_size, c_amp, 1.1f);

    float cr_w = hr * (0.86f + 0.06f * dna->fat);
    float cr_d = hr * (0.94f + 0.04f * dna->fat);
    float jaw_w = cr_w * eng_clampf(0.76f - 0.14f * fem + 0.14f * jaw + 0.12f * dna->fat, 0.44f, 1.18f);
    float chn_y = hc.y - hr * (1.02f + 0.16f * chin);
    float cheek_w = cr_w * eng_clampf(0.96f + 0.12f * cheek + 0.10f * dna->fat, 0.72f, 1.25f);

    /* 7 sculpted control rings -> Catmull-Rom subdivided to 7 / 13 / 19 rings across Low / Medium / High */
    float ry[7] = {
        chn_y,
        hc.y - hr * 0.72f,
        hc.y - hr * 0.38f,
        hc.y + hr * 0.02f,
        hc.y + hr * 0.36f,
        hc.y + hr * 0.78f,
        hc.y + hr * 1.04f
    };
    float rx[7] = {
        jaw_w * (dna->style == ENG_HUMAN_ANIME_CEL ? 0.34f : 0.46f),
        jaw_w,
        cheek_w * 0.95f,
        cheek_w,
        cr_w * 0.98f,
        cr_w * 0.84f,
        cr_w * 0.24f
    };
    float rz[7] = {
        cr_d * (0.62f + 0.10f * chin),
        cr_d * 0.86f,
        cr_d * 0.96f,
        cr_d * 0.98f,
        cr_d * 1.00f,
        cr_d * 0.88f,
        cr_d * 0.24f
    };
    float uv_v[7] = { 0.46f, 0.40f, 0.32f, 0.23f, 0.15f, 0.07f, 0.03f };

    loft_ring_t ctrl[7];
    for (int r = 0; r < 7; r++) {
        float fwd_shift = (r == 0) ? (-hr * (0.08f + 0.08f * chin))
                        : (r == 4 ? (-hr * (0.04f + 0.08f * fmaxf(brow, 0.0f))) : 0.0f);
        ctrl[r] = (loft_ring_t){
            .center = eng_v3(hc.x, ry[r], hc.z + fwd_shift),
            .rx = rx[r], .rz = rz[r],
            .b0 = (r <= 1) ? HB_JAW : HB_HEAD,
            .b1 = HB_HEAD,
            .w0 = (r == 0) ? 0.85f : (r == 1 ? 0.45f : 1.0f),
            .uv_v = ctx->use_atlas ? uv_v[r] : 0.96f,
            .color = skin_vcol,
            .squircle = (dna->style == ENG_HUMAN_NOIR_ANGULAR || dna->style == ENG_HUMAN_HEROIC_COMIC) ? 0.48f : 0.12f
        };
        if (dna->style == ENG_HUMAN_CARICATURE && r >= 2 && r <= 3) {
            ctrl[r].color.x = eng_clampf(ctrl[r].color.x * 1.06f, 0.0f, 1.0f);
            ctrl[r].color.y *= 0.94f;
            ctrl[r].color.z *= 0.92f;
        }
    }

    /* Sculpted 3D Head Grid with orbital eye sockets, cheekbones, brow ridge, and lip contour */
    loft_ring_t rings[32];
    int count = subdivide_rings(ctrl, 7, ctx->subdiv, rings, 32);
    int sl = ctx->slices < 6 ? 6 : (ctx->slices > 32 ? 32 : ctx->slices);
    float u_lo = ctx->use_atlas ? 0.02f : 0.96f;
    float u_hi = ctx->use_atlas ? 0.48f : 0.96f;

    eng_vec3_t pts[32][33];
    float angs[33];
    for (int i = 0; i <= sl; i++) angs[i] = ((float)i / (float)sl - 0.5f) * 2.0f * ENG_HUMAN_PI;
    for (int r = 0; r < count; r++) {
        const loft_ring_t *rr = &rings[r];
        float yn = (rr->center.y - hc.y) / fmaxf(hr, 0.02f); /* ~ -1.0 (chin) .. +1.0 (crown) */
        for (int i = 0; i < sl; i++) {
            float a = angs[i];
            float s = sinf(a), c = -cosf(a);
            float sq = 1.0f + rr->squircle * 0.14f * fabsf(s * c);
            eng_vec3_t p = eng_v3(rr->center.x + s * rr->rx * sq, rr->center.y, rr->center.z + c * rr->rz * sq);
            if (c < -0.25f) {
                float aa = fabsf(a);
                /* Orbital eye sockets recessed gently around (|a|=0.35, yn=+0.10) */
                float sock = expf(-((aa - 0.35f) * (aa - 0.35f) * 18.0f + (yn - 0.10f) * (yn - 0.10f) * 24.0f));
                /* Zygomatic cheekbones fullness below outer eyes */
                float chkb = expf(-((aa - 0.56f) * (aa - 0.56f) * 14.0f + (yn + 0.12f) * (yn + 0.12f) * 20.0f));
                /* Brow ridge forward arch */
                float brw  = expf(-(aa * aa * 4.5f + (yn - 0.30f) * (yn - 0.30f) * 30.0f));
                /* Gentle mouth/muzzle contour */
                float muz  = expf(-(aa * aa * 10.0f + (yn + 0.42f) * (yn + 0.42f) * 24.0f));
                float dz = hr * (0.068f * sock - 0.042f * chkb - (0.032f + 0.036f * fmaxf(brow, 0.0f)) * brw - 0.018f * muz);
                p.z += dz;
                p.x += (s >= 0.0f ? 1.0f : -1.0f) * hr * 0.028f * chkb;
            }
            pts[r][i] = p;
        }
        pts[r][sl] = pts[r][0];
    }

    if (ctx->shade_mode == HSHADE_FLAT) {
        for (int r = 0; r < count - 1; r++) {
            for (int i = 0; i < sl; i++) {
                float u0 = eng_lerpf(u_lo, u_hi, (float)i / (float)sl);
                float u1 = eng_lerpf(u_lo, u_hi, (float)(i + 1) / (float)sl);
                emit_flat_quad(ctx, pts[r][i], pts[r + 1][i], pts[r + 1][i + 1], pts[r][i + 1],
                               u0, u1, rings[r].uv_v, rings[r + 1].uv_v, rings[r].color, rings[r + 1].color,
                               rings[r].b0, rings[r].b1, rings[r].w0, rings[r + 1].b0, rings[r + 1].b1, rings[r + 1].w0);
            }
        }
    } else {
        uint32_t base = (uint32_t)ctx->md->vert_count;
        int stride = sl + 1;
        for (int r = 0; r < count; r++) {
            const loft_ring_t *rr = &rings[r];
            int rp = (r > 0) ? r - 1 : r;
            int rn = (r + 1 < count) ? r + 1 : r;
            for (int i = 0; i <= sl; i++) {
                int ip = (i > 0) ? i - 1 : sl - 1;
                int in_i = (i < sl) ? i + 1 : 1;
                eng_vec3_t tu = eng_v3_sub(pts[r][in_i], pts[r][ip]);
                eng_vec3_t tv = eng_v3_sub(pts[rn][i], pts[rp][i]);
                eng_vec3_t n = eng_v3_cross(tv, tu);
                float a = angs[i < sl ? i : 0];
                n = eng_v3_norm(eng_v3_len(n) > 1e-5f ? n : eng_v3(sinf(a), 0.0f, -cosf(a)));
                float u = eng_lerpf(u_lo, u_hi, (float)i / (float)sl);
                hmesh_push_v(ctx->md, pts[r][i], n, u, rr->uv_v, shade_col(ctx, rr->color, pts[r][i], n, 1.0f),
                             rr->b0, rr->b1, rr->w0);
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
    /* Chin & crown caps */
    for (int cap = 0; cap < 2; cap++) {
        int ri = (cap == 0) ? 0 : count - 1;
        float ny = (cap == 0) ? -1.0f : 1.0f;
        const loft_ring_t *rc = &rings[ri];
        eng_vec4_t cc = shade_col(ctx, rc->color, rc->center, eng_v3(0, ny, 0), cap == 0 ? 0.85f : 1.04f);
        uint32_t ctr = hmesh_push_v(ctx->md, rc->center, eng_v3(0, ny, 0), u_lo, rc->uv_v, cc, rc->b0, rc->b1, rc->w0);
        uint32_t rim = (uint32_t)ctx->md->vert_count;
        for (int i = 0; i < sl; i++) hmesh_push_v(ctx->md, pts[ri][i], eng_v3(0, ny, 0), u_lo, rc->uv_v, cc, rc->b0, rc->b1, rc->w0);
        for (int i = 0; i < sl; i++) {
            uint32_t v0 = rim + (uint32_t)i, v1 = rim + (uint32_t)((i + 1) % sl);
            hmesh_push_tri(ctx->md, ctr, cap == 0 ? v0 : v1, cap == 0 ? v1 : v0);
        }
    }

    /* Sculpted Nose Bridge, Tip & Nostril Alae (always true skin_rgb!) */
    eng_vec4_t skin_raw = {dna->skin_rgb.x, dna->skin_rgb.y, dna->skin_rgb.z, 1.0f};
    float nose_proj = hr * eng_clampf(0.18f + 0.15f * nlen - 0.04f * fem, 0.08f, 0.46f);
    float nose_w    = hr * eng_clampf(0.12f + 0.07f * nwid - 0.02f * fem, 0.06f, 0.26f);
    float nose_h    = hr * eng_clampf(0.28f + 0.09f * nlen, 0.16f, 0.44f);
    eng_vec4_t nose_col = skin_raw;
    if (c_amp > 0.45f) { nose_col.x = eng_clampf(nose_col.x * 1.08f, 0.0f, 1.0f); nose_col.y *= 0.86f; nose_col.z *= 0.84f; }
    loft_ring_t nose_r[4] = {
        {eng_v3(hc.x, hc.y - hr * 0.05f - nose_h * 0.56f, hc.z - cr_d * 0.90f - nose_proj * 0.36f), nose_w * 0.55f, nose_proj * 0.36f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, nose_col, 0.08f},
        {eng_v3(hc.x, hc.y - hr * 0.05f - nose_h * 0.36f, hc.z - cr_d * 0.92f - nose_proj * 0.62f), nose_w * 0.66f, nose_proj * 0.58f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, nose_col, 0.08f},
        {eng_v3(hc.x, hc.y - hr * 0.05f + nose_h * 0.10f, hc.z - cr_d * 0.93f - nose_proj * 0.36f), nose_w * 0.44f, nose_proj * 0.42f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, nose_col, 0.08f},
        {eng_v3(hc.x, hc.y - hr * 0.05f + nose_h * 0.52f, hc.z - cr_d * 0.94f - nose_proj * 0.08f), nose_w * 0.32f, nose_proj * 0.20f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, nose_col, 0.05f}
    };
    append_lofted_tube(ctx, nose_r, 4, 0.96f, 0.96f, true, true);
    if (ctx->detail >= 1) {
        for (int s = -1; s <= 1; s += 2) {
            append_skinned_ellipsoid(ctx, eng_v3(hc.x + (float)s * nose_w * 0.52f, hc.y - hr * 0.05f - nose_h * 0.42f, hc.z - cr_d * 0.92f - nose_proj * 0.38f),
                                     eng_v3(nose_w * 0.36f, nose_w * 0.32f, nose_proj * 0.32f), 4, 6, nose_col, HB_HEAD, 0.96f, 0.96f);
        }
    }

    /* Sculpted Ears (+/-X) in true skin_rgb */
    float ew = hr * eng_clampf(0.10f + 0.08f * ear_s, 0.06f, 0.24f);
    float eh = hr * eng_clampf(0.26f + 0.12f * ear_s, 0.16f, 0.46f);
    for (int s = 0; s < 2; s++) {
        float sx = (s == 0 ? -1.0f : 1.0f) * (cheek_w * 0.94f + ew * 0.25f);
        loft_ring_t ear_r[3] = {
            {eng_v3(hc.x + sx, hc.y - eh * 0.48f, hc.z + hr * 0.04f), ew * 0.42f, hr * 0.08f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, skin_raw, 0.0f},
            {eng_v3(hc.x + sx, hc.y - hr * 0.02f, hc.z + hr * 0.05f), ew * 0.65f, hr * 0.11f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, skin_raw, 0.0f},
            {eng_v3(hc.x + sx, hc.y + eh * 0.46f, hc.z + hr * 0.06f), ew * 0.48f, hr * 0.08f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, skin_raw, 0.0f}
        };
        append_lofted_tube(ctx, ear_r, 3, 0.96f, 0.96f, true, true);
    }
}

/* --------------------------------------------------------------------------
 * Smooth Welded 3D Curve Tube (for silky brows, lashes, Cupid's-bow lips & straps)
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
        eng_vec3_t b1 = eng_v3_norm(eng_v3_cross(ref, tan)); /* roughly vertical/lateral */
        eng_vec3_t b2 = eng_v3_norm(eng_v3_cross(tan, b1));  /* roughly outward (-Z) */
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

/* --------------------------------------------------------------------------
 * Expressive 3D Sculpted Facial Features (ALL 10 Styles x ALL 3 Detail Tiers!)
 * Eyes (sclera, colored iris, pupil, specular catchlight, smooth curved lash arch),
 * smooth arched 3D eyebrows, and continuous Cupid's-bow upper & lower sculpted lips.
 * -------------------------------------------------------------------------- */
static void append_face_features(const hbuild_ctx_t *ctx, const eng_human_dna_t *dna,
                                 eng_vec3_t hc, float hr, float c_amp) {
    bool anime = (dna->style == ENG_HUMAN_ANIME_CEL || dna->style == ENG_HUMAN_CHIBI_TACTICS);
    bool wood  = (dna->style == ENG_HUMAN_WOODEN_MANNEQUIN);
    bool noir  = (dna->style == ENG_HUMAN_NOIR_ANGULAR);
    float fem  = eng_clampf(dna->sex_bias, 0.0f, 1.0f);
    float brow = caric_amp(dna->brow_ridge, c_amp, 0.8f);
    float cheek = caric_amp(dna->cheek_width, c_amp, 0.8f);
    float cr_w = hr * (0.86f + 0.06f * dna->fat);
    float cr_d = hr * (0.94f + 0.04f * dna->fat);
    float cheek_w = cr_w * eng_clampf(0.96f + 0.12f * cheek + 0.10f * dna->fat, 0.72f, 1.25f);

    float eye_ang = anime ? 0.36f : 0.33f;
    float ex_mag = cheek_w * sinf(eye_ang) * 0.96f;
    /* Natural anatomical eye line near vertical midpoint of head for balanced forehead & chin */
    float ey = hc.y + hr * (anime ? 0.03f : 0.06f);
    float ez = hc.z - cr_d * cosf(eye_ang) * (ctx->detail == 0 ? 0.965f : 0.948f);
    float er = hr * eng_clampf((anime ? 0.180f : 0.128f) * (1.0f + 0.22f * dna->eye_size), 0.09f, 0.25f);

    eng_vec4_t sclera_c = wood ? (eng_vec4_t){0.90f, 0.82f, 0.70f, 1.0f}
                        : (noir ? (eng_vec4_t){0.86f, 0.87f, 0.90f, 1.0f}
                                : (eng_vec4_t){0.97f, 0.96f, 0.94f, 1.0f});
    eng_vec4_t iris_c   = wood ? (eng_vec4_t){0.38f, 0.24f, 0.14f, 1.0f}
                        : (noir ? (eng_vec4_t){0.18f, 0.22f, 0.28f, 1.0f}
                                : (eng_vec4_t){eng_clampf(dna->eye_rgb.x * (anime ? 1.25f : 1.12f), 0.0f, 1.0f),
                                               eng_clampf(dna->eye_rgb.y * (anime ? 1.25f : 1.12f), 0.0f, 1.0f),
                                               eng_clampf(dna->eye_rgb.z * (anime ? 1.25f : 1.12f), 0.0f, 1.0f), 1.0f});
    eng_vec4_t pupil_c  = {0.03f, 0.03f, 0.05f, 1.0f};
    eng_vec4_t glint_c  = {1.00f, 1.00f, 1.00f, 1.0f};
    eng_vec4_t lash_c   = wood ? (eng_vec4_t){0.30f, 0.20f, 0.12f, 1.0f} : (eng_vec4_t){0.06f, 0.05f, 0.07f, 1.0f};
    eng_vec4_t brow_c   = wood ? (eng_vec4_t){0.42f, 0.29f, 0.17f, 1.0f}
                               : (eng_vec4_t){dna->hair_rgb.x * 0.70f, dna->hair_rgb.y * 0.70f, dna->hair_rgb.z * 0.70f, 1.0f};

    bool expr_smile = strcmp(dna->expression, "smile") == 0;
    bool expr_smirk = strcmp(dna->expression, "smirk") == 0;
    bool expr_scowl = strcmp(dna->expression, "scowl") == 0;
    bool expr_surp  = strcmp(dna->expression, "surprised") == 0;
    bool expr_weary = strcmp(dna->expression, "weary") == 0;

    for (int s = -1; s <= 1; s += 2) {
        float ex = hc.x + (float)s * ex_mag;
        float ey_h = er * (anime ? 0.96f : (0.76f + 0.09f * fem));
        /* 1. Sclera eyeball nestled cleanly inside orbital socket */
        append_skinned_ellipsoid(ctx, eng_v3(ex, ey, ez), eng_v3(er * 1.08f, ey_h, er * 0.68f),
                                 4, 6, sclera_c, HB_HEAD, 0.96f, 0.96f);
        /* 2. Colored iris cap */
        float ir_r = er * (anime ? 0.68f : 0.57f);
        append_skinned_ellipsoid(ctx, eng_v3(ex, ey - ey_h * 0.03f, ez - er * 0.46f), eng_v3(ir_r, ir_r * (anime ? 1.04f : 0.92f), er * 0.30f),
                                 4, 6, iris_c, HB_HEAD, 0.96f, 0.96f);
        /* 3. Deep pupil */
        float pu_r = ir_r * (anime ? 0.55f : 0.52f);
        append_skinned_ellipsoid(ctx, eng_v3(ex, ey - ey_h * 0.03f, ez - er * 0.64f), eng_v3(pu_r, pu_r, er * 0.18f),
                                 3, 6, pupil_c, HB_HEAD, 0.96f, 0.96f);
        /* 4. Specular eye catchlight glint */
        float gl_r = er * (anime ? 0.20f : 0.14f);
        append_skinned_ellipsoid(ctx, eng_v3(ex - er * 0.22f, ey + ey_h * 0.22f, ez - er * 0.77f), eng_v3(gl_r, gl_r, gl_r * 0.6f),
                                 3, 5, glint_c, HB_HEAD, 0.96f, 0.96f);
        /* 5. Smooth continuous curved upper lash / eyelid arch */
        float lash_t = er * (anime ? 0.22f : (0.14f + 0.08f * fem));
        eng_vec3_t lp[7];
        float lry[7], lrz[7];
        for (int k = 0; k < 7; k++) {
            float fn = ((float)k / 3.0f) - 1.0f; /* -1 .. +1 */
            float out_s = fn * (float)s;         /* +1 at outer corner */
            float wing = (out_s > 0.6f) ? ((out_s - 0.6f) * 0.35f * fem * er) : 0.0f;
            lp[k] = eng_v3(ex + fn * er * (1.08f + 0.12f * fem),
                           ey + ey_h * (0.94f - 0.34f * fn * fn) + wing,
                           ez - er * (0.58f - 0.18f * fn * fn));
            float tp = 1.0f - 0.55f * fn * fn;
            lry[k] = lash_t * tp;
            lrz[k] = er * 0.18f * tp;
        }
        append_curved_tube(ctx, lp, lry, lrz, 7, 5, lash_c, HB_HEAD, 0.96f, 0.96f);

        /* 6. Smooth continuous arched 3D eyebrow hugging forehead curvature */
        float br_y0 = ey + ey_h * 1.46f + (expr_surp ? hr * 0.07f : 0.0f) + (expr_smirk && s > 0 ? hr * 0.04f : 0.0f);
        float br_tilt = expr_scowl ? -0.10f : (expr_weary ? 0.07f : (expr_smile ? 0.04f : 0.02f));
        float br_h = hr * (0.042f - 0.014f * fem + 0.022f * fmaxf(brow, 0.0f));
        eng_vec3_t bp[7];
        float bry[7], brz[7];
        for (int k = 0; k < 7; k++) {
            float fn = ((float)k / 3.0f) - 1.0f;
            float out_s = fn * (float)s;
            float arch = (1.0f - fn * fn) * (0.045f + 0.025f * fem) * hr;
            float ba = eye_ang + out_s * 0.18f;
            bp[k] = eng_v3(ex + fn * er * 1.18f,
                           br_y0 + arch - out_s * br_tilt * hr,
                           hc.z - cr_d * cosf(ba) * 0.988f - hr * (0.028f + 0.020f * fmaxf(brow, 0.0f)));
            float tp = (out_s > 0.0f) ? (1.0f - 0.62f * out_s * out_s) : (1.0f - 0.35f * fn * fn);
            bry[k] = br_h * tp;
            brz[k] = hr * 0.048f * tp;
        }
        append_curved_tube(ctx, bp, bry, brz, 7, 5, brow_c, HB_HEAD, 0.96f, 0.96f);
    }

    /* 7. Silky-Smooth Sculpted 3D Upper & Lower Lips with Cupid's Bow (skinned to HB_JAW!) */
    float my = hc.y - hr * 0.44f;
    float mz = hc.z - cr_d * 0.955f;
    float mw = hr * eng_clampf((anime ? 0.22f : 0.29f) * (1.0f - 0.06f * fem), 0.16f, 0.40f);
    float lip_t = hr * (0.044f + 0.022f * fem);
    eng_vec4_t lip_up = wood ? (eng_vec4_t){0.62f, 0.44f, 0.29f, 1.0f}
                      : (eng_vec4_t){
                            eng_lerpf(dna->skin_rgb.x, 0.80f, 0.36f + 0.38f * fem),
                            eng_lerpf(dna->skin_rgb.y, 0.26f, 0.36f + 0.38f * fem),
                            eng_lerpf(dna->skin_rgb.z, 0.34f, 0.36f + 0.38f * fem), 1.0f};
    eng_vec4_t lip_lo = {eng_clampf(lip_up.x * 1.08f, 0.0f, 1.0f), eng_clampf(lip_up.y * 1.05f, 0.0f, 1.0f), eng_clampf(lip_up.z * 1.06f, 0.0f, 1.0f), 1.0f};
    eng_vec4_t crease_c = {lip_up.x * 0.34f, lip_up.y * 0.24f, lip_up.z * 0.24f, 1.0f};

    if (expr_surp) {
        append_skinned_ellipsoid(ctx, eng_v3(hc.x, my, mz - hr * 0.02f), eng_v3(mw * 0.48f, mw * 0.44f, hr * 0.09f), 4, 6, lip_up, HB_JAW, 0.96f, 0.96f);
        append_skinned_ellipsoid(ctx, eng_v3(hc.x, my, mz - hr * 0.075f), eng_v3(mw * 0.28f, mw * 0.26f, hr * 0.06f), 3, 6, crease_c, HB_JAW, 0.96f, 0.96f);
    } else {
        eng_vec3_t up_p[9], lo_p[9], cr_p[9];
        float up_ry[9], up_rz[9], lo_ry[9], lo_rz[9], cr_ry[9], cr_rz[9];
        for (int k = 0; k < 9; k++) {
            float fn = ((float)k / 4.0f) - 1.0f; /* -1 .. +1 */
            float edge = fmaxf(0.14f, 1.0f - 0.86f * fn * fn);
            float dy = expr_smile ? (fn * fn * hr * 0.072f)
                     : (expr_smirk ? (fn * hr * 0.052f)
                     : ((expr_scowl || expr_weary) ? (-fn * fn * hr * 0.058f) : 0.0f));
            float lx = hc.x + fn * mw;
            float lz = mz + fn * fn * hr * 0.092f;
            /* Delicate Cupid's-bow dip right at center of upper lip */
            float bow = 1.0f - 0.22f * expf(-fn * fn * 28.0f) + 0.14f * expf(-((fabsf(fn) - 0.28f) * (fabsf(fn) - 0.28f)) * 22.0f);
            up_p[k] = eng_v3(lx, my + dy + lip_t * 0.44f * edge * bow, lz - hr * 0.032f);
            up_ry[k] = lip_t * 0.56f * edge * bow;
            up_rz[k] = hr * 0.060f * (0.35f + 0.65f * edge);

            lo_p[k] = eng_v3(lx, my + dy - lip_t * 0.52f * edge, lz - hr * 0.026f);
            lo_ry[k] = lip_t * 0.72f * edge;
            lo_rz[k] = hr * 0.064f * (0.35f + 0.65f * edge);

            cr_p[k] = eng_v3(lx, my + dy - lip_t * 0.02f, lz - hr * 0.068f);
            cr_ry[k] = lip_t * 0.14f * edge;
            cr_rz[k] = hr * 0.020f * edge;
        }
        append_curved_tube(ctx, up_p, up_ry, up_rz, 9, 5, lip_up, HB_JAW, 0.96f, 0.96f);
        append_curved_tube(ctx, lo_p, lo_ry, lo_rz, 9, 5, lip_lo, HB_JAW, 0.96f, 0.96f);
        append_curved_tube(ctx, cr_p, cr_ry, cr_rz, 9, 4, crease_c, HB_JAW, 0.96f, 0.96f);
    }
}

/* --------------------------------------------------------------------------
 * Hair (14 Styles), Facial Hair (6 Styles) & Headwear (8 Hats/Helmets)
 * -------------------------------------------------------------------------- */
static void append_hair_beard_hat(const hbuild_ctx_t *ctx, const eng_human_dna_t *dna,
                                  eng_vec3_t hc, float hr) {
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
    float cr_w = hr * (0.86f + 0.06f * dna->fat);
    float cr_d = hr * (0.94f + 0.04f * dna->fat);

    if (strcmp(h, "bald") != 0) {
        /* Rounded lofted cranial hair dome (suppressed under hats/helmets so nothing pokes through) */
        if (!hat_covers_crown) {
            float pad = (strcmp(h, "buzz") == 0) ? 1.05f : 1.13f;
            if (strcmp(h, "curly_afro") == 0) {
                /* Halo of lush curly volume raised cleanly above brows & eyes */
                append_skinned_prim_sphere(ctx, eng_v3(hc.x, hc.y + hr * 0.56f, hc.z + hr * 0.46f), hr * 1.18f, 6, 10, hcol, HB_HEAD, hu, hv);
            } else if (strcmp(h, "mohawk") == 0) {
                loft_ring_t mk[3] = {
                    {eng_v3(hc.x, hc.y + hr * 0.84f, hc.z + hr * 0.06f), hr * 0.16f, cr_d * 0.88f, HB_HEAD, HB_HEAD, 1.0f, hv, hcol, 0.2f},
                    {eng_v3(hc.x, hc.y + hr * 1.28f, hc.z + hr * 0.08f), hr * 0.14f, cr_d * 0.78f, HB_HEAD, HB_HEAD, 1.0f, hv, hcol, 0.2f},
                    {eng_v3(hc.x, hc.y + hr * 1.56f, hc.z + hr * 0.14f), hr * 0.05f, cr_d * 0.52f, HB_HEAD, HB_HEAD, 1.0f, hv, hcol, 0.1f}
                };
                append_lofted_tube(ctx, mk, 3, hu, hu, false, true);
            } else {
                loft_ring_t cap[4] = {
                    {eng_v3(hc.x, hc.y + hr * 0.24f, hc.z + hr * 0.18f), cr_w * pad * 0.99f, cr_d * pad * 0.92f, HB_HEAD, HB_HEAD, 1.0f, hv, hcol, 0.10f},
                    {eng_v3(hc.x, hc.y + hr * 0.58f, hc.z + hr * 0.12f), cr_w * pad * 1.03f, cr_d * pad * 0.98f, HB_HEAD, HB_HEAD, 1.0f, hv, hcol, 0.10f},
                    {eng_v3(hc.x, hc.y + hr * 0.94f, hc.z + hr * 0.06f), cr_w * pad * 0.84f, cr_d * pad * 0.82f, HB_HEAD, HB_HEAD, 1.0f, hv, hcol, 0.08f},
                    {eng_v3(hc.x, hc.y + hr * 1.16f, hc.z + hr * 0.05f), cr_w * pad * 0.30f, cr_d * pad * 0.30f, HB_HEAD, HB_HEAD, 1.0f, hv, hcol, 0.05f}
                };
                append_lofted_tube(ctx, cap, 4, hu, hu, false, true);
            }
        }

        if (!is_helmet && (strcmp(h, "bob") == 0 || strcmp(h, "shoulder_wave") == 0 ||
                           strcmp(h, "long_straight") == 0 || strcmp(h, "braids") == 0)) {
            bool is_wave = strcmp(h, "shoulder_wave") == 0 || strcmp(h, "long_straight") == 0;
            float drop = strcmp(h, "bob") == 0 ? hr * 1.30f : (strcmp(h, "shoulder_wave") == 0 ? hr * 2.25f : hr * 3.15f);
            float bw = strcmp(h, "braids") == 0 ? hr * 0.22f : hr * 0.36f;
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
                    {eng_v3(hc.x + sx * 1.24f, hc.y + hr * 0.22f - drop * 0.86f, hc.z - hr * (is_wave ? 0.26f : -0.06f)), bw * 0.52f, hr * 0.24f, HB_HEAD, HB_CHEST, 0.40f, hv, hcol, 0.1f},
                    {eng_v3(hc.x + sx * 1.16f, hc.y + hr * 0.26f - drop * 0.52f, hc.z + hr * 0.04f),                       bw * 0.92f, hr * 0.36f, HB_HEAD, HB_CHEST, 0.78f, hv, hcol, 0.1f},
                    {eng_v3(hc.x + sx * 1.04f, hc.y + hr * 0.32f - drop * 0.20f, hc.z + hr * 0.12f),                       bw * 0.98f, hr * 0.40f, HB_HEAD, HB_HEAD,  1.0f,  hv, hcol, 0.1f},
                    {eng_v3(hc.x + sx * 0.78f, hc.y + hr * 0.68f,                hc.z + hr * 0.14f),                       bw * 0.88f, hr * 0.44f, HB_HEAD, HB_HEAD,  1.0f,  hv, hcol, 0.1f}
                };
                append_lofted_tube(ctx, side_h, 4, hu, hu, true, true);
            }
            if (!hat_covers_crown && is_wave) {
                /* Soft face-framing side-swept forehead bangs blending cleanly into crown */
                for (int s = 0; s < 2; s++) {
                    float sgn = (s == 0 ? -1.0f : 1.0f);
                    eng_vec3_t fp[5] = {
                        eng_v3(hc.x + sgn * cr_w * 0.10f, hc.y + hr * 0.90f, hc.z - cr_d * 0.62f),
                        eng_v3(hc.x + sgn * cr_w * 0.46f, hc.y + hr * 0.74f, hc.z - cr_d * 0.74f),
                        eng_v3(hc.x + sgn * cr_w * 0.80f, hc.y + hr * 0.50f, hc.z - cr_d * 0.58f),
                        eng_v3(hc.x + sgn * cr_w * 0.98f, hc.y + hr * 0.20f, hc.z - cr_d * 0.20f),
                        eng_v3(hc.x + sgn * cr_w * 1.02f, hc.y - hr * 0.16f, hc.z + cr_d * 0.04f)
                    };
                    float fry[5] = { hr * 0.16f, hr * 0.22f, hr * 0.24f, hr * 0.22f, hr * 0.16f };
                    float frz[5] = { hr * 0.16f, hr * 0.20f, hr * 0.22f, hr * 0.22f, hr * 0.18f };
                    append_curved_tube(ctx, fp, fry, frz, 5, 6, hcol, HB_HEAD, hu, hv);
                }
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
                float sx = (s == 0 ? -1.0f : 1.0f) * cr_w * 1.18f;
                loft_ring_t tt[3] = {
                    {eng_v3(hc.x + sx * 1.12f, hc.y - hr * 1.12f, hc.z + hr * 0.42f), hr * 0.13f, hr * 0.13f, HB_HEAD, HB_CHEST, 0.5f, hv, hcol, 0.0f},
                    {eng_v3(hc.x + sx * 1.08f, hc.y - hr * 0.24f, hc.z + hr * 0.44f), hr * 0.28f, hr * 0.28f, HB_HEAD, HB_HEAD,  1.0f, hv, hcol, 0.0f},
                    {eng_v3(hc.x + sx * 0.94f, hc.y + hr * 0.42f, hc.z + hr * 0.38f), hr * 0.20f, hr * 0.20f, HB_HEAD, HB_HEAD,  1.0f, hv, hcol, 0.0f}
                };
                append_lofted_tube(ctx, tt, 3, hu, hu, true, true);
            }
        } else if (!hat_covers_crown && strcmp(h, "bun") == 0) {
            append_skinned_prim_sphere(ctx, eng_v3(hc.x, hc.y + hr * 0.94f, hc.z + cr_d * 0.72f), hr * 0.44f, 5, 8, hcol, HB_HEAD, hu, hv);
        } else if (!hat_covers_crown && strcmp(h, "spiky_locks") == 0) {
            for (int k = 0; k < 5; k++) {
                float fk = ((float)k - 2.0f) * 0.48f;
                float bx = hc.x + fk * cr_w * 0.72f;
                float bz = hc.z - cr_d * (0.44f - fabsf(fk) * 0.24f);
                float h_tip = hr * (1.28f - fabsf(fk) * 0.22f);
                loft_ring_t sp[3] = {
                    {eng_v3(bx,                   hc.y + hr * 0.68f, bz + hr * 0.08f), hr * 0.24f, hr * 0.26f, HB_HEAD, HB_HEAD, 1.0f, hv, hcol, 0.0f},
                    {eng_v3(bx + fk * hr * 0.30f, hc.y + hr * 0.98f, bz - hr * 0.14f), hr * 0.14f, hr * 0.15f, HB_HEAD, HB_HEAD, 1.0f, hv, hcol, 0.0f},
                    {eng_v3(bx + fk * hr * 0.56f, hc.y + h_tip,      bz - hr * 0.34f), hr * 0.03f, hr * 0.03f, HB_HEAD, HB_HEAD, 1.0f, hv, hcol, 0.0f}
                };
                append_lofted_tube(ctx, sp, 3, hu, hu, false, true);
            }
        } else if (!hat_covers_crown && (strcmp(h, "side_part") == 0 || strcmp(h, "short_crop") == 0)) {
            float ox = (strcmp(h, "side_part") == 0) ? hr * 0.14f : 0.0f;
            loft_ring_t quiff[3] = {
                {eng_v3(hc.x + ox, hc.y + hr * 0.76f, hc.z - cr_d * 0.28f), cr_w * 0.82f, cr_d * 0.68f, HB_HEAD, HB_HEAD, 1.0f, hv, hcol, 0.1f},
                {eng_v3(hc.x + ox, hc.y + hr * 1.04f, hc.z - cr_d * 0.34f), cr_w * 0.68f, cr_d * 0.56f, HB_HEAD, HB_HEAD, 1.0f, hv, hcol, 0.1f},
                {eng_v3(hc.x + ox, hc.y + hr * 1.18f, hc.z - cr_d * 0.26f), cr_w * 0.30f, cr_d * 0.28f, HB_HEAD, HB_HEAD, 1.0f, hv, hcol, 0.1f}
            };
            append_lofted_tube(ctx, quiff, 3, hu, hu, false, true);
        }
    }

    /* Sculpted Facial Hair (6 styles, jaw-hugging rounded lofts) */
    const char *bd = dna->beard;
    if (strcmp(bd, "mustache") == 0 || strcmp(bd, "full_beard") == 0) {
        loft_ring_t ms[3] = {
            {eng_v3(hc.x, hc.y - hr * 0.39f, hc.z - cr_d * 0.88f), hr * 0.36f, hr * 0.09f, HB_HEAD, HB_HEAD, 1.0f, hv, hcol, 0.1f},
            {eng_v3(hc.x, hc.y - hr * 0.32f, hc.z - cr_d * 0.90f), hr * 0.42f, hr * 0.11f, HB_HEAD, HB_HEAD, 1.0f, hv, hcol, 0.1f},
            {eng_v3(hc.x, hc.y - hr * 0.26f, hc.z - cr_d * 0.86f), hr * 0.24f, hr * 0.07f, HB_HEAD, HB_HEAD, 1.0f, hv, hcol, 0.1f}
        };
        append_lofted_tube(ctx, ms, 3, hu, hu, true, true);
    }
    if (strcmp(bd, "goatee") == 0) {
        loft_ring_t gt[3] = {
            {eng_v3(hc.x, hc.y - hr * 1.14f, hc.z - cr_d * 0.68f), hr * 0.14f, hr * 0.12f, HB_JAW, HB_JAW, 1.0f, hv, hcol, 0.0f},
            {eng_v3(hc.x, hc.y - hr * 0.88f, hc.z - cr_d * 0.72f), hr * 0.28f, hr * 0.20f, HB_JAW, HB_JAW, 1.0f, hv, hcol, 0.1f},
            {eng_v3(hc.x, hc.y - hr * 0.62f, hc.z - cr_d * 0.74f), hr * 0.24f, hr * 0.16f, HB_JAW, HB_JAW, 1.0f, hv, hcol, 0.1f}
        };
        append_lofted_tube(ctx, gt, 3, hu, hu, true, true);
    } else if (strcmp(bd, "full_beard") == 0) {
        loft_ring_t fb[3] = {
            {eng_v3(hc.x, hc.y - hr * 1.32f, hc.z - cr_d * 0.42f), cr_w * 0.44f, cr_d * 0.46f, HB_JAW, HB_JAW,  1.0f, hv, hcol, 0.05f},
            {eng_v3(hc.x, hc.y - hr * 0.90f, hc.z - cr_d * 0.36f), cr_w * 0.78f, cr_d * 0.68f, HB_JAW, HB_JAW,  1.0f, hv, hcol, 0.10f},
            {eng_v3(hc.x, hc.y - hr * 0.42f, hc.z - cr_d * 0.22f), cr_w * 0.90f, cr_d * 0.76f, HB_JAW, HB_HEAD, 0.6f, hv, hcol, 0.10f}
        };
        append_lofted_tube(ctx, fb, 3, hu, hu, true, true);
    } else if (strcmp(bd, "mutton_chops") == 0) {
        for (int s = 0; s < 2; s++) {
            float sx = (s == 0 ? -1.0f : 1.0f) * cr_w * 0.82f;
            loft_ring_t mc[3] = {
                {eng_v3(hc.x + sx, hc.y - hr * 0.76f, hc.z - hr * 0.22f), hr * 0.14f, hr * 0.26f, HB_JAW, HB_JAW,  1.0f, hv, hcol, 0.1f},
                {eng_v3(hc.x + sx, hc.y - hr * 0.42f, hc.z - hr * 0.20f), hr * 0.18f, hr * 0.32f, HB_JAW, HB_HEAD, 0.7f, hv, hcol, 0.1f},
                {eng_v3(hc.x + sx, hc.y - hr * 0.06f, hc.z - hr * 0.14f), hr * 0.12f, hr * 0.22f, HB_HEAD, HB_HEAD, 1.0f, hv, hcol, 0.1f}
            };
            append_lofted_tube(ctx, mc, 3, hu, hu, true, true);
        }
    }

    /* Headwear (8 distinct rounded hats/helmets/crowns) using white swatch UV (0.96, 0.96) */
    eng_vec4_t hat_col = {dna->accent_rgb.x, dna->accent_rgb.y, dna->accent_rgb.z, 1.0f};
    if (strcmp(ht, "crown") == 0) {
        eng_vec4_t gold = {0.95f, 0.78f, 0.22f, 1.0f};
        loft_ring_t cr[3] = {
            {eng_v3(hc.x, hc.y + hr * 0.82f, hc.z), cr_w * 0.98f, cr_d * 0.98f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, gold, 0.0f},
            {eng_v3(hc.x, hc.y + hr * 1.18f, hc.z), cr_w * 1.08f, cr_d * 1.08f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, gold, 0.0f},
            {eng_v3(hc.x, hc.y + hr * 1.24f, hc.z), cr_w * 0.90f, cr_d * 0.90f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, gold, 0.0f}
        };
        append_lofted_tube(ctx, cr, 3, 0.96f, 0.96f, false, true);
        for (int p = -2; p <= 2; p++) {
            float pa = (float)p * 0.55f;
            float px = hc.x + sinf(pa) * cr_w * 0.98f;
            float pz = hc.z - cosf(pa) * cr_d * 0.98f;
            loft_ring_t pk[2] = {
                {eng_v3(px, hc.y + hr * 1.16f, pz), hr * 0.14f, hr * 0.14f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, gold, 0.0f},
                {eng_v3(px, hc.y + hr * 1.50f, pz), hr * 0.03f, hr * 0.03f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, gold, 0.0f}
            };
            append_lofted_tube(ctx, pk, 2, 0.96f, 0.96f, false, true);
        }
    } else if (is_helmet) {
        eng_vec4_t stl = (dna->style == ENG_HUMAN_WOODEN_MANNEQUIN)
                             ? (eng_vec4_t){0.62f, 0.46f, 0.30f, 1.0f}
                             : (eng_vec4_t){0.66f, 0.70f, 0.76f, 1.0f};
        append_skinned_prim_sphere(ctx, eng_v3(hc.x, hc.y + hr * 0.30f, hc.z), hr * 1.18f, 7, 10, stl, HB_HEAD, 0.96f, 0.96f);
        loft_ring_t vis[2] = {
            {eng_v3(hc.x, hc.y + hr * 0.06f, hc.z - hr * 0.34f), hr * 0.94f, hr * 0.96f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, (eng_vec4_t){0.12f, 0.20f, 0.30f, 1.0f}, 0.08f},
            {eng_v3(hc.x, hc.y + hr * 0.34f, hc.z - hr * 0.32f), hr * 0.92f, hr * 0.94f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, (eng_vec4_t){0.12f, 0.20f, 0.30f, 1.0f}, 0.08f}
        };
        append_lofted_tube(ctx, vis, 2, 0.96f, 0.96f, false, false);
    } else if (strcmp(ht, "fedora") == 0) {
        eng_vec4_t dk = {dna->bottom_rgb.x * 0.85f, dna->bottom_rgb.y * 0.85f, dna->bottom_rgb.z * 0.85f, 1.0f};
        loft_ring_t brim[3] = {
            {eng_v3(hc.x, hc.y + hr * 0.78f, hc.z - hr * 0.06f), cr_w * 1.62f, cr_d * 1.68f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, dk, 0.0f},
            {eng_v3(hc.x, hc.y + hr * 0.86f, hc.z - hr * 0.04f), cr_w * 1.64f, cr_d * 1.70f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, dk, 0.0f},
            {eng_v3(hc.x, hc.y + hr * 0.88f, hc.z),              cr_w * 1.04f, cr_d * 1.08f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.0f}
        };
        append_lofted_tube(ctx, brim, 3, 0.96f, 0.96f, true, false);
        loft_ring_t crown_f[4] = {
            {eng_v3(hc.x, hc.y + hr * 0.86f, hc.z), cr_w * 1.05f, cr_d * 1.09f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.05f},
            {eng_v3(hc.x, hc.y + hr * 1.02f, hc.z), cr_w * 1.03f, cr_d * 1.07f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, dk, 0.05f},
            {eng_v3(hc.x, hc.y + hr * 1.44f, hc.z), cr_w * 0.88f, cr_d * 0.94f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, dk, 0.10f},
            {eng_v3(hc.x, hc.y + hr * 1.54f, hc.z), cr_w * 0.52f, cr_d * 0.62f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, dk, 0.10f}
        };
        append_lofted_tube(ctx, crown_f, 4, 0.96f, 0.96f, false, true);
    } else if (strcmp(ht, "wizard_hat") == 0) {
        loft_ring_t wb[3] = {
            {eng_v3(hc.x, hc.y + hr * 0.74f, hc.z), cr_w * 1.85f, cr_d * 1.85f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.0f},
            {eng_v3(hc.x, hc.y + hr * 0.84f, hc.z), cr_w * 1.86f, cr_d * 1.86f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.0f},
            {eng_v3(hc.x, hc.y + hr * 0.90f, hc.z), cr_w * 1.02f, cr_d * 1.02f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.0f}
        };
        append_lofted_tube(ctx, wb, 3, 0.96f, 0.96f, true, false);
        loft_ring_t cone[4] = {
            {eng_v3(hc.x, hc.y + hr * 0.88f, hc.z),              cr_w * 1.02f, cr_d * 1.02f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.0f},
            {eng_v3(hc.x, hc.y + hr * 1.58f, hc.z + hr * 0.14f), cr_w * 0.64f, cr_d * 0.64f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.0f},
            {eng_v3(hc.x, hc.y + hr * 2.22f, hc.z + hr * 0.38f), cr_w * 0.28f, cr_d * 0.28f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.0f},
            {eng_v3(hc.x, hc.y + hr * 2.68f, hc.z + hr * 0.68f), hr * 0.04f,   hr * 0.04f,   HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.0f}
        };
        append_lofted_tube(ctx, cone, 4, 0.96f, 0.96f, false, true);
    } else if (strcmp(ht, "beret") == 0) {
        loft_ring_t br[4] = {
            {eng_v3(hc.x,             hc.y + hr * 0.68f, hc.z + hr * 0.08f), cr_w * 1.02f, cr_d * 1.02f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.0f},
            {eng_v3(hc.x + hr * 0.18f, hc.y + hr * 0.96f, hc.z + hr * 0.14f), cr_w * 1.28f, cr_d * 1.24f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.0f},
            {eng_v3(hc.x + hr * 0.22f, hc.y + hr * 1.18f, hc.z + hr * 0.16f), cr_w * 1.02f, cr_d * 0.98f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.0f},
            {eng_v3(hc.x + hr * 0.18f, hc.y + hr * 1.26f, hc.z + hr * 0.14f), cr_w * 0.28f, cr_d * 0.28f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.0f}
        };
        append_lofted_tube(ctx, br, 4, 0.96f, 0.96f, false, true);
    } else if (strcmp(ht, "hood") == 0) {
        /* Open-face ranger cowl framing the crown & back of the head without covering the face */
        loft_ring_t cowl[4] = {
            {eng_v3(hc.x, hc.y - hr * 0.55f, hc.z + cr_d * 0.52f), cr_w * 1.18f, cr_d * 0.68f, HB_HEAD, HB_CHEST, 0.5f, 0.96f, hat_col, 0.05f},
            {eng_v3(hc.x, hc.y + hr * 0.42f, hc.z + cr_d * 0.42f), cr_w * 1.20f, cr_d * 0.78f, HB_HEAD, HB_HEAD,  1.0f, 0.96f, hat_col, 0.05f},
            {eng_v3(hc.x, hc.y + hr * 1.02f, hc.z + cr_d * 0.22f), cr_w * 1.08f, cr_d * 0.96f, HB_HEAD, HB_HEAD,  1.0f, 0.96f, hat_col, 0.05f},
            {eng_v3(hc.x, hc.y + hr * 1.26f, hc.z + cr_d * 0.44f), cr_w * 0.26f, cr_d * 0.34f, HB_HEAD, HB_HEAD,  1.0f, 0.96f, hat_col, 0.0f}
        };
        append_lofted_tube(ctx, cowl, 4, 0.96f, 0.96f, false, true);
    } else if (strcmp(ht, "cap") == 0 || strcmp(ht, "beanie") == 0) {
        loft_ring_t hd[4] = {
            {eng_v3(hc.x, hc.y + hr * 0.48f, hc.z + hr * 0.08f), cr_w * 1.08f, cr_d * 1.08f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.05f},
            {eng_v3(hc.x, hc.y + hr * 0.84f, hc.z + hr * 0.06f), cr_w * 1.10f, cr_d * 1.10f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.05f},
            {eng_v3(hc.x, hc.y + hr * 1.14f, hc.z + hr * 0.06f), cr_w * 0.78f, cr_d * 0.78f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.05f},
            {eng_v3(hc.x, hc.y + hr * 1.26f, hc.z + hr * 0.08f), cr_w * 0.24f, cr_d * 0.24f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.0f}
        };
        append_lofted_tube(ctx, hd, 4, 0.96f, 0.96f, false, true);
        if (strcmp(ht, "cap") == 0) {
            loft_ring_t bill[2] = {
                {eng_v3(hc.x, hc.y + hr * 0.56f, hc.z - cr_d * 1.05f), cr_w * 0.86f, cr_d * 0.52f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.1f},
                {eng_v3(hc.x, hc.y + hr * 0.64f, hc.z - cr_d * 1.00f), cr_w * 0.86f, cr_d * 0.50f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.1f}
            };
            append_lofted_tube(ctx, bill, 2, 0.96f, 0.96f, true, true);
        }
    }

    /* Open-rim spectacles, gold monocle, or eyepatch sitting cleanly ahead of the 3D eyeballs */
    const char *ac = dna->accessory;
    if (strcmp(ac, "glasses") == 0 || strcmp(ac, "monocle") == 0 || strcmp(ac, "eyepatch") == 0) {
        bool is_patch = strcmp(ac, "eyepatch") == 0;
        eng_vec4_t fc = is_patch ? (eng_vec4_t){0.09f, 0.09f, 0.11f, 1.0f}
                      : (strcmp(ac, "monocle") == 0 ? (eng_vec4_t){0.90f, 0.75f, 0.26f, 1.0f}
                                                    : (eng_vec4_t){0.14f, 0.16f, 0.20f, 1.0f});
        int start = (strcmp(ac, "glasses") == 0) ? 0 : 1;
        float gz = hc.z - cr_d * 1.09f;
        float gy = hc.y + hr * 0.10f;
        for (int s = start; s < 2; s++) {
            float sx = (s == 0 ? -1.0f : 1.0f) * hr * 0.31f;
            if (is_patch) {
                append_skinned_prim_box(ctx, eng_v3(hc.x + sx, gy, gz), eng_v3(hr * 0.34f, hr * 0.22f, hr * 0.05f), fc, HB_HEAD, 0.96f, 0.96f);
            } else {
                float rw = hr * 0.34f, rh = hr * 0.22f, bt = hr * 0.038f;
                append_skinned_prim_box(ctx, eng_v3(hc.x + sx, gy + rh * 0.48f, gz), eng_v3(rw, bt, bt), fc, HB_HEAD, 0.96f, 0.96f);
                append_skinned_prim_box(ctx, eng_v3(hc.x + sx, gy - rh * 0.48f, gz), eng_v3(rw, bt, bt), fc, HB_HEAD, 0.96f, 0.96f);
                append_skinned_prim_box(ctx, eng_v3(hc.x + sx - rw * 0.48f, gy, gz), eng_v3(bt, rh, bt), fc, HB_HEAD, 0.96f, 0.96f);
                append_skinned_prim_box(ctx, eng_v3(hc.x + sx + rw * 0.48f, gy, gz), eng_v3(bt, rh, bt), fc, HB_HEAD, 0.96f, 0.96f);
            }
        }
        if (strcmp(ac, "glasses") == 0) {
            append_skinned_prim_box(ctx, eng_v3(hc.x, gy + hr * 0.04f, gz), eng_v3(hr * 0.28f, hr * 0.036f, hr * 0.036f), fc, HB_HEAD, 0.96f, 0.96f);
        }
    }
}

/* --------------------------------------------------------------------------
 * Procedural Albedo & Normal/Roughness Atlas Synthesizer (64x64 or 128x128)
 * -------------------------------------------------------------------------- */
static void put_px(uint8_t *al, uint8_t *pb, int sz, int x, int y,
                   float r, float g, float b, float nx, float ny, float rough) {
    if (x < 0 || y < 0 || x >= sz || y >= sz) return;
    size_t idx = ((size_t)y * (size_t)sz + (size_t)x) * 4u;
    al[idx + 0] = (uint8_t)(eng_clampf(r, 0.0f, 1.0f) * 255.0f);
    al[idx + 1] = (uint8_t)(eng_clampf(g, 0.0f, 1.0f) * 255.0f);
    al[idx + 2] = (uint8_t)(eng_clampf(b, 0.0f, 1.0f) * 255.0f);
    al[idx + 3] = 255u;
    pb[idx + 0] = (uint8_t)(eng_clampf(nx * 0.5f + 0.5f, 0.0f, 1.0f) * 255.0f);
    pb[idx + 1] = (uint8_t)(eng_clampf(ny * 0.5f + 0.5f, 0.0f, 1.0f) * 255.0f);
    pb[idx + 2] = 240u;
    pb[idx + 3] = (uint8_t)(eng_clampf(rough, 0.05f, 1.0f) * 255.0f);
}

static void synth_human_atlas(const eng_human_dna_t *dna, int sz, uint8_t *al, uint8_t *pb) {
    int half = sz / 2;
    bool anime = (dna->style == ENG_HUMAN_ANIME_CEL || dna->style == ENG_HUMAN_CHIBI_TACTICS);
    float freq = (float)sz / 128.0f;

    /* Fill quadrants: TL=Face/Skin, TR=Top(cloth), BL=Bottom(cloth), BR=Hair + white swatch [0.90..1.0]^2.
       Facial eyes, lashes, eyebrows & lips are now crisp sculpted 3D geometry on ALL styles & detail tiers! */
    for (int y = 0; y < sz; y++) {
        for (int x = 0; x < sz; x++) {
            float u = ((float)x + 0.5f) / (float)sz;
            float v = ((float)y + 0.5f) / (float)sz;
            if (x < half && y < half) {
                /* Natural face/skin tone with warm cheek blush + soft orbital contour shading */
                float fx = (u - 0.25f) / 0.25f;
                float fy = (v - 0.25f) / 0.25f;
                float cheek = expf(-((fabsf(fx) - 0.26f) * (fabsf(fx) - 0.26f) + (fy - 0.14f) * (fy - 0.14f)) * 20.0f);
                float blush = (anime || dna->style == ENG_HUMAN_CARICATURE) ? 0.14f : (0.05f + 0.04f * dna->sex_bias);
                float orb = expf(-((fabsf(fx) - 0.18f) * (fabsf(fx) - 0.18f) + (fy + 0.08f) * (fy + 0.08f)) * 42.0f);
                float r = dna->skin_rgb.x * (1.0f - 0.06f * orb) + blush * cheek;
                float g = dna->skin_rgb.y * (1.0f - 0.08f * orb) - blush * 0.42f * cheek;
                float b = dna->skin_rgb.z * (1.0f - 0.07f * orb) - blush * 0.42f * cheek;
                if (strcmp(dna->beard, "stubble") == 0 && fy > 0.26f && fabsf(fx) < 0.34f && ((x ^ y) & 1)) {
                    r *= 0.70f; g *= 0.70f; b *= 0.70f;
                }
                put_px(al, pb, sz, x, y, r, g, b, 0.0f, 0.0f, 0.58f);
            } else if (x >= half && y < half) {
                /* Upper garment woven cloth + subtle front placket seam */
                int gx = (int)((float)x / fmaxf(freq, 1.0f));
                int gy = (int)((float)y / fmaxf(freq, 1.0f));
                float weave = ((gx + gy) & 1) ? 1.025f : 0.965f;
                bool is_swim = strcmp(dna->top, "bikini_top") == 0;
                float seam = (!is_swim && fabsf(u - 0.74f) < 0.012f && v > 0.10f) ? 0.85f : 1.0f;
                float rough = (strcmp(dna->top, "armor_cuirass") == 0 || strcmp(dna->top, "eva_suit") == 0) ? 0.28f
                            : (is_swim ? 0.42f : 0.84f);
                put_px(al, pb, sz, x, y, dna->top_rgb.x * weave * seam, dna->top_rgb.y * weave * seam,
                       dna->top_rgb.z * weave * seam, ((gx & 1) ? 0.05f : -0.05f), 0.0f, rough);
            } else if (x < half && y >= half) {
                /* Lower garment twill / swimwear lycra */
                int gx = (int)((float)x / fmaxf(freq, 1.0f));
                int gy = (int)((float)y / fmaxf(freq, 1.0f));
                bool is_swim = strcmp(dna->bottom, "bikini_bottom") == 0;
                float twill = (((gx + gy * 2) & 3) == 0) ? 0.94f : 1.02f;
                put_px(al, pb, sz, x, y, dna->bottom_rgb.x * twill, dna->bottom_rgb.y * twill,
                       dna->bottom_rgb.z * twill, 0.0f, ((gy & 1) ? 0.04f : -0.04f), is_swim ? 0.42f : 0.86f);
            } else {
                /* Hair strands + bottom-right pure white swatch [0.90..1.0, 0.90..1.0] for vertex-colored parts */
                if (u >= 0.90f && v >= 0.90f) {
                    put_px(al, pb, sz, x, y, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.64f);
                } else {
                    float sx = (float)x / fmaxf(freq, 1.0f);
                    float strand = 0.86f + 0.24f * (0.5f + 0.5f * sinf(sx * 1.4f));
                    put_px(al, pb, sz, x, y, dna->hair_rgb.x * strand, dna->hair_rgb.y * strand,
                           dna->hair_rgb.z * strand, sinf(sx) * 0.14f, 0.0f, 0.42f);
                }
            }
        }
    }
}

/* --------------------------------------------------------------------------
 * Single-Pass Skinned Inverted-Hull Ink Outline Shell (Zero Extra Draw Calls!)
 * Fine 3D face vertices (>= detail_vstart) use micro-extrusion so eyes stay crisp.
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
        /* Flip winding so GL_CULL_FACE renders only the back-facing silhouette rim */
        md->indices[orig_i + i + 0] = (uint32_t)orig_v + md->indices[i + 0];
        md->indices[orig_i + i + 1] = (uint32_t)orig_v + md->indices[i + 2];
        md->indices[orig_i + i + 2] = (uint32_t)orig_v + md->indices[i + 1];
    }
    md->idx_count += orig_i;
}

/* --------------------------------------------------------------------------
 * Master 10-Style x 3-Detail-Tier (30-Stage) Procedural Human Builder
 * -------------------------------------------------------------------------- */
bool eng_gen_human(const eng_human_dna_t *dna_in, eng_human_asset_t *out) {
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

    float head_h = (base_h / st->heads_tall) * age_head_mult * a_head;
    float head_r = head_h * 0.50f;
    float neck_h = head_h * (dna.style == ENG_HUMAN_CHIBI_TACTICS ? 0.14f : 0.30f);
    float rem_h  = fmaxf(base_h - head_h - neck_h, base_h * 0.42f);
    float leg_h  = rem_h * (dna.style == ENG_HUMAN_CHIBI_TACTICS ? 0.42f : 0.56f) * a_leg;
    float torso_h = fmaxf(rem_h - leg_h, base_h * 0.22f);
    float plinth_h = ((dna.plinth == 1) || (dna.plinth < 0 && st->default_plinth)) ? 0.08f : 0.0f;

    /* Anatomical body widths from sex_bias (0=male..1=female), muscle & fat */
    float fem  = eng_clampf(dna.sex_bias, 0.0f, 1.0f);
    float musc = eng_clampf(dna.muscle, 0.0f, 1.0f);
    float fat  = eng_clampf(dna.fat, 0.0f, 1.0f);
    float s_sc = base_h / 1.74f;

    float sh_hw   = (0.215f - 0.032f * fem + 0.042f * musc + 0.028f * fat) * st->shoulder_mult * a_sh * s_sc;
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
    float y_head  = y_neck + neck_h + head_r * 0.85f;

    /* 1. Build 20-Bone Anatomical Skeleton (parent-before-child) */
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
    float y_sh_off = torso_h * 0.02f;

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
    eng_skeleton_compute_inv_bind(sk);

    out->bone_head   = (uint8_t)b_head;
    out->bone_chest  = (uint8_t)b_chest;
    out->bone_hand_l = (uint8_t)b_ha_l;
    out->bone_hand_r = (uint8_t)b_ha_r;

    /* 2. Configure 2-Bone IK Leg Gait + Upper-Body Arm Swing / Breathing / Head Look */
    out->gait.stride_length = leg_h * 0.68f;
    out->gait.step_height   = leg_h * 0.20f;
    out->gait.cycle_hz      = (dna.style == ENG_HUMAN_CHIBI_TACTICS) ? 2.2f : 1.65f;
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
    bool use_atlas = (dna.use_atlas == 1) || (dna.use_atlas < 0 && st->default_atlas);
    bool is_mannequin = (dna.style == ENG_HUMAN_WOODEN_MANNEQUIN);
    if (is_mannequin) {
        /* Warm turned hardwood tones (maple/beech/oak/walnut) scaled subtly by seed */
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
    int sl = st->slices * (det + 1);
    if (sl > 32) sl = 32;
    hbuild_ctx_t ctx = {
        .md = &out->mesh,
        .slices = sl,
        .detail = det,
        .subdiv = det + 1,
        .shade_mode = st->shade_mode,
        .use_atlas = use_atlas,
        .total_h = base_h + plinth_h
    };

    /* 4. Loft 7-Ring Anatomical Torso + Sloped Trapezius/Collarbone */
    bool is_dress      = strcmp(dna.top, "dress") == 0 || strcmp(dna.top, "robe") == 0;
    bool is_coat       = strcmp(dna.top, "trenchcoat") == 0 || strcmp(dna.top, "jacket") == 0 || strcmp(dna.top, "hoodie") == 0;
    bool is_bikini_top = strcmp(dna.top, "bikini_top") == 0;
    bool is_bikini_bot = strcmp(dna.bottom, "bikini_bottom") == 0;
    bool is_tank       = strcmp(dna.top, "tank_top") == 0 || strcmp(dna.top, "vest") == 0 || is_bikini_top;
    float cloth_pad    = is_bikini_top ? 0.0f
                       : ((strcmp(dna.top, "armor_cuirass") == 0 || strcmp(dna.top, "eva_suit") == 0) ? 0.022f
                       : (is_coat ? 0.016f : 0.008f));
    float belly_z = -(0.068f * fat + 0.045f * a_belly * c_amp) * s_sc;
    float bust_z  = -(0.018f * musc + (is_bikini_top ? 0.006f : 0.022f) * fem) * s_sc;

    float pelv_rx = fmaxf(hip_rx + cloth_pad * 0.5f, hip_x + thigh_r * 0.96f);
    float pelv_rz = fmaxf(hip_rz + cloth_pad * 0.5f, thigh_r * 1.02f);

    /* Rounded lower pelvis / trouser seat (bare skin underneath when wearing bikini_bottom) */
    eng_vec4_t pelv_col = is_bikini_bot ? skin_vc : (is_dress ? top_vc : bot_vc);
    float pv0 = use_atlas ? (is_bikini_bot ? 0.12f : (is_dress ? 0.44f : 0.68f)) : 0.96f;
    float pv1 = use_atlas ? (is_bikini_bot ? 0.12f : (is_dress ? 0.36f : 0.60f)) : 0.96f;
    float pv2 = use_atlas ? (is_bikini_bot ? 0.12f : (is_dress ? 0.28f : 0.54f)) : 0.96f;
    loft_ring_t pelvis[3] = {
        {eng_v3(0, y_hips - torso_h * 0.16f, 0),             pelv_rx * 0.92f, pelv_rz * 0.90f, HB_HIPS, HB_HIPS,  1.0f, pv0, pelv_col, 0.15f},
        {eng_v3(0, y_hips - torso_h * 0.02f, 0),             pelv_rx,         pelv_rz,         HB_HIPS, HB_HIPS,  1.0f, pv1, pelv_col, 0.18f},
        {eng_v3(0, y_hips + torso_h * 0.09f, belly_z * 0.5f), waist_rx + cloth_pad * 0.85f, waist_rz + cloth_pad * 0.85f, HB_HIPS, HB_SPINE, 0.7f, pv2, pelv_col, 0.18f}
    };
    append_lofted_tube(&ctx, pelvis, 3,
                       use_atlas ? (is_bikini_bot ? 0.10f : (is_dress ? 0.52f : 0.04f)) : 0.96f,
                       use_atlas ? (is_bikini_bot ? 0.16f : (is_dress ? 0.96f : 0.46f)) : 0.96f, true, false);

    if (is_bikini_bot) {
        /* Sleek V-front high-cut bikini briefs hugging the hips + side-tie strings & gold beads */
        float bpad = 0.015f * s_sc;
        float bu0 = use_atlas ? 0.04f : 0.96f, bu1 = use_atlas ? 0.46f : 0.96f;
        int bsl = ctx.slices < 8 ? 8 : ctx.slices;
        uint32_t bbase = (uint32_t)out->mesh.vert_count;
        int bstr = bsl + 1;
        float by_lo = y_hips - torso_h * 0.17f;
        float by_hi = y_hips + torso_h * 0.035f;
        for (int r = 0; r <= 4; r++) {
            float ft = (float)r / 4.0f;
            float arch = 4.0f * ft * (1.0f - ft); /* matches Catmull-Rom pelvis outward curve cleanly */
            float rrx = eng_lerpf(pelv_rx * 0.92f, eng_lerpf(pelv_rx, waist_rx, 0.30f), ft) + bpad + 0.014f * s_sc * arch;
            float rrz = eng_lerpf(pelv_rz * 0.92f, eng_lerpf(pelv_rz, waist_rz, 0.30f), ft) + bpad + 0.014f * s_sc * arch;
            float rcz = belly_z * (0.28f * ft);
            float bv = use_atlas ? eng_lerpf(0.76f, 0.56f, ft) : 0.96f;
            for (int i = 0; i <= bsl; i++) {
                float a = ((float)i / (float)bsl - 0.5f) * 2.0f * ENG_HUMAN_PI;
                float s = sinf(a), c = -cosf(a);
                float sq = 1.0f + 0.18f * 0.14f * fabsf(s * c);
                float side = fabsf(s);               /* 1 at hips, 0 at front/back center */
                float front = fmaxf(-c, 0.0f);       /* 1 at front center (-Z) */
                /* Flattering V-front dip on waistband + high-cut arch over thighs at sides */
                float y_bot_a = by_lo + side * side * torso_h * 0.14f;
                float y_top_a = by_hi - front * torso_h * 0.038f + side * torso_h * 0.022f;
                float py = eng_lerpf(y_bot_a, y_top_a, ft);
                eng_vec3_t p = eng_v3(s * rrx * sq, py, rcz + c * rrz * sq);
                eng_vec3_t n = eng_v3_norm(eng_v3(s, 0.0f, c));
                float u = eng_lerpf(bu0, bu1, (float)i / (float)bsl);
                hmesh_push_v(&out->mesh, p, n, u, bv, shade_col(&ctx, bot_vc, p, n, 1.0f), HB_HIPS, HB_SPINE, 1.0f - 0.2f * ft);
            }
        }
        for (int r = 0; r < 4; r++) {
            for (int i = 0; i < bsl; i++) {
                uint32_t a = bbase + (uint32_t)(r * bstr + i);
                uint32_t b = bbase + (uint32_t)((r + 1) * bstr + i);
                hmesh_push_tri(&out->mesh, a, b, a + 1u);
                hmesh_push_tri(&out->mesh, b, b + 1u, a + 1u);
            }
        }
        /* Delicate hip side-tie ribbons + golden beads on both hips */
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

    eng_vec4_t tor_col = is_bikini_top ? skin_vc : top_vc;
    float tu0 = use_atlas ? (is_bikini_top ? 0.10f : 0.52f) : 0.96f;
    float tu1 = use_atlas ? (is_bikini_top ? 0.16f : 0.96f) : 0.96f;
    loft_ring_t torso[7] = {
        {eng_v3(0, y_hips + torso_h * 0.04f, belly_z * 0.45f),        eng_lerpf(pelv_rx, waist_rx, 0.65f) + cloth_pad * 0.6f, eng_lerpf(pelv_rz, waist_rz, 0.65f) + cloth_pad * 0.6f, HB_HIPS,  HB_SPINE, 0.7f, use_atlas ? (is_bikini_top ? 0.12f : 0.46f) : 0.96f, tor_col, 0.16f},
        {eng_v3(0, y_hips + torso_h * 0.15f, belly_z * 0.65f),        waist_rx + cloth_pad,                                   waist_rz + cloth_pad,                                   HB_HIPS,  HB_SPINE, 0.5f, use_atlas ? (is_bikini_top ? 0.12f : 0.40f) : 0.96f, tor_col, 0.16f},
        {eng_v3(0, y_hips + torso_h * 0.36f, belly_z),                eng_lerpf(waist_rx, chest_rx, 0.36f) + cloth_pad,       eng_lerpf(waist_rz, chest_rz, 0.36f) + cloth_pad,       HB_SPINE, HB_CHEST, 0.6f, use_atlas ? (is_bikini_top ? 0.12f : 0.30f) : 0.96f, tor_col, 0.18f},
        {eng_v3(0, y_hips + torso_h * 0.64f, slouch_z * 0.6f + bust_z), chest_rx + cloth_pad,                                 chest_rz + cloth_pad + (is_bikini_top ? 0.002f : 0.032f) * fem * s_sc, HB_CHEST, HB_CHEST, 1.0f, use_atlas ? (is_bikini_top ? 0.12f : 0.18f) : 0.96f, tor_col, 0.24f},
        {eng_v3(0, y_hips + torso_h * 0.85f, slouch_z * 0.9f),        sh_hw * 0.98f + cloth_pad,                              chest_rz * 0.82f + cloth_pad,                           HB_CHEST, HB_CHEST, 1.0f, use_atlas ? (is_bikini_top ? 0.12f : 0.10f) : 0.96f, tor_col, 0.26f},
        {eng_v3(0, y_hips + torso_h * 0.96f, slouch_z),               sh_hw * 0.66f + cloth_pad * 0.5f,                       chest_rz * 0.58f + cloth_pad * 0.5f,                    HB_CHEST, HB_NECK,  0.7f, use_atlas ? (is_bikini_top ? 0.12f : 0.06f) : 0.96f, tor_col, 0.15f},
        {eng_v3(0, y_neck, slouch_z),                                 head_r * 0.46f,                                         head_r * 0.44f,                                         HB_NECK,  HB_CHEST, 0.7f, use_atlas ? (is_bikini_top ? 0.12f : 0.03f) : 0.96f, tor_col, 0.08f}
    };
    append_lofted_tube(&ctx, torso, 7, tu0, tu1, true, true);

    /* Sculpted feminine bust & fitted halter bikini top (underbust band + triangle cups + gold clasp + neck straps) */
    if (!is_mannequin && is_bikini_top) {
        float bust_y   = y_hips + torso_h * 0.60f;
        float bust_sep = chest_rx * 0.39f;
        float bust_r   = (0.044f + 0.032f * fem + 0.014f * fat) * s_sc;
        float bust_z0  = slouch_z * 0.58f + bust_z - chest_rz * 0.66f;
        float cu = use_atlas ? 0.74f : 0.96f;
        float cv = use_atlas ? 0.25f : 0.96f;
        float su = use_atlas ? 0.12f : 0.96f;
        float sv = use_atlas ? 0.12f : 0.96f;

        /* Proud, unbroken underbust band wrapping around ribcage at exact interpolated torso Z */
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
            /* Smooth anatomical upper-bust skin contour */
            append_skinned_ellipsoid(&ctx, eng_v3(bx, bust_y + bust_r * 0.08f, bust_z0 + bust_r * 0.08f),
                                     eng_v3(bust_r * 1.02f, bust_r * 0.92f, bust_r * 0.92f), 6, 10, skin_vc, HB_CHEST, su, sv);
            /* Fitted sculpted halter bikini cup (rounded base tapering gracefully upward toward strap apex) */
            loft_ring_t cup[4] = {
                {eng_v3(bx * 0.96f, bust_y - bust_r * 0.74f, bust_z0 - bust_r * 0.24f), bust_r * 0.90f, bust_r * 0.72f, HB_CHEST, HB_CHEST, 1.0f, cv, top_vc, 0.08f},
                {eng_v3(bx,         bust_y - bust_r * 0.06f, bust_z0 - bust_r * 0.30f), bust_r * 1.06f, bust_r * 0.88f, HB_CHEST, HB_CHEST, 1.0f, cv, top_vc, 0.08f},
                {eng_v3(bx * 0.95f, bust_y + bust_r * 0.50f, bust_z0 - bust_r * 0.24f), bust_r * 0.76f, bust_r * 0.64f, HB_CHEST, HB_CHEST, 1.0f, cv, top_vc, 0.08f},
                {eng_v3(bx * 0.88f, bust_y + bust_r * 0.92f, bust_z0 - bust_r * 0.20f), bust_r * 0.20f, bust_r * 0.18f, HB_CHEST, HB_CHEST, 1.0f, cv, top_vc, 0.05f}
            };
            append_lofted_tube(&ctx, cup, 4, cu, cu, true, true);

            /* Smooth halter neck strap curving cleanly OUTSIDE chest & collarbone around neck */
            eng_vec3_t stp[5] = {
                eng_v3(bx * 0.88f, bust_y + bust_r * 0.82f, bust_z0 - bust_r * 0.34f),
                eng_v3(bx * 0.80f, y_hips + torso_h * 0.78f, slouch_z + bust_z - chest_rz * 0.98f),
                eng_v3(bx * 0.64f, y_hips + torso_h * 0.89f, slouch_z - chest_rz * 0.86f),
                eng_v3(sgn * head_r * 0.50f, y_neck + neck_h * 0.06f, slouch_z - head_r * 0.36f),
                eng_v3(sgn * head_r * 0.48f, y_neck + neck_h * 0.16f, slouch_z + head_r * 0.24f)
            };
            float st_ry[5] = { 0.011f * s_sc, 0.0085f * s_sc, 0.0080f * s_sc, 0.0075f * s_sc, 0.0070f * s_sc };
            float st_rz[5] = { 0.006f * s_sc, 0.0055f * s_sc, 0.0055f * s_sc, 0.0055f * s_sc, 0.0050f * s_sc };
            append_curved_tube(&ctx, stp, st_ry, st_rz, 5, 6, top_vc, HB_CHEST, cu, cv);
        }
        /* Front fabric sternum bridge + gleaming gold center clasp */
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

    /* Conformant lofted belt band around waist/belly (omitted on swimwear) */
    if (!is_bikini_top && !is_bikini_bot) {
        loft_ring_t belt_r[2] = {
            {eng_v3(0, y_hips + torso_h * 0.05f, belly_z * 0.55f), waist_rx + cloth_pad + 0.011f * s_sc, waist_rz + cloth_pad + 0.011f * s_sc, HB_HIPS, HB_SPINE, 0.7f, 0.96f, acc_vc, 0.18f},
            {eng_v3(0, y_hips + torso_h * 0.14f, belly_z * 0.65f), waist_rx + cloth_pad + 0.011f * s_sc, waist_rz + cloth_pad + 0.011f * s_sc, HB_HIPS, HB_SPINE, 0.5f, 0.96f, acc_vc, 0.18f}
        };
        append_lofted_tube(&ctx, belt_r, 2, 0.96f, 0.96f, false, false);
    }

    /* Graceful 3-ring A-line skirt / dress / robe / trenchcoat hem with matching quadrant UV */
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
            {eng_v3(0, sk_bot_y, 0),                           hip_rx + 0.105f * s_sc,      hip_rz + 0.095f * s_sc,      HB_HIPS, HB_HIPS, 1.0f, sk_v0, sk_col, 0.10f},
            {eng_v3(0, eng_lerpf(sk_bot_y, sk_top_y, 0.55f), 0), hip_rx + 0.052f * s_sc,    hip_rz + 0.048f * s_sc,      HB_HIPS, HB_HIPS, 1.0f, sk_vm, sk_col, 0.12f},
            {eng_v3(0, sk_top_y, 0),                           hip_rx + cloth_pad * 0.9f,   hip_rz + cloth_pad * 0.9f,   HB_HIPS, HB_HIPS, 1.0f, sk_v1, sk_col, 0.15f}
        };
        append_lofted_tube(&ctx, sk_r, 3, sk_u0, sk_u1, false, false);
    }
    if (strcmp(dna.accessory, "cape") == 0) {
        loft_ring_t cp[3] = {
            {eng_v3(0, plinth_h + leg_h * 0.32f, chest_rz + 0.12f * s_sc), sh_hw * 1.18f, 0.028f * s_sc, HB_CHEST, HB_HIPS,  0.5f, 0.96f, acc_vc, 0.2f},
            {eng_v3(0, y_hips + torso_h * 0.25f, chest_rz + 0.07f * s_sc), sh_hw * 1.02f, 0.026f * s_sc, HB_CHEST, HB_CHEST, 1.0f, 0.96f, acc_vc, 0.2f},
            {eng_v3(0, y_hips + torso_h * 0.86f, chest_rz * 0.88f),        sh_hw * 0.88f, 0.024f * s_sc, HB_CHEST, HB_CHEST, 1.0f, 0.96f, acc_vc, 0.2f}
        };
        append_lofted_tube(&ctx, cp, 3, 0.96f, 0.96f, true, true);
    } else if (strcmp(dna.accessory, "scarf") == 0) {
        loft_ring_t sc[3] = {
            {eng_v3(0, y_neck - 0.03f * s_sc, slouch_z),                 head_r * 0.68f, head_r * 0.64f, HB_NECK, HB_CHEST, 0.6f, 0.96f, acc_vc, 0.05f},
            {eng_v3(0, y_neck + neck_h * 0.32f, slouch_z - 0.01f * s_sc), head_r * 0.64f, head_r * 0.62f, HB_NECK, HB_NECK,  1.0f, 0.96f, acc_vc, 0.05f},
            {eng_v3(0, y_neck + neck_h * 0.68f, slouch_z),               head_r * 0.56f, head_r * 0.54f, HB_NECK, HB_HEAD,  0.7f, 0.96f, acc_vc, 0.05f}
        };
        append_lofted_tube(&ctx, sc, 3, 0.96f, 0.96f, true, true);
    } else if (strcmp(dna.accessory, "backpack") == 0) {
        append_skinned_prim_box(&ctx, eng_v3(0, y_spine + torso_h * 0.14f, chest_rz + 0.10f * s_sc),
                                eng_v3(chest_rx * 1.28f, torso_h * 0.54f, 0.15f * s_sc), acc_vc, HB_CHEST, 0.96f, 0.96f);
    }

    /* 5. Neck + Sculpted Head + Hair + Beard + Hat */
    loft_ring_t neck_r[2] = {
        {eng_v3(0, y_neck - 0.02f * s_sc, slouch_z), head_r * (0.44f + 0.08f * fat), head_r * (0.42f + 0.08f * fat), HB_NECK, HB_CHEST, 0.6f, use_atlas ? 0.12f : 0.96f, skin_vc, 0.0f},
        {eng_v3(0, y_neck + neck_h, slouch_z),       head_r * (0.39f + 0.06f * fat), head_r * (0.39f + 0.06f * fat), HB_NECK, HB_HEAD,  0.5f, use_atlas ? 0.12f : 0.96f, skin_vc, 0.0f}
    };
    append_lofted_tube(&ctx, neck_r, 2, use_atlas ? 0.10f : 0.96f, use_atlas ? 0.16f : 0.96f, false, false);
    if (st->joint_mode == HJOINT_BALL) {
        append_skinned_prim_sphere(&ctx, eng_v3(0, y_neck + neck_h * 0.5f, slouch_z), head_r * 0.40f, 6, 8, brass, HB_NECK, 0.96f, 0.96f);
    }

    eng_vec3_t head_ctr = eng_v3(0.0f, y_head, slouch_z);
    append_sculpted_head(&ctx, &dna, head_ctr, head_r, c_amp, skin_vc);
    append_hair_beard_hat(&ctx, &dna, head_ctr, head_r);

    /* 6. Left & Right Arms (tucked rounded deltoid -> natural A-pose -> elbow -> wrist -> sculpted hand) */
    bool long_sleeve = is_coat || strcmp(dna.top, "armor_cuirass") == 0 || strcmp(dna.top, "eva_suit") == 0 || strcmp(dna.top, "robe") == 0;
    for (int s = 0; s < 2; s++) {
        float dir = (s == 0) ? -1.0f : 1.0f;
        uint8_t b_sh = (s == 0) ? HB_SHOULDER_L : HB_SHOULDER_R;
        uint8_t b_ua = (s == 0) ? HB_ARM_L      : HB_ARM_R;
        uint8_t b_fa = (s == 0) ? HB_FOREARM_L  : HB_FOREARM_R;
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

        if (st->joint_mode == HJOINT_CONTINUOUS) {
            if (!is_tank && !long_sleeve) {
                /* Short-sleeve upper arm (cloth) + smooth bare forearm (skin) */
                float ax_sl = eng_lerpf(ax_sh, ax_el, 0.58f);
                float y_sl  = eng_lerpf(y_sh, y_el, 0.58f);
                float z_sl  = eng_lerpf(z_sh, z_el, 0.58f);
                loft_ring_t up_arm[4] = {
                    {eng_v3(ax_sl, y_sl, z_sl),                                       arm_r * 1.02f,  arm_r * 1.00f,  b_ua, b_ua, 1.0f, sl_v, sleeve_c, 0.10f},
                    {eng_v3(eng_lerpf(ax_sh, ax_el, 0.25f), eng_lerpf(y_sh, y_el, 0.25f), z_sh), delt_r, delt_r * 0.96f, b_ua, b_ua, 1.0f, sl_v, sleeve_c, 0.12f},
                    {eng_v3(ax_sh, y_sh + arm_r * 0.12f, z_sh),                       delt_r * 1.02f, delt_r * 0.96f, b_sh, b_ua, 0.5f, sl_v, sleeve_c, 0.10f},
                    {eng_v3(ax_sh - dir * arm_r * 0.42f, y_sh + arm_r * 0.72f, z_sh), arm_r * 0.52f,  arm_r * 0.52f,  b_sh, HB_CHEST, 0.6f, sl_v, sleeve_c, 0.05f}
                };
                append_lofted_tube(&ctx, up_arm, 4, sl_u0, sl_u1, true, true);
                loft_ring_t lo_arm[3] = {
                    {eng_v3(ax_wr, y_wr, z_wr), arm_r * 0.68f, arm_r * 0.66f, b_fa, b_ha, 0.8f, fo_v, fore_c, 0.08f},
                    {eng_v3(ax_el, y_el, z_el), arm_r * 0.86f, arm_r * 0.84f, b_ua, b_fa, 0.5f, fo_v, fore_c, 0.08f},
                    {eng_v3(ax_sl, y_sl + 0.02f * s_sc, z_sl), arm_r * 0.92f, arm_r * 0.90f, b_ua, b_ua, 1.0f, fo_v, fore_c, 0.08f}
                };
                append_lofted_tube(&ctx, lo_arm, 3, fo_u0, fo_u1, true, true);
            } else {
                /* Full continuous 5-ring arm with rounded deltoid dome tucked into collarbone */
                loft_ring_t ar[5] = {
                    {eng_v3(ax_wr, y_wr, z_wr),                                       arm_r * 0.70f,  arm_r * 0.68f,  b_fa, b_ha, 0.8f, sl_v, sleeve_c, 0.08f},
                    {eng_v3(ax_el, y_el, z_el),                                       arm_r * 0.88f,  arm_r * 0.86f,  b_ua, b_fa, 0.5f, sl_v, sleeve_c, 0.10f},
                    {eng_v3(eng_lerpf(ax_sh, ax_el, 0.45f), eng_lerpf(y_sh, y_el, 0.45f), eng_lerpf(z_sh, z_el, 0.45f)), delt_r, delt_r * 0.96f, b_ua, b_ua, 1.0f, sl_v, sleeve_c, 0.12f},
                    {eng_v3(ax_sh, y_sh + arm_r * 0.12f, z_sh),                       delt_r * 1.02f, delt_r * 0.96f, b_sh, b_ua, 0.5f, sl_v, sleeve_c, 0.10f},
                    {eng_v3(ax_sh - dir * arm_r * 0.42f, y_sh + arm_r * 0.72f, z_sh), arm_r * 0.52f,  arm_r * 0.52f,  b_sh, HB_CHEST, 0.6f, sl_v, sleeve_c, 0.05f}
                };
                append_lofted_tube(&ctx, ar, 5, sl_u0, sl_u1, true, true);
            }
        } else {
            /* Segmented PS1 or Ball-Jointed Mannequin arm along natural A-pose */
            float gap = (st->joint_mode == HJOINT_BALL) ? arm_r * 0.48f : 0.0f;
            loft_ring_t ua[2] = {
                {eng_v3(ax_el, y_el + gap, z_el), arm_r * 0.86f, arm_r * 0.86f, b_ua, b_ua, 1.0f, sl_v, sleeve_c, 0.1f},
                {eng_v3(ax_sh, y_sh - gap, z_sh), arm_r * 1.04f, arm_r * 1.00f, b_ua, b_ua, 1.0f, sl_v, sleeve_c, 0.12f}
            };
            loft_ring_t fa[2] = {
                {eng_v3(ax_wr, y_wr + gap, z_wr), arm_r * 0.70f, arm_r * 0.68f, b_fa, b_fa, 1.0f, fo_v, fore_c, 0.1f},
                {eng_v3(ax_el, y_el - gap, z_el), arm_r * 0.84f, arm_r * 0.82f, b_fa, b_fa, 1.0f, fo_v, fore_c, 0.1f}
            };
            append_lofted_tube(&ctx, ua, 2, sl_u0, sl_u1, true, true);
            append_lofted_tube(&ctx, fa, 2, fo_u0, fo_u1, true, true);
            if (st->joint_mode == HJOINT_BALL) {
                append_skinned_prim_sphere(&ctx, eng_v3(ax_sh, y_sh, z_sh), arm_r * 0.96f, 6, 8, brass, b_sh, 0.96f, 0.96f);
                append_skinned_prim_sphere(&ctx, eng_v3(ax_el, y_el, z_el), arm_r * 0.86f, 6, 8, brass, b_fa, 0.96f, 0.96f);
            }
        }
        /* Sculpted rounded hand/gauntlet in true skin_raw (or gauntlet accent_rgb) */
        float hs = arm_r * 1.08f * st->hand_mult * a_hand;
        eng_vec4_t hand_c = (strcmp(dna.top, "armor_cuirass") == 0 || strcmp(dna.top, "eva_suit") == 0) ? acc_vc : skin_raw;
        loft_ring_t hd_r[3] = {
            {eng_v3(ax_wr, y_wr - hs * 1.48f, z_wr - hs * 0.10f), hs * 0.38f, hs * 0.44f, b_ha, b_ha, 1.0f, 0.96f, hand_c, 0.1f},
            {eng_v3(ax_wr, y_wr - hs * 0.72f, z_wr - hs * 0.06f), hs * 0.56f, hs * 0.68f, b_ha, b_ha, 1.0f, 0.96f, hand_c, 0.15f},
            {eng_v3(ax_wr, y_wr + hs * 0.06f, z_wr),              hs * 0.46f, hs * 0.50f, b_ha, b_fa, 0.7f, 0.96f, hand_c, 0.1f}
        };
        append_lofted_tube(&ctx, hd_r, 3, 0.96f, 0.96f, true, true);
    }

    /* 7. Left & Right Legs (hip -> thigh -> knee -> calf -> ankle -> shaped boot/shoe) */
    bool shorts = strcmp(dna.bottom, "shorts") == 0 || strcmp(dna.bottom, "skirt_short") == 0;
    for (int s = 0; s < 2; s++) {
        float lx = (s == 0 ? -1.0f : 1.0f) * hip_x;
        uint8_t b_hp = (s == 0) ? HB_HIP_L   : HB_HIP_R;
        uint8_t b_kn = (s == 0) ? HB_KNEE_L  : HB_KNEE_R;
        uint8_t b_ak = (s == 0) ? HB_ANKLE_L : HB_ANKLE_R;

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
            if (shorts && !is_bikini_bot) {
                /* Shorts upper thigh (bottom cloth) + bare lower leg (skin) */
                loft_ring_t th[2] = {
                    {eng_v3(lx, y_kn + leg_seg * 0.25f, 0), eng_lerpf(calf_r, thigh_r, 0.68f), eng_lerpf(calf_r, thigh_r, 0.68f), b_hp, b_hp, 1.0f, tv_lo, bot_vc, 0.12f},
                    {eng_v3(lx * 0.94f, y_hips - torso_h * 0.02f, 0), top_tr, top_tr, b_hp, HB_HIPS, 0.75f, tv_hi, bot_vc, 0.12f}
                };
                loft_ring_t cf[3] = {
                    {eng_v3(lx, y_ak, 0), calf_r * 0.78f, calf_r * 0.80f, b_kn, b_ak, 0.8f, cv, calf_c, 0.08f},
                    {eng_v3(lx, eng_lerpf(y_ak, y_kn, 0.58f), 0.01f * s_sc), calf_r * 1.08f, calf_r * 1.10f, b_kn, b_kn, 1.0f, cv, calf_c, 0.10f},
                    {eng_v3(lx, y_kn + leg_seg * 0.28f, 0), eng_lerpf(calf_r, thigh_r, 0.52f), eng_lerpf(calf_r, thigh_r, 0.52f), b_hp, b_kn, 0.5f, cv, calf_c, 0.10f}
                };
                append_lofted_tube(&ctx, th, 2, bu0, bu1, true, true);
                append_lofted_tube(&ctx, cf, 3, cu0, cu1, true, true);
            } else {
                loft_ring_t lg[4] = {
                    {eng_v3(lx, y_ak, 0), calf_r * 0.78f, calf_r * 0.80f, b_kn, b_ak, 0.8f, cv, calf_c, 0.10f},
                    {eng_v3(lx, eng_lerpf(y_ak, y_kn, 0.58f), 0.01f * s_sc), calf_r * 1.08f, calf_r * 1.10f, b_kn, b_kn, 1.0f, cv, calf_c, 0.12f},
                    {eng_v3(lx, y_kn, 0), eng_lerpf(calf_r, thigh_r, 0.45f), eng_lerpf(calf_r, thigh_r, 0.45f), b_hp, b_kn, 0.5f, tv_lo, thigh_c, 0.12f},
                    {eng_v3(lx * 0.94f, y_hips - torso_h * 0.02f, 0), top_tr, top_tr, b_hp, HB_HIPS, 0.75f, tv_hi, thigh_c, 0.12f}
                };
                append_lofted_tube(&ctx, lg, 4, bu0, bu1, true, true);
            }
        } else {
            float gap = (st->joint_mode == HJOINT_BALL) ? calf_r * 0.52f : 0.0f;
            loft_ring_t th[2] = {
                {eng_v3(lx, y_kn + gap, 0), thigh_r * 0.82f, thigh_r * 0.82f, b_hp, b_hp, 1.0f, tv_lo, thigh_c, 0.1f},
                {eng_v3(lx, y_hips - gap, 0), thigh_r * 1.06f, thigh_r * 1.06f, b_hp, b_hp, 1.0f, tv_hi, thigh_c, 0.15f}
            };
            loft_ring_t cf[2] = {
                {eng_v3(lx, y_ak + gap, 0), calf_r * 0.80f, calf_r * 0.82f, b_kn, b_kn, 1.0f, cv, calf_c, 0.1f},
                {eng_v3(lx, y_kn - gap, 0), calf_r * 1.04f, calf_r * 1.04f, b_kn, b_kn, 1.0f, cv, calf_c, 0.1f}
            };
            append_lofted_tube(&ctx, th, 2, bu0, bu1, true, true);
            append_lofted_tube(&ctx, cf, 2, cu0, cu1, true, true);
            if (st->joint_mode == HJOINT_BALL) {
                append_skinned_prim_sphere(&ctx, eng_v3(lx, y_hips, 0), thigh_r * 0.90f, 6, 8, brass, b_hp, 0.96f, 0.96f);
                append_skinned_prim_sphere(&ctx, eng_v3(lx, y_kn, 0),   calf_r * 0.96f, 6, 8, brass, b_kn, 0.96f, 0.96f);
            }
        }
        /* Rounded Boot / Shoe / Barefoot pointing forward along -Z */
        eng_vec4_t fc = (strcmp(dna.shoes, "barefoot") == 0) ? skin_raw
                      : (strcmp(dna.shoes, "sabatons") == 0 ? (is_mannequin ? shoe_vc : (eng_vec4_t){0.64f, 0.68f, 0.74f, 1.0f}) : shoe_vc);
        float fw = calf_r * 0.95f * st->foot_mult;
        float fh = 0.088f * s_sc * (strcmp(dna.shoes, "tall_boots") == 0 ? 1.48f : 1.0f);
        float fl = 0.115f * s_sc * st->foot_mult;
        loft_ring_t ft[3] = {
            {eng_v3(lx, plinth_h,               -fl * 0.44f), fw * 1.04f, fl * 1.08f, b_ak, b_ak, 1.0f, 0.96f, fc, 0.12f},
            {eng_v3(lx, plinth_h + fh * 0.58f,  -fl * 0.36f), fw * 0.96f, fl * 0.98f, b_ak, b_ak, 1.0f, 0.96f, fc, 0.10f},
            {eng_v3(lx, plinth_h + fh,          -fl * 0.06f), calf_r * 0.94f, calf_r * 0.94f, b_ak, b_kn, 0.7f, 0.96f, fc, 0.08f}
        };
        append_lofted_tube(&ctx, ft, 3, 0.96f, 0.96f, true, true);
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

    /* 9. Sculpted 3D Facial Features (appended right before outline so fine eyes/lips use micro-extrusion) */
    size_t face_vstart = out->mesh.vert_count;
    append_face_features(&ctx, &dna, head_ctr, head_r, c_amp);

    /* 10. Optional Single-Pass Skinned Inverted-Hull Ink Outline */
    float out_m = (dna.outline == 1) ? (st->outline_m > 0.001f ? st->outline_m : 0.009f)
                                     : ((dna.outline == 0) ? 0.0f : st->outline_m);
    if (out_m > 0.0005f) append_inverted_hull_outline(&out->mesh, out_m, face_vstart);

    /* 11. Synthesize Procedural Albedo + Normal/Roughness Atlas (scaled by detail tier: 1x / 2x / 4x) */
    if (use_atlas) {
        int asz = (st->atlas_size > 0 ? st->atlas_size : 128) * (1 << det);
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

void eng_human_asset_free(eng_human_asset_t *asset) {
    if (!asset) return;
    eng_mesh_data_free(&asset->mesh);
    free(asset->albedo_rgba);
    free(asset->pbr_rgba);
    asset->albedo_rgba = NULL;
    asset->pbr_rgba = NULL;
}
