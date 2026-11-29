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
    {"realistic_lowres",   7.5f, 1.00f, 1.00f, 1.00f, 1.00f, 1.00f, 1.00f, 0.00f, 8, HJOINT_CONTINUOUS, HSHADE_SMOOTH,      true,  false, 128, 0.000f, false},
    {"caricature",         6.2f, 1.08f, 0.96f, 1.04f, 0.96f, 1.24f, 1.22f, 0.85f, 8, HJOINT_CONTINUOUS, HSHADE_SMOOTH,      true,  false, 128, 0.000f, false},
    {"ps1_retro",          7.0f, 1.02f, 1.00f, 1.00f, 1.04f, 1.06f, 1.08f, 0.08f, 6, HJOINT_SEGMENTED,  HSHADE_SMOOTH,      true,  true,   64, 0.000f, false},
    {"faceted_crystal",    7.2f, 1.04f, 0.94f, 0.98f, 0.96f, 1.02f, 1.04f, 0.05f, 5, HJOINT_CONTINUOUS, HSHADE_FLAT,        false, false,  64, 0.000f, false},
    {"heroic_comic",       8.2f, 1.28f, 0.84f, 0.96f, 1.14f, 1.28f, 1.24f, 0.25f, 8, HJOINT_CONTINUOUS, HSHADE_SMOOTH,      true,  false, 128, 0.000f, false},
    {"chibi_tactics",      2.8f, 0.92f, 1.10f, 1.12f, 1.16f, 1.32f, 1.38f, 0.20f, 8, HJOINT_CONTINUOUS, HSHADE_CEL,         true,  false, 128, 0.000f, false},
    {"noir_angular",       8.5f, 1.08f, 0.82f, 0.88f, 0.86f, 1.08f, 1.12f, 0.30f, 5, HJOINT_CONTINUOUS, HSHADE_CHIAROSCURO, false, false,  64, 0.007f, false},
    {"tabletop_mini",      5.6f, 1.16f, 1.06f, 1.08f, 1.22f, 1.34f, 1.32f, 0.22f, 7, HJOINT_CONTINUOUS, HSHADE_MINI_WASH,   false, false,  64, 0.000f, true },
    {"anime_cel",          7.0f, 0.94f, 0.88f, 0.96f, 0.90f, 1.00f, 1.05f, 0.12f, 8, HJOINT_CONTINUOUS, HSHADE_CEL,         true,  false, 128, 0.009f, false},
    {"wooden_mannequin",   7.5f, 1.00f, 0.94f, 0.98f, 0.94f, 1.00f, 1.00f, 0.00f, 8, HJOINT_BALL,       HSHADE_SMOOTH,      false, false,  64, 0.000f, false}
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

static void emit_quad(const hbuild_ctx_t *ctx,
                      eng_vec3_t p00, eng_vec3_t p01, eng_vec3_t p11, eng_vec3_t p10,
                      eng_vec3_t n00, eng_vec3_t n01, eng_vec3_t n11, eng_vec3_t n10,
                      float u0, float u1, float v0, float v1,
                      eng_vec4_t c00, eng_vec4_t c01, eng_vec4_t c11, eng_vec4_t c10,
                      uint8_t b0a, uint8_t b1a, float wa,
                      uint8_t b0b, uint8_t b1b, float wb) {
    if (ctx->shade_mode == HSHADE_FLAT) {
        /* Unwelded per-triangle flat normals with micro-facet luminance crispness */
        eng_vec3_t fn1 = eng_v3_norm(eng_v3_cross(eng_v3_sub(p01, p00), eng_v3_sub(p10, p00)));
        eng_vec3_t fn2 = eng_v3_norm(eng_v3_cross(eng_v3_sub(p11, p01), eng_v3_sub(p10, p01)));
        eng_vec4_t f1 = shade_col(ctx, c00, p00, fn1, 0.96f);
        eng_vec4_t f2 = shade_col(ctx, c01, p01, fn2, 1.04f);
        uint32_t i0 = hmesh_push_v(ctx->md, p00, fn1, u0, v0, f1, b0a, b1a, wa);
        uint32_t i1 = hmesh_push_v(ctx->md, p01, fn1, u0, v1, f1, b0b, b1b, wb);
        uint32_t i2 = hmesh_push_v(ctx->md, p10, fn1, u1, v0, f1, b0a, b1a, wa);
        hmesh_push_tri(ctx->md, i0, i1, i2);
        uint32_t j0 = hmesh_push_v(ctx->md, p01, fn2, u0, v1, f2, b0b, b1b, wb);
        uint32_t j1 = hmesh_push_v(ctx->md, p11, fn2, u1, v1, f2, b0b, b1b, wb);
        uint32_t j2 = hmesh_push_v(ctx->md, p10, fn2, u1, v0, f2, b0a, b1a, wa);
        hmesh_push_tri(ctx->md, j0, j1, j2);
    } else {
        uint32_t a = hmesh_push_v(ctx->md, p00, n00, u0, v0, shade_col(ctx, c00, p00, n00, 1.0f), b0a, b1a, wa);
        uint32_t b = hmesh_push_v(ctx->md, p01, n01, u0, v1, shade_col(ctx, c01, p01, n01, 1.0f), b0b, b1b, wb);
        uint32_t c = hmesh_push_v(ctx->md, p11, n11, u1, v1, shade_col(ctx, c11, p11, n11, 1.0f), b0b, b1b, wb);
        uint32_t d = hmesh_push_v(ctx->md, p10, n10, u1, v0, shade_col(ctx, c10, p10, n10, 1.0f), b0a, b1a, wa);
        hmesh_push_tri(ctx->md, a, b, d);
        hmesh_push_tri(ctx->md, b, c, d);
    }
}

