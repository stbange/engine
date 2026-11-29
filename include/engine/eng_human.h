#ifndef ENG_HUMAN_H
#define ENG_HUMAN_H

#include "eng_anim.h"
#include "eng_asset.h"
#include "eng_gen.h"
#include "eng_math.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    ENG_HUMAN_REALISTIC_LOWRES = 0, /* Low-poly realistic anatomical human for 360p low-res realism */
    ENG_HUMAN_CARICATURE       = 1, /* Expressive editorial/TF2/Sea-of-Thieves caricature */
    ENG_HUMAN_PS1_RETRO        = 2, /* 32-bit segmented retro limbs + 64x64 nearest pixel face */
    ENG_HUMAN_FACETED_CRYSTAL  = 3, /* Hard flat-shaded modern geometric low-poly */
    ENG_HUMAN_HEROIC_COMIC     = 4, /* 8.2-head heroic V-taper stylized heavyweight */
    ENG_HUMAN_CHIBI_TACTICS    = 5, /* 2.8-head super-deformed tactics/diorama chibi */
    ENG_HUMAN_NOIR_ANGULAR     = 6, /* Tall gaunt angular chiaroscuro noir expressionist */
    ENG_HUMAN_TABLETOP_MINI    = 7, /* 28mm heroic-scale washed/dry-brushed mini + plinth */
    ENG_HUMAN_ANIME_CEL        = 8, /* Sleek cel-lit stylized anime + inverted-hull ink outline */
    ENG_HUMAN_WOODEN_MANNEQUIN = 9, /* Lathe-turned wood/porcelain segments + brass ball-joints */
    ENG_HUMAN_STYLE_COUNT      = 10
} eng_human_style_t;

typedef enum {
    ENG_HUMAN_DETAIL_LOW            = 0, /* Base low-poly (1x slices/rings, 64-128px atlas) */
    ENG_HUMAN_DETAIL_MEDIUM         = 1, /* Mid-poly sculpted (2x slices + Catmull-Rom subdiv, 256px atlas) */
    ENG_HUMAN_DETAIL_HIGH           = 2, /* High-poly lofted (3x slices + 3x spline subdiv, 512px atlas) */
    ENG_HUMAN_DETAIL_SCULPTED       = 3, /* Sculpted anatomy: muscle/clavicle/bust relief, 5-finger hands, 3D eyeballs, 512px SSS atlas */
    ENG_HUMAN_DETAIL_CINEMATIC      = 4, /* Cinematic: dense muscle/facial relief, 3D eyelids/toes, feathered hair, 768px pore+SSS atlas */
    ENG_HUMAN_DETAIL_NEAR_REALISTIC = 5, /* AA Near-Realistic: full C2 anatomy, corneal 3D eyes, helical ears, 1024px chromophore+pore+SSS atlas */
    ENG_HUMAN_DETAIL_COUNT          = 6
} eng_human_detail_t;

typedef enum {
    ENG_ARCH_AUTO     = 0,
    ENG_ARCH_BALANCED = 1,
    ENG_ARCH_BRUTE    = 2,
    ENG_ARCH_LANKY    = 3,
    ENG_ARCH_POMPOUS  = 4,
    ENG_ARCH_SLY      = 5,
    ENG_ARCH_JOLLY    = 6,
    ENG_ARCH_GAUNT    = 7
} eng_human_archetype_t;

typedef struct {
    uint64_t seed;
    eng_human_style_t style;
    eng_human_detail_t detail;     /* 0=low, 1=medium, 2=high, 3=sculpted, 4=cinematic, 5=near_realistic */
    eng_human_archetype_t archetype;
    float caricature;      /* 0.0 = natural proportions .. 1.0 = heavy editorial caricature */

    /* Body & identity */
    float sex_bias;        /* 0.0 = male anatomy .. 0.5 = androgynous .. 1.0 = female anatomy */
    float age_years;       /* 6.0 .. 85.0 */
    float height_m;        /* 0 = auto from age & seed */
    float muscle;          /* 0.0 = lean .. 1.0 = muscular/fit */
    float fat;             /* 0.0 = slender .. 1.0 = heavy/fat */
    float posture_slouch;  /* -0.15 .. 0.45 */
    float fantasy;         /* 0.0 = human skin gamut .. 1.0 = mythic skin/eye tones */

    /* Facial sculpt sliders in [-1, +1] */
    float jaw_width;
    float chin_len;
    float cheek_width;
    float nose_len;
    float nose_width;
    float brow_ridge;
    float eye_size;
    float ear_size;

    char name[32];
    char role[20];         /* villager, guard, noble, king, merchant, smith, priest, scholar, scout, pilot, soldier */
    int era;               /* 0=primitive, 1=medieval, 2=gunpowder, 3=modern, 4=sci_fi */
    char expression[16];   /* neutral, smile, scowl, smirk, surprised, weary, stoic */
    char hair[20];         /* bald, buzz, short_crop, side_part, bob, shoulder_wave, long_straight, ponytail, twin_tails, bun, curly_afro, mohawk, spiky_locks, braids */
    char beard[16];        /* none, stubble, mustache, goatee, full_beard, mutton_chops */

    /* Conformant clothing slots */
    char top[20];          /* tunic, shirt, tank_top, vest, hoodie, jacket, trenchcoat, dress, robe, armor_cuirass, eva_suit, bikini_top */
    char bottom[20];       /* trousers, cargo_pants, shorts, skirt_short, skirt_long, greaves, bikini_bottom */
    char shoes[20];        /* boots, tall_boots, shoes, sneakers, sandals, sabatons, barefoot */
    char hat[20];          /* none, cap, beanie, fedora, beret, hood, helmet, crown, wizard_hat */
    char accessory[20];    /* none, glasses, monocle, eyepatch, scarf, cape, backpack */

    /* Palette & style toggles (-1 = style default, 0 = off, 1 = on) */
    bool custom_colors;
    eng_vec3_t skin_rgb;
    eng_vec3_t hair_rgb;
    eng_vec3_t eye_rgb;
    eng_vec3_t top_rgb;
    eng_vec3_t bottom_rgb;
    eng_vec3_t accent_rgb;
    eng_vec3_t shoe_rgb;
    int use_atlas;         /* -1=auto, 0=vertex-color only, 1=procedural face/cloth atlas */
    int outline;           /* -1=auto, 0=off, 1=inverted-hull ink shell */
    int plinth;            /* -1=auto, 0=off, 1=28mm miniature pedestal */
} eng_human_dna_t;

typedef struct {
    eng_mesh_data_t mesh;
    eng_skeleton_t skeleton;
    eng_gait_cfg_t gait;
    uint8_t *albedo_rgba;  /* tex_size * tex_size * 4 (NULL if vertex-color only) */
    uint8_t *pbr_rgba;     /* packed (Nx, Ny, Nz, Roughness) matching albedo_rgba */
    int tex_size;
    bool nearest_tex;
    eng_human_dna_t dna;
    /* Equipment attachment bone indices */
    uint8_t bone_head;
    uint8_t bone_chest;
    uint8_t bone_hand_l;
    uint8_t bone_hand_r;
} eng_human_asset_t;

const char *eng_human_style_name(eng_human_style_t style);
eng_human_style_t eng_human_style_from_str(const char *s);
const char *eng_human_detail_name(eng_human_detail_t detail);
eng_human_detail_t eng_human_detail_from_str(const char *s);
eng_human_archetype_t eng_human_archetype_from_str(const char *s);

/* Initialize deterministic Human DNA with realistic body, hair, clothing & palette from seed. */
void eng_human_dna_init(uint64_t seed, eng_human_style_t style, eng_human_dna_t *out);

/* Apply named build shortcut ("slender"|"average"|"fit"|"muscular"|"heavy"|"fat") or sex ("male"|"female"|"androgynous"). */
void eng_human_dna_set_sex(eng_human_dna_t *dna, const char *sex);
void eng_human_dna_set_build(eng_human_dna_t *dna, const char *build);

/* Derive a ruler/noble human DNA directly from an eng.gen.history polity (traits -> archetype/expression, banner -> colors). */
void eng_human_dna_from_polity(const eng_hist_polity_t *polity, eng_human_style_t style, eng_human_dna_t *out);

/* Generate rigged human mesh (20 core bones, or 46 twist/finger/toe bones on sculpted+), gait, PBR+SSS atlas, and sockets. */
bool eng_gen_human(const eng_human_dna_t *dna, eng_human_asset_t *out);

/* Generate primary human asset (out) plus up to 4 skeleton-compatible GPU LOD meshes (LOD0..LOD3) sharing out's atlas. */
bool eng_gen_human_lods(const eng_human_dna_t *dna, eng_human_asset_t *out,
                        eng_mesh_data_t out_lods[4], int *out_lod_count);
void eng_human_asset_free(eng_human_asset_t *asset);

#ifdef __cplusplus
}
#endif

#endif /* ENG_HUMAN_H */