/* Sweep parametric superellipse rings vertically (+Y) with -Z as front (u_norm=0.5). */
static void append_lofted_tube(const hbuild_ctx_t *ctx, const loft_ring_t *rings, int count,
                               float u_lo, float u_hi, bool cap_bot, bool cap_top) {
    if (count < 2) return;
    int sl = ctx->slices < 4 ? 4 : (ctx->slices > 12 ? 12 : ctx->slices);
    for (int r = 0; r < count - 1; r++) {
        const loft_ring_t *r0 = &rings[r];
        const loft_ring_t *r1 = &rings[r + 1];
        for (int i = 0; i < sl; i++) {
            float t0 = (float)i / (float)sl;
            float t1 = (float)(i + 1) / (float)sl;
            float a0 = (t0 - 0.5f) * 2.0f * ENG_HUMAN_PI;
            float a1 = (t1 - 0.5f) * 2.0f * ENG_HUMAN_PI;
            float s0 = sinf(a0), c0 = -cosf(a0);
            float s1 = sinf(a1), c1 = -cosf(a1);
            float sq0 = 1.0f + r0->squircle * 0.14f * fabsf(s0 * c0);
            float sq1 = 1.0f + r1->squircle * 0.14f * fabsf(s1 * c1);

            eng_vec3_t p00 = eng_v3(r0->center.x + s0 * r0->rx * sq0, r0->center.y, r0->center.z + c0 * r0->rz * sq0);
            eng_vec3_t p10 = eng_v3(r0->center.x + s1 * r0->rx * sq0, r0->center.y, r0->center.z + c1 * r0->rz * sq0);
            eng_vec3_t p01 = eng_v3(r1->center.x + s0 * r1->rx * sq1, r1->center.y, r1->center.z + c0 * r1->rz * sq1);
            eng_vec3_t p11 = eng_v3(r1->center.x + s1 * r1->rx * sq1, r1->center.y, r1->center.z + c1 * r1->rz * sq1);

            eng_vec3_t n0 = eng_v3_norm(eng_v3(s0 / fmaxf(r0->rx, 0.01f), 0.0f, c0 / fmaxf(r0->rz, 0.01f)));
            eng_vec3_t n1 = eng_v3_norm(eng_v3(s1 / fmaxf(r0->rx, 0.01f), 0.0f, c1 / fmaxf(r0->rz, 0.01f)));
            float u0 = eng_lerpf(u_lo, u_hi, t0);
            float u1 = eng_lerpf(u_lo, u_hi, t1);
            emit_quad(ctx, p00, p01, p11, p10, n0, n0, n1, n1,
                      u0, u1, r0->uv_v, r1->uv_v,
                      r0->color, r1->color, r1->color, r0->color,
                      r0->b0, r0->b1, r0->w0, r1->b0, r1->b1, r1->w0);
        }
    }
    if (cap_bot) {
        const loft_ring_t *rb = &rings[0];
        eng_vec4_t cc = shade_col(ctx, rb->color, rb->center, eng_v3(0, -1, 0), 0.85f);
        uint32_t ctr = hmesh_push_v(ctx->md, rb->center, eng_v3(0, -1, 0), u_lo, rb->uv_v, cc, rb->b0, rb->b1, rb->w0);
        for (int i = 0; i < sl; i++) {
            float a0 = ((float)i / (float)sl - 0.5f) * 2.0f * ENG_HUMAN_PI;
            float a1 = ((float)(i + 1) / (float)sl - 0.5f) * 2.0f * ENG_HUMAN_PI;
            eng_vec3_t p0 = eng_v3(rb->center.x + sinf(a0) * rb->rx, rb->center.y, rb->center.z - cosf(a0) * rb->rz);
            eng_vec3_t p1 = eng_v3(rb->center.x + sinf(a1) * rb->rx, rb->center.y, rb->center.z - cosf(a1) * rb->rz);
            uint32_t v0 = hmesh_push_v(ctx->md, p0, eng_v3(0, -1, 0), u_lo, rb->uv_v, cc, rb->b0, rb->b1, rb->w0);
            uint32_t v1 = hmesh_push_v(ctx->md, p1, eng_v3(0, -1, 0), u_hi, rb->uv_v, cc, rb->b0, rb->b1, rb->w0);
            hmesh_push_tri(ctx->md, ctr, v0, v1);
        }
    }
    if (cap_top) {
        const loft_ring_t *rt = &rings[count - 1];
        eng_vec4_t cc = shade_col(ctx, rt->color, rt->center, eng_v3(0, 1, 0), 1.04f);
        uint32_t ctr = hmesh_push_v(ctx->md, rt->center, eng_v3(0, 1, 0), u_lo, rt->uv_v, cc, rt->b0, rt->b1, rt->w0);
        for (int i = 0; i < sl; i++) {
            float a0 = ((float)i / (float)sl - 0.5f) * 2.0f * ENG_HUMAN_PI;
            float a1 = ((float)(i + 1) / (float)sl - 0.5f) * 2.0f * ENG_HUMAN_PI;
            eng_vec3_t p0 = eng_v3(rt->center.x + sinf(a0) * rt->rx, rt->center.y, rt->center.z - cosf(a0) * rt->rz);
            eng_vec3_t p1 = eng_v3(rt->center.x + sinf(a1) * rt->rx, rt->center.y, rt->center.z - cosf(a1) * rt->rz);
            uint32_t v0 = hmesh_push_v(ctx->md, p0, eng_v3(0, 1, 0), u_lo, rt->uv_v, cc, rt->b0, rt->b1, rt->w0);
            uint32_t v1 = hmesh_push_v(ctx->md, p1, eng_v3(0, 1, 0), u_hi, rt->uv_v, cc, rt->b0, rt->b1, rt->w0);
            hmesh_push_tri(ctx->md, ctr, v1, v0);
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

static void append_skinned_prim_sphere(const hbuild_ctx_t *ctx, eng_vec3_t ctr, float r,
                                       int rings, int sectors, eng_vec4_t col, uint8_t bone, float u, float v) {
    eng_mesh_data_t tmp;
    eng_mesh_data_init(&tmp);
    eng_mesh_append_sphere(&tmp, ctr, r, rings, sectors, col);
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
    float jaw_w = cr_w * eng_clampf(0.76f - 0.12f * fem + 0.14f * jaw + 0.12f * dna->fat, 0.45f, 1.18f);
    float chn_y = hc.y - hr * (1.02f + 0.16f * chin);
    float cheek_w = cr_w * eng_clampf(0.96f + 0.12f * cheek + 0.10f * dna->fat, 0.72f, 1.25f);

    /* 7 sculpted latitude rings from chin -> jaw -> mouth -> cheeks/eyes -> brow -> crown -> apex */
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
        jaw_w * (dna->style == ENG_HUMAN_ANIME_CEL ? 0.36f : 0.48f),
        jaw_w,
        cheek_w * 0.96f,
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

    int sl = ctx->slices < 6 ? 6 : ctx->slices;
    /* Face quadrant U spans [0.02 .. 0.48] so front (-Z, t=0.5) hits u=0.25 */
    loft_ring_t rings[7];
    for (int r = 0; r < 7; r++) {
        float fwd_shift = (r == 0) ? (-hr * (0.08f + 0.08f * chin))
                        : (r == 4 ? (-hr * (0.04f + 0.08f * fmaxf(brow, 0.0f))) : 0.0f);
        rings[r] = (loft_ring_t){
            .center = eng_v3(hc.x, ry[r], hc.z + fwd_shift),
            .rx = rx[r], .rz = rz[r],
            .b0 = (r <= 1) ? HB_JAW : HB_HEAD,
            .b1 = HB_HEAD,
            .w0 = (r == 0) ? 0.85f : (r == 1 ? 0.45f : 1.0f),
            .uv_v = ctx->use_atlas ? uv_v[r] : 0.96f,
            .color = skin_vcol,
            .squircle = (dna->style == ENG_HUMAN_NOIR_ANGULAR || dna->style == ENG_HUMAN_HEROIC_COMIC) ? 0.55f : 0.15f
        };
        /* Warm nose/cheek subsurface tint on caricature */
        if (dna->style == ENG_HUMAN_CARICATURE && r >= 2 && r <= 3) {
            rings[r].color.x = eng_clampf(rings[r].color.x * 1.06f, 0.0f, 1.0f);
            rings[r].color.y *= 0.94f;
            rings[r].color.z *= 0.92f;
        }
    }
    hbuild_ctx_t hctx = *ctx;
    hctx.slices = sl;
    append_lofted_tube(&hctx, rings, 7, ctx->use_atlas ? 0.02f : 0.96f, ctx->use_atlas ? 0.48f : 0.96f, true, true);

    /* Sculpted Nose Bridge & Tip protruding along -Z */
    float nose_proj = hr * eng_clampf(0.24f + 0.18f * nlen, 0.10f, 0.58f);
    float nose_w    = hr * eng_clampf(0.18f + 0.10f * nwid, 0.09f, 0.36f);
    float nose_h    = hr * eng_clampf(0.32f + 0.12f * nlen, 0.18f, 0.54f);
    eng_vec4_t nose_col = skin_vcol;
    if (c_amp > 0.45f) { nose_col.x = eng_clampf(nose_col.x * 1.08f, 0.0f, 1.0f); nose_col.y *= 0.86f; nose_col.z *= 0.84f; }
    append_skinned_prim_box(ctx,
                            eng_v3(hc.x, hc.y - hr * 0.04f, hc.z - cr_d * 0.96f - nose_proj * 0.42f),
                            eng_v3(nose_w, nose_h, nose_proj),
                            nose_col, HB_HEAD, 0.96f, 0.96f);

    /* Sculpted Ears (+/-X) */
    float ew = hr * eng_clampf(0.11f + 0.09f * ear_s, 0.06f, 0.28f);
    float eh = hr * eng_clampf(0.30f + 0.14f * ear_s, 0.18f, 0.52f);
    for (int s = 0; s < 2; s++) {
        float sx = (s == 0 ? -1.0f : 1.0f) * (cheek_w * 0.98f + ew * 0.35f);
        append_skinned_prim_box(ctx, eng_v3(hc.x + sx, hc.y - hr * 0.02f, hc.z + hr * 0.04f),
                                eng_v3(ew, eh, hr * 0.14f), skin_vcol, HB_HEAD, 0.96f, 0.96f);
    }

    /* Sculpted eyes & brow bar when vertex-color-only (no face texture) */
    if (!ctx->use_atlas) {
        eng_vec4_t eye_c = (dna->style == ENG_HUMAN_NOIR_ANGULAR)
                               ? (eng_vec4_t){0.08f, 0.08f, 0.10f, 1.0f}
                               : (eng_vec4_t){dna->eye_rgb.x * 0.5f, dna->eye_rgb.y * 0.5f, dna->eye_rgb.z * 0.5f, 1.0f};
        float es = hr * eng_clampf(0.10f + 0.04f * dna->eye_size, 0.06f, 0.18f);
        for (int s = 0; s < 2; s++) {
            float sx = (s == 0 ? -1.0f : 1.0f) * hr * 0.32f;
            append_skinned_prim_box(ctx, eng_v3(hc.x + sx, hc.y + hr * 0.10f, hc.z - cr_d * 0.93f),
                                    eng_v3(es * 1.4f, es * 0.85f, es * 0.6f), eye_c, HB_HEAD, 0.96f, 0.96f);
        }
        eng_vec4_t brow_c = {dna->hair_rgb.x, dna->hair_rgb.y, dna->hair_rgb.z, 1.0f};
        append_skinned_prim_box(ctx, eng_v3(hc.x, hc.y + hr * 0.28f, hc.z - cr_d * 0.95f),
                                eng_v3(hr * 0.98f, hr * (0.09f + 0.05f * fmaxf(brow, 0.0f)), hr * 0.14f),
                                brow_c, HB_HEAD, 0.96f, 0.96f);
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

    if (strcmp(h, "bald") != 0) {
        /* Base cranial hair cap */
        float cap_r = hr * (strcmp(h, "buzz") == 0 ? 1.01f : (strcmp(h, "curly_afro") == 0 ? 1.38f : 1.08f));
        if (strcmp(h, "curly_afro") == 0) {
            append_skinned_prim_sphere(ctx, eng_v3(hc.x, hc.y + hr * 0.34f, hc.z + hr * 0.12f), cap_r, 6, 8, hcol, HB_HEAD, hu, hv);
        } else if (strcmp(h, "mohawk") == 0) {
            append_skinned_prim_box(ctx, eng_v3(hc.x, hc.y + hr * 1.15f, hc.z + hr * 0.05f),
                                    eng_v3(hr * 0.34f, hr * 0.85f, hr * 1.75f), hcol, HB_HEAD, hu, hv);
        } else {
            append_skinned_prim_box(ctx, eng_v3(hc.x, hc.y + hr * 0.72f, hc.z + hr * 0.14f),
                                    eng_v3(cap_r * 1.82f, hr * 0.72f, cap_r * 1.88f), hcol, HB_HEAD, hu, hv);
        }

        if (strcmp(h, "bob") == 0 || strcmp(h, "shoulder_wave") == 0 || strcmp(h, "long_straight") == 0 || strcmp(h, "braids") == 0) {
            float drop = strcmp(h, "bob") == 0 ? hr * 1.45f : (strcmp(h, "shoulder_wave") == 0 ? hr * 2.1f : hr * 2.95f);
            float bw = strcmp(h, "braids") == 0 ? hr * 0.36f : hr * 0.42f;
            append_skinned_prim_box(ctx, eng_v3(hc.x, hc.y + hr * 0.45f - drop * 0.45f, hc.z + hr * 0.86f),
                                    eng_v3(hr * 1.65f, drop, hr * 0.42f), hcol, HB_HEAD, hu, hv);
            for (int s = 0; s < 2; s++) {
                float sx = (s == 0 ? -1.0f : 1.0f) * hr * 0.90f;
                append_skinned_prim_box(ctx, eng_v3(hc.x + sx, hc.y + hr * 0.35f - drop * 0.42f, hc.z + hr * 0.22f),
                                        eng_v3(bw, drop * 0.85f, hr * 0.65f), hcol, HB_HEAD, hu, hv);
            }
        } else if (strcmp(h, "ponytail") == 0) {
            append_skinned_prim_box(ctx, eng_v3(hc.x, hc.y - hr * 0.22f, hc.z + hr * 1.15f),
                                    eng_v3(hr * 0.48f, hr * 1.75f, hr * 0.46f), hcol, HB_HEAD, hu, hv);
        } else if (strcmp(h, "twin_tails") == 0) {
            for (int s = 0; s < 2; s++) {
                float sx = (s == 0 ? -1.0f : 1.0f) * hr * 1.08f;
                append_skinned_prim_box(ctx, eng_v3(hc.x + sx, hc.y - hr * 0.30f, hc.z + hr * 0.55f),
                                        eng_v3(hr * 0.40f, hr * 1.75f, hr * 0.40f), hcol, HB_HEAD, hu, hv);
            }
        } else if (strcmp(h, "bun") == 0) {
            append_skinned_prim_sphere(ctx, eng_v3(hc.x, hc.y + hr * 0.92f, hc.z + hr * 0.72f), hr * 0.48f, 5, 6, hcol, HB_HEAD, hu, hv);
        } else if (strcmp(h, "spiky_locks") == 0 || dna->style == ENG_HUMAN_ANIME_CEL) {
            for (int k = 0; k < 5; k++) {
                float ax = ((float)k - 2.0f) * hr * 0.46f;
                append_skinned_prim_box(ctx, eng_v3(hc.x + ax, hc.y + hr * (1.06f - fabsf(ax) * 0.25f), hc.z - hr * 0.28f + fabsf(ax) * 0.3f),
                                        eng_v3(hr * 0.34f, hr * 0.72f, hr * 0.52f), hcol, HB_HEAD, hu, hv);
            }
        } else if (strcmp(h, "side_part") == 0 || strcmp(h, "short_crop") == 0) {
            append_skinned_prim_box(ctx, eng_v3(hc.x + (strcmp(h, "side_part") == 0 ? hr * 0.22f : 0.0f), hc.y + hr * 0.88f, hc.z - hr * 0.16f),
                                    eng_v3(hr * 1.55f, hr * 0.36f, hr * 1.20f), hcol, HB_HEAD, hu, hv);
        }
    }

    /* Facial Hair (6 styles) */
    const char *bd = dna->beard;
    if (strcmp(bd, "mustache") == 0 || strcmp(bd, "full_beard") == 0) {
        append_skinned_prim_box(ctx, eng_v3(hc.x, hc.y - hr * 0.34f, hc.z - hr * 0.98f),
                                eng_v3(hr * 0.96f, hr * 0.20f, hr * 0.24f), hcol, HB_HEAD, hu, hv);
    }
    if (strcmp(bd, "goatee") == 0) {
        append_skinned_prim_box(ctx, eng_v3(hc.x, hc.y - hr * 0.84f, hc.z - hr * 0.78f),
                                eng_v3(hr * 0.52f, hr * 0.52f, hr * 0.34f), hcol, HB_JAW, hu, hv);
    } else if (strcmp(bd, "full_beard") == 0) {
        append_skinned_prim_box(ctx, eng_v3(hc.x, hc.y - hr * 0.86f, hc.z - hr * 0.56f),
                                eng_v3(hr * 1.48f, hr * 0.95f, hr * 0.95f), hcol, HB_JAW, hu, hv);
    } else if (strcmp(bd, "mutton_chops") == 0) {
        for (int s = 0; s < 2; s++) {
            float sx = (s == 0 ? -1.0f : 1.0f) * hr * 0.78f;
            append_skinned_prim_box(ctx, eng_v3(hc.x + sx, hc.y - hr * 0.42f, hc.z - hr * 0.32f),
                                    eng_v3(hr * 0.34f, hr * 0.78f, hr * 0.65f), hcol, HB_JAW, hu, hv);
        }
    }

    /* Headwear (8 distinct hats/helmets/crowns) using white swatch UV (0.96, 0.96) */
    const char *ht = dna->hat;
    eng_vec4_t hat_col = {dna->accent_rgb.x, dna->accent_rgb.y, dna->accent_rgb.z, 1.0f};
    if (strcmp(ht, "crown") == 0) {
        eng_vec4_t gold = {0.95f, 0.78f, 0.22f, 1.0f};
        append_skinned_prim_box(ctx, eng_v3(hc.x, hc.y + hr * 1.12f, hc.z), eng_v3(hr * 1.95f, hr * 0.42f, hr * 1.95f), gold, HB_HEAD, 0.96f, 0.96f);
        for (int p = -1; p <= 1; p++) {
            append_skinned_prim_box(ctx, eng_v3(hc.x + (float)p * hr * 0.62f, hc.y + hr * 1.48f, hc.z - hr * 0.86f),
                                    eng_v3(hr * 0.22f, hr * 0.36f, hr * 0.20f), gold, HB_HEAD, 0.96f, 0.96f);
        }
    } else if (strcmp(ht, "helmet") == 0) {
        eng_vec4_t stl = {0.66f, 0.70f, 0.76f, 1.0f};
        append_skinned_prim_sphere(ctx, eng_v3(hc.x, hc.y + hr * 0.32f, hc.z), hr * 1.24f, 6, 8, stl, HB_HEAD, 0.96f, 0.96f);
        append_skinned_prim_box(ctx, eng_v3(hc.x, hc.y + hr * 0.16f, hc.z - hr * 1.12f), eng_v3(hr * 1.35f, hr * 0.34f, hr * 0.26f),
                                (eng_vec4_t){0.15f, 0.22f, 0.30f, 1.0f}, HB_HEAD, 0.96f, 0.96f);
    } else if (strcmp(ht, "fedora") == 0) {
        eng_vec4_t dk = {dna->bottom_rgb.x * 0.85f, dna->bottom_rgb.y * 0.85f, dna->bottom_rgb.z * 0.85f, 1.0f};
        append_skinned_prim_box(ctx, eng_v3(hc.x, hc.y + hr * 0.88f, hc.z - hr * 0.08f), eng_v3(hr * 2.95f, hr * 0.12f, hr * 3.05f), dk, HB_HEAD, 0.96f, 0.96f);
        append_skinned_prim_box(ctx, eng_v3(hc.x, hc.y + hr * 1.28f, hc.z), eng_v3(hr * 1.75f, hr * 0.72f, hr * 1.85f), dk, HB_HEAD, 0.96f, 0.96f);
    } else if (strcmp(ht, "wizard_hat") == 0) {
        append_skinned_prim_box(ctx, eng_v3(hc.x, hc.y + hr * 0.86f, hc.z), eng_v3(hr * 3.1f, hr * 0.12f, hr * 3.1f), hat_col, HB_HEAD, 0.96f, 0.96f);
        loft_ring_t cone[3] = {
            {eng_v3(hc.x, hc.y + hr * 0.92f, hc.z), hr * 0.95f, hr * 0.95f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.0f},
            {eng_v3(hc.x, hc.y + hr * 1.95f, hc.z + hr * 0.22f), hr * 0.42f, hr * 0.42f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.0f},
            {eng_v3(hc.x, hc.y + hr * 2.75f, hc.z + hr * 0.65f), hr * 0.06f, hr * 0.06f, HB_HEAD, HB_HEAD, 1.0f, 0.96f, hat_col, 0.0f}
        };
        append_lofted_tube(ctx, cone, 3, 0.96f, 0.96f, false, true);
    } else if (strcmp(ht, "cap") == 0 || strcmp(ht, "beanie") == 0 || strcmp(ht, "beret") == 0 || strcmp(ht, "hood") == 0) {
        append_skinned_prim_box(ctx, eng_v3(hc.x, hc.y + hr * 0.98f, hc.z + (strcmp(ht, "beret") == 0 ? hr * 0.18f : 0.0f)),
                                eng_v3(hr * 2.05f, hr * 0.56f, hr * 2.15f), hat_col, HB_HEAD, 0.96f, 0.96f);
        if (strcmp(ht, "cap") == 0) {
            append_skinned_prim_box(ctx, eng_v3(hc.x, hc.y + hr * 0.72f, hc.z - hr * 1.25f),
                                    eng_v3(hr * 1.55f, hr * 0.10f, hr * 0.85f), hat_col, HB_HEAD, 0.96f, 0.96f);
        }
    }

    /* Face accessories (glasses, monocle, eyepatch) */
    const char *ac = dna->accessory;
    if (strcmp(ac, "glasses") == 0 || strcmp(ac, "monocle") == 0 || strcmp(ac, "eyepatch") == 0) {
        eng_vec4_t fc = (strcmp(ac, "eyepatch") == 0) ? (eng_vec4_t){0.10f, 0.10f, 0.12f, 1.0f} : (eng_vec4_t){0.78f, 0.84f, 0.92f, 1.0f};
        int start = (strcmp(ac, "glasses") == 0) ? 0 : 1;
        for (int s = start; s < 2; s++) {
            float sx = (s == 0 ? -1.0f : 1.0f) * hr * 0.34f;
            append_skinned_prim_box(ctx, eng_v3(hc.x + sx, hc.y + hr * 0.10f, hc.z - hr * 1.02f),
                                    eng_v3(hr * 0.42f, hr * 0.26f, hr * 0.10f), fc, HB_HEAD, 0.96f, 0.96f);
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

    /* 1. Fill quadrants: TL=Face(skin), TR=Top(cloth), BL=Bottom(cloth), BR=Hair + white swatch */
    for (int y = 0; y < sz; y++) {
        for (int x = 0; x < sz; x++) {
            float u = ((float)x + 0.5f) / (float)sz;
            float v = ((float)y + 0.5f) / (float)sz;
            if (x < half && y < half) {
                /* Face skin + subtle nose/cheek warmth */
                float fx = (u - 0.25f) / 0.25f;
                float fy = (v - 0.25f) / 0.25f;
                float cheek = expf(-((fabsf(fx) - 0.34f) * (fabsf(fx) - 0.34f) + (fy - 0.12f) * (fy - 0.12f)) * 14.0f);
                float r = dna->skin_rgb.x + 0.08f * cheek;
                float g = dna->skin_rgb.y - 0.03f * cheek;
                float b = dna->skin_rgb.z - 0.03f * cheek;
                if (strcmp(dna->beard, "stubble") == 0 && fy > 0.30f && fabsf(fx) < 0.45f && ((x ^ y) & 1)) {
                    r *= 0.72f; g *= 0.72f; b *= 0.72f;
                }
                put_px(al, pb, sz, x, y, r, g, b, 0.0f, 0.0f, 0.62f);
            } else if (x >= half && y < half) {
                /* Upper garment woven cloth + subtle collar/button line */
                float weave = ((x + y) & 1) ? 1.03f : 0.96f;
                float seam = (fabsf(u - 0.75f) < 0.018f) ? 0.82f : 1.0f;
                float rough = (strcmp(dna->top, "armor_cuirass") == 0 || strcmp(dna->top, "eva_suit") == 0) ? 0.32f : 0.84f;
                put_px(al, pb, sz, x, y, dna->top_rgb.x * weave * seam, dna->top_rgb.y * weave * seam,
                       dna->top_rgb.z * weave * seam, ((x & 1) ? 0.06f : -0.06f), 0.0f, rough);
            } else if (x < half && y >= half) {
                /* Lower garment twill */
                float twill = (((x + y * 2) & 3) == 0) ? 0.93f : 1.02f;
                put_px(al, pb, sz, x, y, dna->bottom_rgb.x * twill, dna->bottom_rgb.y * twill,
                       dna->bottom_rgb.z * twill, 0.0f, ((y & 1) ? 0.05f : -0.05f), 0.86f);
            } else {
                /* Hair strands + bottom-right pure white swatch [0.90..1.0, 0.90..1.0] for vertex-colored parts */
                if (u >= 0.90f && v >= 0.90f) {
                    put_px(al, pb, sz, x, y, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.68f);
                } else {
                    float strand = 0.86f + 0.24f * (0.5f + 0.5f * sinf((float)x * 1.4f));
                    put_px(al, pb, sz, x, y, dna->hair_rgb.x * strand, dna->hair_rgb.y * strand,
                           dna->hair_rgb.z * strand, sinf((float)x) * 0.14f, 0.0f, 0.45f);
                }
            }
        }
    }

    /* 2. Paint crisp Eyes, Eyebrows & Mouth in Face quadrant (front -Z center at u=0.25, v=0.23) */
    int cx = sz / 4;
    int eye_y = (int)(sz * 0.22f);
    int eye_sep = (int)(sz * 0.034f);
    int ew = (int)(sz * (anime ? 0.024f : 0.019f) * (1.0f + 0.25f * dna->eye_size));
    int eh = (int)(sz * (anime ? 0.026f : 0.015f) * (1.0f + 0.25f * dna->eye_size));
    if (ew < 2) ew = 2;
    if (eh < 1) eh = 1;

    for (int s = -1; s <= 1; s += 2) {
        int ex = cx + s * eye_sep;
        for (int dy = -eh; dy <= eh; dy++) {
            for (int dx = -ew; dx <= ew; dx++) {
                float d2 = ((float)(dx * dx) / (float)(ew * ew + 1)) + ((float)(dy * dy) / (float)(eh * eh + 1));
                if (d2 > 1.0f) continue;
                float ir = sqrtf((float)(dx * dx + dy * dy));
                if (ir < (float)eh * 0.55f) {
                    put_px(al, pb, sz, ex + dx, eye_y + dy, 0.04f, 0.04f, 0.05f, 0.0f, 0.0f, 0.12f); /* pupil */
                } else if (ir < (float)eh * 0.92f) {
                    put_px(al, pb, sz, ex + dx, eye_y + dy, dna->eye_rgb.x, dna->eye_rgb.y, dna->eye_rgb.z, 0.0f, 0.0f, 0.16f); /* iris */
                } else {
                    put_px(al, pb, sz, ex + dx, eye_y + dy, 0.96f, 0.95f, 0.93f, 0.0f, 0.0f, 0.20f); /* sclera */
                }
            }
        }
        /* Specular eye catchlight */
        put_px(al, pb, sz, ex - 1, eye_y - 1, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.10f);
        /* Eyebrow angled by expression */
        int scowl = (strcmp(dna->expression, "scowl") == 0) ? 1 : ((strcmp(dna->expression, "surprised") == 0) ? -2 : 0);
        for (int dx = -ew; dx <= ew; dx++) {
            int tilt = (s * dx * scowl) / (ew + 1);
            int by = eye_y - eh - 2 - (strcmp(dna->expression, "surprised") == 0 ? 1 : 0) + tilt;
            put_px(al, pb, sz, ex + dx, by, dna->hair_rgb.x * 0.78f, dna->hair_rgb.y * 0.78f, dna->hair_rgb.z * 0.78f, 0.0f, 0.1f, 0.72f);
        }
    }

    /* Mouth shaped by expression */
    int my = (int)(sz * 0.34f);
    int mw = (int)(sz * 0.032f);
    bool smile = strcmp(dna->expression, "smile") == 0;
    bool smirk = strcmp(dna->expression, "smirk") == 0;
    bool scowl = strcmp(dna->expression, "scowl") == 0 || strcmp(dna->expression, "weary") == 0;
    for (int dx = -mw; dx <= mw; dx++) {
        float fn = (float)dx / (float)(mw + 1);
        int dy = smile ? (int)(-fn * fn * 2.2f)
               : (smirk ? (int)(fn * -1.8f)
               : (scowl ? (int)(fn * fn * 2.0f) : 0));
        put_px(al, pb, sz, cx + dx, my + dy, dna->skin_rgb.x * 0.72f + 0.14f, dna->skin_rgb.y * 0.52f, dna->skin_rgb.z * 0.52f, 0.0f, 0.0f, 0.42f);
    }
}

/* --------------------------------------------------------------------------
 * Single-Pass Skinned Inverted-Hull Ink Outline Shell (Zero Extra Draw Calls!)
 * -------------------------------------------------------------------------- */
static void append_inverted_hull_outline(eng_mesh_data_t *md, float thickness) {
    if (!md || thickness <= 0.0005f || md->vert_count == 0 || md->idx_count == 0) return;
    size_t orig_v = md->vert_count;
    size_t orig_i = md->idx_count;
    if (!hmesh_grow_verts(md, orig_v) || !hmesh_grow_idx(md, orig_i)) return;
    for (size_t i = 0; i < orig_v; i++) {
        eng_vertex_t vt = md->verts[i];
        vt.pos[0] += vt.norm[0] * thickness;
        vt.pos[1] += vt.norm[1] * thickness;
        vt.pos[2] += vt.norm[2] * thickness;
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
 * Master 10-Style Procedural Human Builder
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

    int b_sh_l = eng_skeleton_add_bone(sk, "shoulder_l", b_chest, eng_v3(-sh_hw * 0.65f, torso_h * 0.12f, 0.0f), eng_quat_identity(), eng_v3(1, 1, 1));
    int b_ar_l = eng_skeleton_add_bone(sk, "upper_arm_l", b_sh_l, eng_v3(-sh_hw * 0.35f, 0.0f, 0.0f), eng_quat_identity(), eng_v3(1, 1, 1));
    int b_fa_l = eng_skeleton_add_bone(sk, "forearm_l",  b_ar_l,  eng_v3(0.0f, -arm_len * 0.48f, 0.0f), eng_quat_identity(), eng_v3(1, 1, 1));
    int b_ha_l = eng_skeleton_add_bone(sk, "hand_l",     b_fa_l,  eng_v3(0.0f, -arm_len * 0.48f, 0.0f), eng_quat_identity(), eng_v3(1, 1, 1));

    int b_sh_r = eng_skeleton_add_bone(sk, "shoulder_r", b_chest, eng_v3( sh_hw * 0.65f, torso_h * 0.12f, 0.0f), eng_quat_identity(), eng_v3(1, 1, 1));
    int b_ar_r = eng_skeleton_add_bone(sk, "upper_arm_r", b_sh_r, eng_v3( sh_hw * 0.35f, 0.0f, 0.0f), eng_quat_identity(), eng_v3(1, 1, 1));
    int b_fa_r = eng_skeleton_add_bone(sk, "forearm_r",  b_ar_r,  eng_v3(0.0f, -arm_len * 0.48f, 0.0f), eng_quat_identity(), eng_v3(1, 1, 1));
    int b_ha_r = eng_skeleton_add_bone(sk, "hand_r",     b_fa_r,  eng_v3(0.0f, -arm_len * 0.48f, 0.0f), eng_quat_identity(), eng_v3(1, 1, 1));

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
        dna.skin_rgb = eng_v3(0.78f, 0.62f, 0.44f);
        dna.top_rgb  = eng_v3(0.72f, 0.55f, 0.37f);
        dna.bottom_rgb = eng_v3(0.66f, 0.50f, 0.34f);
    }

    eng_vec4_t skin_vc = use_atlas ? (eng_vec4_t){1, 1, 1, 1} : (eng_vec4_t){dna.skin_rgb.x, dna.skin_rgb.y, dna.skin_rgb.z, 1.0f};
    eng_vec4_t top_vc  = use_atlas ? (eng_vec4_t){1, 1, 1, 1} : (eng_vec4_t){dna.top_rgb.x, dna.top_rgb.y, dna.top_rgb.z, 1.0f};
    eng_vec4_t bot_vc  = use_atlas ? (eng_vec4_t){1, 1, 1, 1} : (eng_vec4_t){dna.bottom_rgb.x, dna.bottom_rgb.y, dna.bottom_rgb.z, 1.0f};
    eng_vec4_t acc_vc  = {dna.accent_rgb.x, dna.accent_rgb.y, dna.accent_rgb.z, 1.0f};
    eng_vec4_t shoe_vc = {dna.shoe_rgb.x, dna.shoe_rgb.y, dna.shoe_rgb.z, 1.0f};
    eng_vec4_t brass   = {0.86f, 0.72f, 0.30f, 1.0f};

    hbuild_ctx_t ctx = {
        .md = &out->mesh,
        .slices = st->slices,
        .shade_mode = st->shade_mode,
        .use_atlas = use_atlas,
        .total_h = base_h + plinth_h
    };

    /* 4. Loft Anatomical Torso + Conformant Top Garment (hips -> waist -> ribcage -> chest/bust -> shoulders -> neck) */
    bool is_dress = strcmp(dna.top, "dress") == 0 || strcmp(dna.top, "robe") == 0;
    bool is_coat  = strcmp(dna.top, "trenchcoat") == 0 || strcmp(dna.top, "jacket") == 0 || strcmp(dna.top, "hoodie") == 0;
    bool is_tank  = strcmp(dna.top, "tank_top") == 0 || strcmp(dna.top, "vest") == 0;
    float cloth_pad = (strcmp(dna.top, "armor_cuirass") == 0 || strcmp(dna.top, "eva_suit") == 0) ? 0.022f : (is_coat ? 0.018f : 0.008f);
    float belly_z = -(0.068f * fat + 0.045f * a_belly * c_amp) * s_sc;
    float bust_z  = -(0.036f * fem + 0.016f * musc) * s_sc;

    loft_ring_t torso[6] = {
        {eng_v3(0, y_hips - torso_h * 0.08f, 0),                   hip_rx + cloth_pad * 0.5f,   hip_rz + cloth_pad * 0.5f,   HB_HIPS,  HB_HIPS,  1.0f, use_atlas ? 0.46f : 0.96f, is_dress ? top_vc : bot_vc, 0.25f},
        {eng_v3(0, y_hips + torso_h * 0.14f, belly_z * 0.65f),     waist_rx + cloth_pad,        waist_rz + cloth_pad,        HB_HIPS,  HB_SPINE, 0.5f, use_atlas ? 0.38f : 0.96f, top_vc, 0.20f},
        {eng_v3(0, y_hips + torso_h * 0.38f, belly_z),             eng_lerpf(waist_rx, chest_rx, 0.45f) + cloth_pad, eng_lerpf(waist_rz, chest_rz, 0.45f) + cloth_pad, HB_SPINE, HB_CHEST, 0.6f, use_atlas ? 0.28f : 0.96f, top_vc, 0.22f},
        {eng_v3(0, y_hips + torso_h * 0.68f, slouch_z * 0.6f + bust_z), chest_rx + cloth_pad,   chest_rz + cloth_pad + 0.022f * fem * s_sc, HB_CHEST, HB_CHEST, 1.0f, use_atlas ? 0.16f : 0.96f, top_vc, 0.35f},
        {eng_v3(0, y_hips + torso_h * 0.94f, slouch_z),            sh_hw * 0.96f + cloth_pad,   chest_rz * 0.78f + cloth_pad, HB_CHEST, HB_NECK, 0.85f, use_atlas ? 0.06f : 0.96f, top_vc, 0.45f},
        {eng_v3(0, y_neck, slouch_z),                              head_r * 0.46f,              head_r * 0.44f,              HB_NECK,  HB_CHEST, 0.7f, use_atlas ? 0.03f : 0.96f, top_vc, 0.10f}
    };
    append_lofted_tube(&ctx, torso, 6, use_atlas ? 0.52f : 0.96f, use_atlas ? 0.96f : 0.96f, true, true);

    /* Conformant lofted belt band around waist/belly + optional skirt / coat hem / cape / scarf / backpack */
    loft_ring_t belt_r[2] = {
        {eng_v3(0, y_hips + torso_h * 0.05f, belly_z * 0.55f), waist_rx + cloth_pad + 0.012f * s_sc, waist_rz + cloth_pad + 0.012f * s_sc, HB_HIPS, HB_SPINE, 0.7f, 0.96f, acc_vc, 0.20f},
        {eng_v3(0, y_hips + torso_h * 0.14f, belly_z * 0.65f), waist_rx + cloth_pad + 0.012f * s_sc, waist_rz + cloth_pad + 0.012f * s_sc, HB_HIPS, HB_SPINE, 0.5f, 0.96f, acc_vc, 0.20f}
    };
    append_lofted_tube(&ctx, belt_r, 2, 0.96f, 0.96f, false, false);

    bool has_skirt = is_dress || strcmp(dna.bottom, "skirt_short") == 0 || strcmp(dna.bottom, "skirt_long") == 0;
    if (has_skirt || strcmp(dna.top, "trenchcoat") == 0) {
        float sk_bot_y = (strcmp(dna.bottom, "skirt_long") == 0 || strcmp(dna.top, "robe") == 0)
                             ? (plinth_h + leg_h * 0.16f)
                             : (plinth_h + leg_h * 0.54f);
        eng_vec4_t sk_col = (is_dress || strcmp(dna.top, "trenchcoat") == 0) ? top_vc : bot_vc;
        loft_ring_t sk_r[2] = {
            {eng_v3(0, sk_bot_y, 0), (hip_rx + 0.09f * s_sc), (hip_rz + 0.08f * s_sc), HB_HIPS, HB_HIPS, 1.0f, use_atlas ? 0.92f : 0.96f, sk_col, 0.15f},
            {eng_v3(0, y_hips + torso_h * 0.06f, 0), hip_rx + cloth_pad * 0.8f, hip_rz + cloth_pad * 0.8f, HB_HIPS, HB_HIPS, 1.0f, use_atlas ? 0.56f : 0.96f, sk_col, 0.15f}
        };
        append_lofted_tube(&ctx, sk_r, 2, use_atlas ? (is_dress ? 0.52f : 0.02f) : 0.96f,
                           use_atlas ? (is_dress ? 0.96f : 0.48f) : 0.96f, false, false);
    }
    if (strcmp(dna.accessory, "cape") == 0) {
        append_skinned_prim_box(&ctx, eng_v3(0, y_hips + torso_h * 0.25f, chest_rz + 0.06f * s_sc),
                                eng_v3(sh_hw * 1.95f, torso_h * 1.35f, 0.035f * s_sc), acc_vc, HB_CHEST, 0.96f, 0.96f);
    } else if (strcmp(dna.accessory, "scarf") == 0) {
        append_skinned_prim_box(&ctx, eng_v3(0, y_neck + neck_h * 0.15f, slouch_z),
                                eng_v3(head_r * 1.45f, neck_h * 0.85f, head_r * 1.35f), acc_vc, HB_NECK, 0.96f, 0.96f);
    } else if (strcmp(dna.accessory, "backpack") == 0) {
        append_skinned_prim_box(&ctx, eng_v3(0, y_spine + torso_h * 0.12f, chest_rz + 0.10f * s_sc),
                                eng_v3(chest_rx * 1.35f, torso_h * 0.58f, 0.16f * s_sc), acc_vc, HB_CHEST, 0.96f, 0.96f);
    }

    /* 5. Neck + Sculpted Head + Hair + Beard + Hat */
    loft_ring_t neck_r[2] = {
        {eng_v3(0, y_neck - 0.02f * s_sc, slouch_z), head_r * (0.44f + 0.08f * fat), head_r * (0.42f + 0.08f * fat), HB_NECK, HB_CHEST, 0.6f, use_atlas ? 0.46f : 0.96f, skin_vc, 0.0f},
        {eng_v3(0, y_neck + neck_h, slouch_z),       head_r * (0.39f + 0.06f * fat), head_r * (0.39f + 0.06f * fat), HB_NECK, HB_HEAD,  0.5f, use_atlas ? 0.44f : 0.96f, skin_vc, 0.0f}
    };
    append_lofted_tube(&ctx, neck_r, 2, use_atlas ? 0.18f : 0.96f, use_atlas ? 0.32f : 0.96f, false, false);
    if (st->joint_mode == HJOINT_BALL) {
        append_skinned_prim_sphere(&ctx, eng_v3(0, y_neck + neck_h * 0.5f, slouch_z), head_r * 0.38f, 5, 6, brass, HB_NECK, 0.96f, 0.96f);
    }

    eng_vec3_t head_ctr = eng_v3(0.0f, y_head, slouch_z);
    append_sculpted_head(&ctx, &dna, head_ctr, head_r, c_amp, skin_vc);
    append_hair_beard_hat(&ctx, &dna, head_ctr, head_r);

    /* 6. Left & Right Arms (shoulder -> upper arm -> elbow -> forearm -> wrist -> sculpted hand) */
    for (int s = 0; s < 2; s++) {
        float dir = (s == 0) ? -1.0f : 1.0f;
        uint8_t b_sh = (s == 0) ? HB_SHOULDER_L : HB_SHOULDER_R;
        uint8_t b_ua = (s == 0) ? HB_ARM_L      : HB_ARM_R;
        uint8_t b_fa = (s == 0) ? HB_FOREARM_L  : HB_FOREARM_R;
        uint8_t b_ha = (s == 0) ? HB_HAND_L     : HB_HAND_R;

        float ax = dir * (sh_hw + arm_r * 0.55f);
        float y_sh = y_chest + torso_h * 0.12f;
        float y_el = y_sh - arm_len * 0.48f;
        float y_wr = y_el - arm_len * 0.48f;
        eng_vec4_t sleeve_c = is_tank ? skin_vc : top_vc;
        float sl_u0 = use_atlas ? (is_tank ? 0.10f : 0.54f) : 0.96f;
        float sl_u1 = use_atlas ? (is_tank ? 0.16f : 0.94f) : 0.96f;
        float sl_v  = use_atlas ? 0.25f : 0.96f;
        eng_vec4_t fore_c = (is_coat || strcmp(dna.top, "armor_cuirass") == 0 || strcmp(dna.top, "eva_suit") == 0 || strcmp(dna.top, "robe") == 0)
                                ? top_vc : skin_vc;
        float fo_u0 = (fore_c.x == top_vc.x && use_atlas && !is_tank) ? 0.54f : (use_atlas ? 0.10f : 0.96f);
        float fo_u1 = (fore_c.x == top_vc.x && use_atlas && !is_tank) ? 0.94f : (use_atlas ? 0.16f : 0.96f);

        if (st->joint_mode == HJOINT_CONTINUOUS) {
            loft_ring_t ar[4] = {
                {eng_v3(ax, y_wr, slouch_z), arm_r * 0.72f, arm_r * 0.70f, b_fa, b_ha, 0.8f, sl_v, fore_c, 0.1f},
                {eng_v3(ax, y_el, slouch_z), arm_r * 0.90f, arm_r * 0.88f, b_ua, b_fa, 0.5f, sl_v, sleeve_c, 0.1f},
                {eng_v3(ax, eng_lerpf(y_el, y_sh, 0.55f), slouch_z), arm_r * (1.06f + 0.16f * musc), arm_r * 1.02f, b_ua, b_ua, 1.0f, sl_v, sleeve_c, 0.15f},
                {eng_v3(ax, y_sh, slouch_z), arm_r * (1.12f + 0.18f * musc), arm_r * 1.06f, b_sh, b_ua, 0.5f, sl_v, sleeve_c, 0.2f}
            };
            append_lofted_tube(&ctx, ar, 4, sl_u0, sl_u1, true, true);
        } else {
            /* Segmented PS1 or Ball-Jointed Mannequin arm */
            float gap = (st->joint_mode == HJOINT_BALL) ? arm_r * 0.45f : 0.0f;
            loft_ring_t ua[2] = {
                {eng_v3(ax, y_el + gap, slouch_z), arm_r * 0.88f, arm_r * 0.88f, b_ua, b_ua, 1.0f, sl_v, sleeve_c, 0.1f},
                {eng_v3(ax, y_sh - gap, slouch_z), arm_r * 1.08f, arm_r * 1.04f, b_ua, b_ua, 1.0f, sl_v, sleeve_c, 0.15f}
            };
            loft_ring_t fa[2] = {
                {eng_v3(ax, y_wr + gap, slouch_z), arm_r * 0.72f, arm_r * 0.70f, b_fa, b_fa, 1.0f, sl_v, fore_c, 0.1f},
                {eng_v3(ax, y_el - gap, slouch_z), arm_r * 0.86f, arm_r * 0.84f, b_fa, b_fa, 1.0f, sl_v, fore_c, 0.1f}
            };
            append_lofted_tube(&ctx, ua, 2, sl_u0, sl_u1, true, true);
            append_lofted_tube(&ctx, fa, 2, fo_u0, fo_u1, true, true);
            if (st->joint_mode == HJOINT_BALL) {
                append_skinned_prim_sphere(&ctx, eng_v3(ax, y_sh, slouch_z), arm_r * 0.92f, 5, 6, brass, b_sh, 0.96f, 0.96f);
                append_skinned_prim_sphere(&ctx, eng_v3(ax, y_el, slouch_z), arm_r * 0.82f, 5, 6, brass, b_fa, 0.96f, 0.96f);
            }
        }
        /* Sculpted hand + thumb */
        float hs = arm_r * 1.25f * st->hand_mult * a_hand;
        eng_vec4_t hand_c = (strcmp(dna.top, "armor_cuirass") == 0 || strcmp(dna.top, "eva_suit") == 0) ? acc_vc : skin_vc;
        append_skinned_prim_box(&ctx, eng_v3(ax, y_wr - hs * 0.75f, slouch_z),
                                eng_v3(hs * 0.92f, hs * 1.45f, hs * 1.10f), hand_c, b_ha,
                                (use_atlas && hand_c.x == 1.0f) ? 0.12f : 0.96f, (use_atlas && hand_c.x == 1.0f) ? 0.12f : 0.96f);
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
        float bu0 = use_atlas ? 0.04f : 0.96f;
        float bu1 = use_atlas ? 0.46f : 0.96f;
        eng_vec4_t calf_c = shorts ? skin_vc : bot_vc;
        float cu0 = (shorts && use_atlas) ? 0.10f : bu0;
        float cu1 = (shorts && use_atlas) ? 0.16f : bu1;
        float cv  = (shorts && use_atlas) ? 0.12f : (use_atlas ? 0.78f : 0.96f);

        if (st->joint_mode == HJOINT_CONTINUOUS) {
            loft_ring_t lg[4] = {
                {eng_v3(lx, y_ak, 0), calf_r * 0.78f, calf_r * 0.80f, b_kn, b_ak, 0.8f, cv, calf_c, 0.1f},
                {eng_v3(lx, eng_lerpf(y_ak, y_kn, 0.58f), 0.01f * s_sc), calf_r * 1.10f, calf_r * 1.12f, b_kn, b_kn, 1.0f, cv, calf_c, 0.12f},
                {eng_v3(lx, y_kn, 0), eng_lerpf(calf_r, thigh_r, 0.45f), eng_lerpf(calf_r, thigh_r, 0.45f), b_hp, b_kn, 0.5f, use_atlas ? 0.70f : 0.96f, bot_vc, 0.12f},
                {eng_v3(lx, y_hips + torso_h * 0.04f, 0), thigh_r * 1.12f, thigh_r * 1.12f, b_hp, HB_HIPS, 0.75f, use_atlas ? 0.56f : 0.96f, bot_vc, 0.15f}
            };
            append_lofted_tube(&ctx, lg, 4, cu0, cu1, true, true);
        } else {
            float gap = (st->joint_mode == HJOINT_BALL) ? calf_r * 0.50f : 0.0f;
            loft_ring_t th[2] = {
                {eng_v3(lx, y_kn + gap, 0), thigh_r * 0.82f, thigh_r * 0.82f, b_hp, b_hp, 1.0f, use_atlas ? 0.70f : 0.96f, bot_vc, 0.1f},
                {eng_v3(lx, y_hips - gap, 0), thigh_r * 1.06f, thigh_r * 1.06f, b_hp, b_hp, 1.0f, use_atlas ? 0.56f : 0.96f, bot_vc, 0.15f}
            };
            loft_ring_t cf[2] = {
                {eng_v3(lx, y_ak + gap, 0), calf_r * 0.80f, calf_r * 0.82f, b_kn, b_kn, 1.0f, cv, calf_c, 0.1f},
                {eng_v3(lx, y_kn - gap, 0), calf_r * 1.04f, calf_r * 1.04f, b_kn, b_kn, 1.0f, cv, calf_c, 0.1f}
            };
            append_lofted_tube(&ctx, th, 2, bu0, bu1, true, true);
            append_lofted_tube(&ctx, cf, 2, cu0, cu1, true, true);
            if (st->joint_mode == HJOINT_BALL) {
                append_skinned_prim_sphere(&ctx, eng_v3(lx, y_hips, 0), thigh_r * 0.85f, 5, 6, brass, b_hp, 0.96f, 0.96f);
                append_skinned_prim_sphere(&ctx, eng_v3(lx, y_kn, 0),   calf_r * 0.92f, 5, 6, brass, b_kn, 0.96f, 0.96f);
            }
        }
        /* Boot / Shoe / Barefoot pointing forward along -Z */
        eng_vec4_t fc = (strcmp(dna.shoes, "barefoot") == 0) ? skin_vc
                      : (strcmp(dna.shoes, "sabatons") == 0 ? (eng_vec4_t){0.64f, 0.68f, 0.74f, 1.0f} : shoe_vc);
        float fw = calf_r * 1.75f * st->foot_mult;
        float fh = 0.085f * s_sc * (strcmp(dna.shoes, "tall_boots") == 0 ? 1.45f : 1.0f);
        float fl = 0.23f * s_sc * st->foot_mult;
        append_skinned_prim_box(&ctx, eng_v3(lx, plinth_h + fh * 0.5f, -fl * 0.24f),
                                eng_v3(fw, fh, fl), fc, b_ak, 0.96f, 0.96f);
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

    /* 9. Optional Single-Pass Skinned Inverted-Hull Ink Outline */
    float out_m = (dna.outline == 1) ? (st->outline_m > 0.001f ? st->outline_m : 0.009f)
                                     : ((dna.outline == 0) ? 0.0f : st->outline_m);
    if (out_m > 0.0005f) append_inverted_hull_outline(&out->mesh, out_m);

    /* 10. Synthesize Procedural Albedo + Normal/Roughness Atlas when enabled */
    if (use_atlas) {
        int asz = st->atlas_size > 0 ? st->atlas_size : 128;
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
