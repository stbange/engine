#include "engine/eng_gen.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ==========================================================================
 * 1. Coordinate-Hashed Seed DAG & Phonotactic Conlang Naming
 * ========================================================================== */
static uint64_t splitmix64(uint64_t x) {
    x += 0x9E3779B97F4A7C15ull;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
    return x ^ (x >> 31);
}

uint64_t eng_seed_derive(uint64_t parent_seed, uint32_t domain_tag, uint64_t index) {
    uint64_t h = splitmix64(parent_seed ^ ((uint64_t)domain_tag * 0x517CC1B727220A95ull));
    h = splitmix64(h ^ index);
    return h ? h : 1ull;
}

uint64_t eng_seed_coord3(uint64_t parent_seed, uint32_t domain_tag, int32_t x, int32_t y, int32_t z) {
    uint64_t h = splitmix64(parent_seed ^ ((uint64_t)domain_tag << 32));
    h = splitmix64(h ^ (uint64_t)(uint32_t)x);
    h = splitmix64(h ^ ((uint64_t)(uint32_t)y * 0x9E3779B9ull));
    h = splitmix64(h ^ ((uint64_t)(uint32_t)z * 0x85EBCA6Bull));
    return h ? h : 1ull;
}

uint64_t eng_seed_str(uint64_t parent_seed, const char *str) {
    uint64_t h = 0xCBF29CE484222325ull ^ parent_seed;
    if (str) {
        for (const unsigned char *p = (const unsigned char *)str; *p; p++) {
            h ^= (uint64_t)(*p);
            h *= 0x100000001B3ull;
        }
    }
    h = splitmix64(h);
    return h ? h : 1ull;
}

void eng_gen_language(uint64_t seed, eng_lang_t *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    out->seed = seed ? seed : 101ull;
    eng_rng_t rng;
    eng_rng_seed(&rng, eng_seed_derive(out->seed, 0x4C414E47u, 0));
    out->style = (uint8_t)(eng_rng_u32(&rng) % 4u);

    static const char *const k_onsets[4][10] = {
        {"l", "m", "n", "r", "v", "s", "al", "el", "th", "c"},
        {"kr", "gr", "dr", "br", "k", "g", "d", "t", "kh", "v"},
        {"s", "sh", "z", "th", "x", "v", "sl", "sy", "ch", "f"},
        {"k", "t", "p", "n", "r", "m", "h", "j", "d", "b"}
    };
    static const char *const k_vowels[4][6] = {
        {"a", "e", "i", "o", "ae", "ia"},
        {"a", "o", "u", "au", "or", "ur"},
        {"i", "e", "y", "ei", "is", "ae"},
        {"a", "i", "o", "u", "e", "ai"}
    };
    static const char *const k_codas[4][6] = {
        {"", "n", "l", "r", "s", "m"},
        {"", "k", "g", "r", "rk", "th"},
        {"", "s", "sh", "z", "n", "x"},
        {"", "n", "t", "k", "r", "ng"}
    };

    out->onset_count = 10;
    out->vowel_count = 6;
    out->coda_count = 6;
    for (int i = 0; i < 10; i++) snprintf(out->onsets[i], sizeof(out->onsets[i]), "%s", k_onsets[out->style][i]);
    for (int i = 0; i < 6; i++) snprintf(out->vowels[i], sizeof(out->vowels[i]), "%s", k_vowels[out->style][i]);
    for (int i = 0; i < 6; i++) snprintf(out->codas[i], sizeof(out->codas[i]), "%s", k_codas[out->style][i]);
}

void eng_gen_name(const eng_lang_t *lang, uint64_t seed, eng_name_kind_t kind, char *out_buf, size_t cap) {
    if (!out_buf || cap < 4) return;
    eng_lang_t fallback;
    if (!lang || lang->onset_count == 0 || lang->vowel_count == 0) {
        eng_gen_language(seed, &fallback);
        lang = &fallback;
    }
    eng_rng_t rng;
    eng_rng_seed(&rng, eng_seed_derive(seed, 0x4E414D45u, (uint64_t)kind));

    int syls = (kind == ENG_NAME_PLACE || kind == ENG_NAME_POLITY) ? (2 + (int)(eng_rng_u32(&rng) % 2u))
             : (kind == ENG_NAME_RELIGION) ? 3
             : (2 + (int)(eng_rng_u32(&rng) & 1u));

    char raw[64];
    size_t len = 0;
    raw[0] = '\0';
    for (int s = 0; s < syls && len + 10 < sizeof(raw); s++) {
        const char *o = lang->onsets[eng_rng_u32(&rng) % lang->onset_count];
        const char *v = lang->vowels[eng_rng_u32(&rng) % lang->vowel_count];
        const char *c = (s == syls - 1 || (eng_rng_u32(&rng) & 3u) == 0u)
                            ? lang->codas[eng_rng_u32(&rng) % lang->coda_count] : "";
        len += (size_t)snprintf(raw + len, sizeof(raw) - len, "%s%s%s", o, v, c);
    }
    if (raw[0]) raw[0] = (char)toupper((unsigned char)raw[0]);

    static const char *const k_polity_sfx[4] = {"ia", "land", "mar", "on"};
    static const char *const k_rel_pfx[4] = {"Order of ", "Way of ", "Church of ", "Covenant of "};
    static const char *const k_art_pfx[4] = {"Aegis ", "Dawn ", "Crown ", "Star "};

    if (kind == ENG_NAME_POLITY && len + 5 < sizeof(raw)) {
        snprintf(out_buf, cap, "%s%s", raw, k_polity_sfx[eng_rng_u32(&rng) & 3u]);
    } else if (kind == ENG_NAME_RELIGION) {
        snprintf(out_buf, cap, "%s%s", k_rel_pfx[eng_rng_u32(&rng) & 3u], raw);
    } else if (kind == ENG_NAME_ARTIFACT) {
        snprintf(out_buf, cap, "%s%s", k_art_pfx[eng_rng_u32(&rng) & 3u], raw);
    } else {
        snprintf(out_buf, cap, "%s", raw);
    }
}

/* ==========================================================================
 * 2. Cosmology: Omniverse -> Multiverse -> Universe -> Galaxy -> Star System
 * ========================================================================== */
eng_vec3_t eng_gen_star_color_rgb(float temp_k) {
    /* Planck blackbody chromaticity approximation normalized to [0.25..1.0] */
    float t = eng_clampf(temp_k, 1800.0f, 35000.0f) * 0.01f;
    float r = (t <= 66.0f) ? 1.0f : eng_clampf(1.292936f * powf(t - 60.0f, -0.133205f), 0.25f, 1.0f);
    float g = (t <= 66.0f) ? eng_clampf(0.390082f * logf(t) - 0.631841f, 0.20f, 1.0f)
                           : eng_clampf(1.129891f * powf(t - 60.0f, -0.075515f), 0.30f, 1.0f);
    float b = (t >= 66.0f) ? 1.0f : ((t <= 19.0f) ? 0.15f : eng_clampf(0.543207f * logf(t - 10.0f) - 1.196254f, 0.15f, 1.0f));
    return eng_v3(r, g, b);
}

void eng_gen_omniverse(uint64_t seed, eng_gen_omniverse_t *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    out->seed = seed ? seed : 1ull;
    eng_rng_t rng;
    eng_rng_seed(&rng, eng_seed_derive(out->seed, 0x4F4D4E49u, 0));
    out->multiverse_count = 4 + (int)(eng_rng_u32(&rng) % 5u);
    for (int i = 0; i < out->multiverse_count; i++) {
        out->multiverse_seeds[i] = eng_seed_derive(out->seed, 0x4D554C54u, (uint64_t)i);
    }
    out->rift_count = out->multiverse_count;
    for (int i = 0; i < out->rift_count; i++) {
        out->rift_a[i] = i;
        out->rift_b[i] = (i + 1 + (int)(eng_rng_u32(&rng) % 2u)) % out->multiverse_count;
        out->rift_stability[i] = eng_rng_rangef(&rng, 0.25f, 0.98f);
    }
}

void eng_gen_multiverse(uint64_t seed, eng_gen_multiverse_t *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    out->seed = seed ? seed : 2ull;
    eng_rng_t rng;
    eng_rng_seed(&rng, eng_seed_derive(out->seed, 0x4D554C54u, 1));
    out->universe_count = 4 + (int)(eng_rng_u32(&rng) % 5u);
    out->arcane_bias = eng_rng_rangef(&rng, 0.0f, 0.9f);
    for (int i = 0; i < out->universe_count; i++) {
        out->universe_seeds[i] = eng_seed_derive(out->seed, 0x554E4956u, (uint64_t)i);
        out->parent_branch[i] = (i == 0) ? -1 : (int)(eng_rng_u32(&rng) % (uint32_t)i);
        out->divergence_gyr[i] = (i == 0) ? 0.0f : eng_rng_rangef(&rng, 0.4f, 12.5f);
    }
}

void eng_gen_universe(uint64_t seed, float arcane_override, eng_gen_universe_t *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    out->seed = seed ? seed : 3ull;
    eng_rng_t rng;
    eng_rng_seed(&rng, eng_seed_derive(out->seed, 0x554E4956u, 0));
    out->grav_const = eng_rng_rangef(&rng, 0.72f, 1.35f);
    out->light_speed = eng_rng_rangef(&rng, 0.85f, 1.25f);
    out->metallicity_rate = eng_rng_rangef(&rng, 0.65f, 1.55f);
    out->entropy_rate = eng_rng_rangef(&rng, 0.75f, 1.25f);
    out->life_bias = eng_rng_rangef(&rng, 0.35f, 0.95f);
    out->arcane_flux = (arcane_override >= 0.0f) ? eng_clampf(arcane_override, 0.0f, 1.0f)
                                                 : eng_rng_rangef(&rng, 0.0f, 0.85f);
    out->age_gyr = eng_rng_rangef(&rng, 8.0f, 15.5f);
    eng_gen_name(NULL, out->seed, ENG_NAME_PLACE, out->name, sizeof(out->name));
}

void eng_gen_galaxy(uint64_t seed, const eng_gen_universe_t *uni_opt, int morph_opt, eng_gen_galaxy_t *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    out->seed = seed ? seed : 4ull;
    eng_rng_t rng;
    eng_rng_seed(&rng, eng_seed_derive(out->seed, 0x47414C58u, 0));
    out->morph = (morph_opt >= 0 && morph_opt <= 4) ? (eng_galaxy_morph_t)morph_opt
                                                    : (eng_galaxy_morph_t)(eng_rng_u32(&rng) % 5u);
    out->arms = (out->morph == ENG_GALAXY_SPIRAL || out->morph == ENG_GALAXY_BARRED_SPIRAL)
                    ? (2 + (int)(eng_rng_u32(&rng) % 4u)) : 0;
    out->radius_ly = eng_rng_rangef(&rng, 25000.0f, 75000.0f);
    out->core_radius_ly = out->radius_ly * eng_rng_rangef(&rng, 0.10f, 0.22f);
    out->metallicity = (uni_opt ? uni_opt->metallicity_rate : 1.0f) * eng_rng_rangef(&rng, 0.8f, 1.25f);
    out->arcane_flux = uni_opt ? uni_opt->arcane_flux : 0.2f;
    eng_gen_name(NULL, out->seed, ENG_NAME_PLACE, out->name, sizeof(out->name));
}

static void fill_star_from_seed(uint64_t seed, eng_vec3_t pos_ly, bool force_main_seq, eng_gen_star_t *st) {
    memset(st, 0, sizeof(*st));
    st->seed = seed;
    st->pos_ly = pos_ly;
    eng_rng_t rng;
    eng_rng_seed(&rng, eng_seed_derive(seed, 0x53544152u, 0));
    float r = eng_rng_float01(&rng);
    if (force_main_seq) {
        st->spectral_class = (r < 0.08f) ? 3 : (r < 0.42f ? 4 : (r < 0.72f ? 5 : 6));
    } else if (r < 0.02f) st->spectral_class = 0;      /* O */
    else if (r < 0.05f) st->spectral_class = 1;        /* B */
    else if (r < 0.11f) st->spectral_class = 2;        /* A */
    else if (r < 0.22f) st->spectral_class = 3;        /* F */
    else if (r < 0.45f) st->spectral_class = 4;        /* G */
    else if (r < 0.68f) st->spectral_class = 5;        /* K */
    else if (r < 0.87f) st->spectral_class = 6;        /* M */
    else if (r < 0.92f) st->spectral_class = 7;        /* Red Giant */
    else if (r < 0.96f) st->spectral_class = 8;        /* White Dwarf */
    else if (r < 0.985f) st->spectral_class = 9;       /* Neutron Star */
    else st->spectral_class = 10;                      /* Black Hole */

    static const float k_mass_lo[11] = {16.0f, 2.5f, 1.4f, 1.05f, 0.82f, 0.50f, 0.12f, 1.1f, 0.55f, 1.35f, 5.0f};
    static const float k_mass_hi[11] = {40.0f, 14.0f, 2.2f, 1.38f, 1.04f, 0.80f, 0.48f, 4.5f, 1.25f, 2.10f, 25.0f};
    static const float k_temp_lo[11] = {30000, 10500, 7500, 6000, 5300, 3900, 2600, 3100, 9000, 25000, 12000};
    static const float k_temp_hi[11] = {42000, 26000, 9800, 7400, 5950, 5200, 3800, 4400, 22000, 35000, 22000};

    int sc = st->spectral_class;
    st->mass_solar = eng_rng_rangef(&rng, k_mass_lo[sc], k_mass_hi[sc]);
    st->temp_k = eng_rng_rangef(&rng, k_temp_lo[sc], k_temp_hi[sc]);
    if (sc <= 6) {
        st->luminosity = powf(st->mass_solar, 3.5f);
    } else if (sc == 7) {
        st->luminosity = eng_rng_rangef(&rng, 40.0f, 260.0f);
    } else if (sc == 8) {
        st->luminosity = eng_rng_rangef(&rng, 0.004f, 0.04f);
    } else {
        st->luminosity = eng_rng_rangef(&rng, 0.08f, 0.6f);
    }
    st->color_rgb = (sc == 10) ? eng_v3(0.42f, 0.25f, 0.85f) : eng_gen_star_color_rgb(st->temp_k);
    eng_gen_name(NULL, seed, ENG_NAME_PLACE, st->name, sizeof(st->name));
}

void eng_gen_galaxy_sector(const eng_gen_galaxy_t *gal, int32_t sx, int32_t sy, int32_t sz, eng_gen_sector_t *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    eng_gen_galaxy_t def_gal;
    if (!gal) {
        eng_gen_galaxy(42ull, NULL, ENG_GALAXY_SPIRAL, &def_gal);
        gal = &def_gal;
    }
    out->sx = sx; out->sy = sy; out->sz = sz;
    uint64_t sseed = eng_seed_coord3(gal->seed, 0x53454354u, sx, sy, sz);
    eng_rng_t rng;
    eng_rng_seed(&rng, sseed);

    /* Evaluate radial & spiral-arm density in 1000-ly sector coordinates */
    float px = (float)sx * 1000.0f, py = (float)sy * 1000.0f, pz = (float)sz * 1000.0f;
    float r_xz = sqrtf(px * px + pz * pz);
    float r_norm = r_xz / fmaxf(gal->radius_ly, 1000.0f);
    float z_atten = expf(-fabsf(py) / (gal->radius_ly * 0.14f));
    float dens = expf(-r_norm * 2.2f) * z_atten;
    if (gal->arms > 0 && r_xz > gal->core_radius_ly * 0.5f) {
        float ang = atan2f(pz, px);
        float arm_wave = 0.5f + 0.5f * cosf((float)gal->arms * ang - logf(r_norm + 0.08f) * 3.8f);
        dens *= (0.45f + 0.85f * arm_wave);
    } else if (gal->morph == ENG_GALAXY_RING) {
        dens *= expf(-powf((r_norm - 0.58f) * 4.5f, 2.0f));
    }
    out->density = eng_clampf(dens, 0.05f, 1.0f);
    out->nebula_intensity = eng_clampf(eng_noise_fbm3d((float)sx * 0.18f, (float)sy * 0.18f, (float)sz * 0.18f, gal->seed, 3, 2.0f, 0.5f) * 0.5f + 0.45f, 0.0f, 1.0f);

    int count = 2 + (int)(out->density * 8.0f + eng_rng_float01(&rng) * 2.5f);
    if (count > 12) count = 12;
    out->star_count = count;
    for (int i = 0; i < count; i++) {
        uint64_t st_seed = eng_seed_derive(sseed, 0x53544152u, (uint64_t)i);
        eng_vec3_t spos = eng_v3(px + eng_rng_rangef(&rng, 0.0f, 1000.0f),
                                 py + eng_rng_rangef(&rng, 0.0f, 1000.0f),
                                 pz + eng_rng_rangef(&rng, 0.0f, 1000.0f));
        fill_star_from_seed(st_seed, spos, false, &out->stars[i]);
    }
}

void eng_gen_star_system(uint64_t seed, const eng_gen_universe_t *uni_opt, eng_gen_star_system_t *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    out->seed = seed ? seed : 42ull;
    out->arcane_flux = uni_opt ? uni_opt->arcane_flux : 0.25f;
    float grav_c = uni_opt ? uni_opt->grav_const : 1.0f;
    eng_rng_t rng;
    eng_rng_seed(&rng, eng_seed_derive(out->seed, 0x53595354u, 0));

    out->star_count = (eng_rng_float01(&rng) < 0.28f) ? 2 : 1;
    fill_star_from_seed(eng_seed_derive(out->seed, 0x53544152u, 0), eng_v3(0, 0, 0), true, &out->stars[0]);
    if (out->star_count == 2) {
        fill_star_from_seed(eng_seed_derive(out->seed, 0x53544152u, 1), eng_v3(0.08f, 0, 0), true, &out->stars[1]);
    }
    snprintf(out->name, sizeof(out->name), "%s", out->stars[0].name);

    float tot_lum = out->stars[0].luminosity + (out->star_count == 2 ? out->stars[1].luminosity * 0.5f : 0.0f);
    float sq_l = sqrtf(fmaxf(tot_lum, 0.01f));
    out->hz_inner_au = 0.85f * sq_l;
    out->hz_outer_au = 1.48f * sq_l;
    out->frost_line_au = 2.75f * sq_l;

    out->planet_count = 4 + (int)(eng_rng_u32(&rng) % 6u);
    if (out->planet_count > 10) out->planet_count = 10;
    float cur_au = fmaxf(0.18f, out->hz_inner_au * 0.32f);

    for (int i = 0; i < out->planet_count; i++) {
        eng_gen_planet_summary_t *pl = &out->planets[i];
        pl->seed = eng_seed_derive(out->seed, 0x504C4E54u, (uint64_t)i);
        eng_rng_t pr;
        eng_rng_seed(&pr, pl->seed);

        pl->orbit_au = cur_au;
        cur_au *= eng_rng_rangef(&pr, 1.48f, 1.88f);
        pl->eccentricity = eng_rng_rangef(&pr, 0.005f, 0.14f);
        pl->axial_tilt_deg = eng_rng_rangef(&pr, 2.0f, 38.0f);
        pl->day_hours = eng_rng_rangef(&pr, 9.0f, 68.0f);

        /* Radiative equilibrium temperature T_eq = 278K * L^0.25 / sqrt(a) */
        float eq_k = 278.0f * powf(fmaxf(tot_lum, 0.005f), 0.25f) / sqrtf(fmaxf(pl->orbit_au, 0.05f));
        pl->eq_temp_c = eq_k - 273.15f;

        bool beyond_frost = pl->orbit_au > out->frost_line_au;
        bool in_hz = (pl->orbit_au >= out->hz_inner_au * 0.88f && pl->orbit_au <= out->hz_outer_au * 1.15f);

        if (beyond_frost && eng_rng_float01(&pr) < 0.72f) {
            pl->kind = (eng_rng_float01(&pr) < 0.55f) ? ENG_WORLD_GAS_GIANT : ENG_WORLD_ICE_GIANT;
            pl->radius_km = eng_rng_rangef(&pr, 22000.0f, 72000.0f);
            pl->mass_earth = eng_rng_rangef(&pr, 14.0f, 320.0f);
            pl->atm_pressure = eng_rng_rangef(&pr, 25.0f, 120.0f);
            pl->has_rings = eng_rng_float01(&pr) < 0.58f;
            pl->water_fraction = 0.0f;
            pl->surface_temp_c = pl->eq_temp_c + 15.0f;
        } else {
            pl->radius_km = eng_rng_rangef(&pr, 2800.0f, 9400.0f);
            float r_e = pl->radius_km / 6371.0f;
            pl->mass_earth = powf(r_e, 3.15f) * eng_rng_rangef(&pr, 0.82f, 1.18f);
            pl->atm_pressure = in_hz ? eng_rng_rangef(&pr, 0.55f, 2.2f) : eng_rng_rangef(&pr, 0.0f, 1.4f);
            pl->surface_temp_c = pl->eq_temp_c + pl->atm_pressure * 22.0f;
            pl->has_rings = eng_rng_float01(&pr) < 0.08f;

            if (pl->surface_temp_c > 320.0f) {
                pl->kind = ENG_WORLD_LAVA;
                pl->water_fraction = 0.0f;
            } else if (pl->surface_temp_c < -25.0f) {
                pl->kind = (pl->atm_pressure < 0.1f) ? ENG_WORLD_ROCKY_BARREN : ENG_WORLD_ICE;
                pl->water_fraction = (pl->kind == ENG_WORLD_ICE) ? 0.85f : 0.0f;
            } else if (in_hz && pl->atm_pressure >= 0.35f) {
                float wf = eng_rng_rangef(&pr, 0.18f, 0.92f);
                pl->water_fraction = wf;
                pl->kind = (wf > 0.80f) ? ENG_WORLD_OCEAN : ((wf < 0.30f) ? ENG_WORLD_DESERT : ENG_WORLD_TERRESTRIAL);
                pl->habitable = true;
            } else {
                pl->kind = (pl->atm_pressure < 0.12f) ? ENG_WORLD_ROCKY_BARREN : ENG_WORLD_DESERT;
                pl->water_fraction = eng_rng_rangef(&pr, 0.0f, 0.12f);
            }
        }
        float re2 = (pl->radius_km / 6371.0f);
        pl->gravity_g = grav_c * pl->mass_earth / fmaxf(re2 * re2, 0.05f);
        snprintf(pl->name, sizeof(pl->name), "%.24s-%d", out->name, i + 1);

        pl->moon_count = (pl->kind >= ENG_WORLD_GAS_GIANT)
                             ? (2 + (int)(eng_rng_u32(&pr) % 3u))
                             : ((eng_rng_float01(&pr) < 0.60f) ? (1 + (int)(eng_rng_u32(&pr) & 1u)) : 0);
        if (pl->moon_count > 4) pl->moon_count = 4;
        float m_orb = pl->radius_km * eng_rng_rangef(&pr, 4.5f, 9.0f);
        for (int m = 0; m < pl->moon_count; m++) {
            eng_gen_moon_t *mn = &pl->moons[m];
            mn->seed = eng_seed_derive(pl->seed, 0x4D4F4F4Eu, (uint64_t)m);
            mn->orbit_km = m_orb;
            m_orb *= 1.75f;
            mn->radius_km = eng_rng_rangef(&pr, 380.0f, 2400.0f);
            mn->mass_lunar = powf(mn->radius_km / 1737.0f, 3.0f);
            mn->captured = eng_rng_float01(&pr) < 0.25f;
            /* Tidal flexing proportional to host mass / orbit^3 */
            mn->tidal_heat = eng_clampf((pl->mass_earth * 0.08f) / powf(mn->orbit_km / 250000.0f, 1.4f), 0.0f, 1.0f);
            mn->subsurface_ocean = (beyond_frost && mn->tidal_heat > 0.30f);
            snprintf(mn->name, sizeof(mn->name), "%s%c", pl->name, (char)('a' + m));
        }
    }

    out->belt_count = 1 + (int)(eng_rng_u32(&rng) % 2u);
    out->belts[0].seed = eng_seed_derive(out->seed, 0x42454C54u, 0);
    out->belts[0].inner_au = out->frost_line_au * 0.85f;
    out->belts[0].outer_au = out->frost_line_au * 1.28f;
    out->belts[0].density = eng_rng_rangef(&rng, 0.35f, 0.92f);
    out->belts[0].composition = (uint8_t)(eng_rng_u32(&rng) % 3u);
    if (out->belt_count > 1) {
        out->belts[1].seed = eng_seed_derive(out->seed, 0x42454C54u, 1);
        out->belts[1].inner_au = cur_au * 1.05f;
        out->belts[1].outer_au = cur_au * 1.65f;
        out->belts[1].density = eng_rng_rangef(&rng, 0.25f, 0.70f);
        out->belts[1].composition = 3; /* outer icy Kuiper belt */
    }
}

/* ==========================================================================
 * 3. Multi-Fidelity 4-Tier Planetary Geography, Strata & Lazy Chunks
 * ========================================================================== */
struct eng_gen_planet_s {
    uint64_t seed;
    eng_planet_tier_t tier;
    float radius_km;
    float sea_level_bias;
    float star_temp_k;
    float eq_temp_c;
    float axial_tilt_deg;
    float gravity_g;
    float water_fraction;
    eng_planet_geo_report_t report;

    int gw, gh; /* 0 for Tier 0 (stateless), 64x32 for Tier 1, 96x48 for Tier 2/3 */
    float *elev_m;
    float *temp_c;
    float *rain_mm;
    float *river_flux;
    uint8_t *rock_type;
    uint32_t *ore_mask;
};

static eng_vec3_t latlon_to_dir(float lat_deg, float lon_deg) {
    float lat = lat_deg * (ENG_PI / 180.0f);
    float lon = lon_deg * (ENG_PI / 180.0f);
    float cl = cosf(lat);
    return eng_v3(cl * cosf(lon), sinf(lat), cl * sinf(lon));
}

static eng_biome_id_t classify_biome(float elev_m, float temp_c, float rain_mm, uint8_t rock_type) {
    if (elev_m < -600.0f) return ENG_BIOME_DEEP_OCEAN;
    if (elev_m < 0.0f) return ENG_BIOME_SHALLOW_SEA;
    if (rock_type == 1 && elev_m > 2600.0f) return ENG_BIOME_VOLCANIC;
    if (elev_m > 3200.0f) return ENG_BIOME_ALPINE;
    if (temp_c < -8.0f) return ENG_BIOME_ICE_SHEET;
    if (temp_c < 2.0f) return ENG_BIOME_TUNDRA;
    if (temp_c < 10.0f) return (rain_mm > 380.0f) ? ENG_BIOME_TAIGA : ENG_BIOME_GRASSLAND;
    if (rain_mm < 260.0f) return ENG_BIOME_DESERT;
    if (temp_c > 23.0f) return (rain_mm > 1350.0f) ? ENG_BIOME_RAINFOREST : ENG_BIOME_SAVANNA;
    return (rain_mm > 720.0f) ? ENG_BIOME_TEMPERATE_FOREST : ENG_BIOME_GRASSLAND;
}

const char *eng_gen_biome_name(eng_biome_id_t b) {
    static const char *const k_names[12] = {
        "deep_ocean", "shallow_sea", "ice_sheet", "tundra", "taiga",
        "temperate_forest", "grassland", "desert", "savanna",
        "rainforest", "alpine", "volcanic"
    };
    return ((int)b >= 0 && (int)b < 12) ? k_names[b] : "grassland";
}

static void eval_fast_dir(const eng_gen_planet_t *p, eng_vec3_t d, eng_planet_sample_t *out) {
    float cont = eng_noise_domain_warp3d(d.x * 1.4f, d.y * 1.4f, d.z * 1.4f, p->seed, 0.55f);
    float ridge = eng_noise_ridged3d(d.x * 3.1f, d.y * 3.1f, d.z * 3.1f, p->seed ^ 0xA55Au, 4);
    float elev = (cont * 2900.0f + (ridge - 0.45f) * 1900.0f) - p->sea_level_bias * 1800.0f;
    float lat_abs = fabsf(asinf(eng_clampf(d.y, -1.0f, 1.0f))) * (180.0f / ENG_PI);
    float temp = (p->eq_temp_c + p->report.greenhouse_c) + 18.0f - lat_abs * 0.58f - fmaxf(elev, 0.0f) * 0.0062f;
    float rain = eng_clampf(760.0f + 680.0f * eng_noise_fbm3d(d.x * 2.2f, d.y * 2.2f, d.z * 2.2f, p->seed ^ 0xBEEFu, 3, 2.0f, 0.5f), 40.0f, 2400.0f);
    float wind_x = (lat_abs < 30.0f) ? -6.5f : ((lat_abs < 60.0f) ? 8.0f : -4.5f);
    uint8_t rock = (ridge > 0.72f) ? 2 : ((cont < -0.2f) ? 1 : 0);

    out->elevation_m = elev;
    out->temp_c = temp;
    out->rainfall_mm = rain;
    out->wind_x = wind_x;
    out->wind_z = (d.y >= 0.0f ? -1.5f : 1.5f);
    out->river_flux = (elev > 0.0f && rain > 900.0f && ridge < 0.40f) ? 0.32f : 0.04f;
    out->rock_type = rock;
    out->biome = classify_biome(elev, temp, rain, rock);
    out->fertility = (elev > 0.0f) ? eng_clampf((rain / 1200.0f) * (1.0f - fabsf(temp - 18.0f) / 42.0f), 0.0f, 1.0f) : 0.0f;
    float ore_n = eng_noise_ridged3d(d.x * 7.5f, d.y * 7.5f, d.z * 7.5f, p->seed ^ 0x7777u, 3);
    out->ore_mask = (ore_n > 0.55f ? ENG_ORE_IRON : 0u) | (ore_n > 0.70f ? ENG_ORE_COPPER : 0u) |
                    (ore_n > 0.80f ? ENG_ORE_GOLD : 0u) | ((elev > 0.0f && elev < 400.0f && rain > 600.0f) ? ENG_ORE_COAL : 0u);
    out->cave_density = eng_clampf(eng_noise_fbm3d(d.x * 5.0f, d.y * 5.0f, d.z * 5.0f, p->seed ^ 0xCA7Eu, 3, 2.0f, 0.5f) * 0.5f + 0.35f, 0.0f, 1.0f);
}

static void simulate_planet_grid(eng_gen_planet_t *p) {
    int gw = p->gw, gh = p->gh;
    size_t n = (size_t)gw * (size_t)gh;
    p->elev_m = (float *)calloc(n, sizeof(float));
    p->temp_c = (float *)calloc(n, sizeof(float));
    p->rain_mm = (float *)calloc(n, sizeof(float));
    p->river_flux = (float *)calloc(n, sizeof(float));
    p->rock_type = (uint8_t *)calloc(n, sizeof(uint8_t));
    p->ore_mask = (uint32_t *)calloc(n, sizeof(uint32_t));
    if (!p->elev_m || !p->temp_c || !p->rain_mm || !p->river_flux || !p->rock_type || !p->ore_mask) return;

    eng_rng_t rng;
    eng_rng_seed(&rng, eng_seed_derive(p->seed, 0x47454F31u, (uint64_t)p->tier));

    /* Epoch 1 (Tier 3): Core differentiation, dynamo, atmosphere retention & volcanic outgassing */
    int n_plates = 10 + (int)(eng_rng_u32(&rng) % 7u);
    p->report.tectonic_plates = n_plates;
    p->report.iron_core_frac = eng_rng_rangef(&rng, 0.22f, 0.44f);
    p->report.magnetic_field = eng_clampf(p->report.iron_core_frac * 2.4f, 0.1f, 1.0f);
    p->report.atm_retention = eng_clampf(0.35f + 0.65f * p->report.magnetic_field * eng_clampf(p->gravity_g, 0.3f, 1.4f), 0.1f, 1.0f);
    p->report.greenhouse_c = (p->tier == ENG_PLANET_TIER_GEOLOGICAL)
                                 ? (12.0f + 22.0f * p->report.atm_retention)
                                 : 14.0f;
    p->report.o2_fraction = (p->tier == ENG_PLANET_TIER_GEOLOGICAL && p->water_fraction > 0.15f)
                                ? eng_rng_rangef(&rng, 0.16f, 0.25f) : 0.21f;

    /* Generate 3D spherical Voronoi tectonic plates with oceanic vs continental crust + drift vectors */
    eng_vec3_t pl_pos[18], pl_vel[18];
    float pl_base[18];
    for (int k = 0; k < n_plates; k++) {
        float u = eng_rng_rangef(&rng, -1.0f, 1.0f);
        float th = eng_rng_rangef(&rng, 0.0f, 2.0f * ENG_PI);
        float sr = sqrtf(fmaxf(0.0f, 1.0f - u * u));
        pl_pos[k] = eng_v3(sr * cosf(th), u, sr * sinf(th));
        pl_vel[k] = eng_v3(eng_rng_rangef(&rng, -1.0f, 1.0f), eng_rng_rangef(&rng, -1.0f, 1.0f), eng_rng_rangef(&rng, -1.0f, 1.0f));
        pl_base[k] = (k < (n_plates * 2) / 5) ? eng_rng_rangef(&rng, 320.0f, 980.0f)
                                              : eng_rng_rangef(&rng, -2400.0f, -650.0f);
    }

    /* Ancient impact craters for Tier 3 geological realism */
    int n_craters = (p->tier == ENG_PLANET_TIER_GEOLOGICAL) ? 6 : 0;
    p->report.major_craters = n_craters;
    eng_vec3_t cr_pos[6];
    float cr_rad[6];
    for (int c = 0; c < n_craters; c++) {
        float u = eng_rng_rangef(&rng, -0.85f, 0.85f);
        float th = eng_rng_rangef(&rng, 0.0f, 2.0f * ENG_PI);
        float sr = sqrtf(fmaxf(0.0f, 1.0f - u * u));
        cr_pos[c] = eng_v3(sr * cosf(th), u, sr * sinf(th));
        cr_rad[c] = eng_rng_rangef(&rng, 0.10f, 0.24f);
    }

    /* Pass 1: Tectonic elevation, convergent mountains, rifts, strata & primordial ores */
    for (int y = 0; y < gh; y++) {
        float lat = (((float)y + 0.5f) / (float)gh - 0.5f) * 180.0f;
        for (int x = 0; x < gw; x++) {
            float lon = (((float)x + 0.5f) / (float)gw - 0.5f) * 360.0f;
            eng_vec3_t d = latlon_to_dir(lat, lon);
            int p0 = 0, p1 = 1;
            float d0 = 99.0f, d1 = 99.0f;
            for (int k = 0; k < n_plates; k++) {
                float dist = eng_v3_len(eng_v3_sub(d, pl_pos[k]));
                if (dist < d0) { d1 = d0; p1 = p0; d0 = dist; p0 = k; }
                else if (dist < d1) { d1 = dist; p1 = k; }
            }
            float edge = expf(-((d1 - d0) * 9.5f));
            eng_vec3_t to_nb = eng_v3_norm(eng_v3_sub(pl_pos[p1], pl_pos[p0]));
            float conv = eng_v3_dot(eng_v3_sub(pl_vel[p0], pl_vel[p1]), to_nb);
            float micro = eng_noise_fbm3d(d.x * 3.4f, d.y * 3.4f, d.z * 3.4f, p->seed, 4, 2.0f, 0.5f) * 850.0f;
            float ridge = eng_noise_ridged3d(d.x * 4.2f, d.y * 4.2f, d.z * 4.2f, p->seed ^ 0x1337u, 3);
            float boundary_m = edge * conv * 2600.0f * (0.55f + 0.7f * ridge);
            float elev = pl_base[p0] + boundary_m + micro - p->sea_level_bias * 1400.0f;

            for (int c = 0; c < n_craters; c++) {
                float cd = eng_v3_len(eng_v3_sub(d, cr_pos[c])) / cr_rad[c];
                if (cd < 1.25f) {
                    elev += (cd < 0.78f) ? (-950.0f * (1.0f - cd * cd)) : (360.0f * expf(-powf((cd - 0.98f) * 6.5f, 2.0f)));
                }
            }

            int idx = y * gw + x;
            p->elev_m[idx] = elev;
            uint8_t rock = (edge > 0.45f && conv > 0.25f) ? 3 : ((edge > 0.40f && conv < -0.2f) ? 1 : (pl_base[p0] > 0.0f ? 2 : 0));
            p->rock_type[idx] = rock;

            uint32_t ores = 0u;
            float vn = eng_noise_ridged3d(d.x * 8.0f, d.y * 8.0f, d.z * 8.0f, p->seed ^ 0x5151u, 3);
            if (rock == 2 && vn > 0.48f) ores |= ENG_ORE_IRON;
            if (edge > 0.30f && vn > 0.55f) ores |= ENG_ORE_COPPER | ENG_ORE_GOLD;
            if (rock == 0 && elev > -100.0f && elev < 650.0f) ores |= ENG_ORE_COAL | ENG_ORE_OIL;
            if (rock == 3 && vn > 0.70f) ores |= ENG_ORE_CRYSTAL | ENG_ORE_URANIUM;
            p->ore_mask[idx] = ores;
        }
    }

    /* Pass 2: Hadley/Ferrel/Polar Coriolis Winds + Orographic Rain-Shadow Integration */
    for (int y = 0; y < gh; y++) {
        float lat = (((float)y + 0.5f) / (float)gh - 0.5f) * 180.0f;
        float lat_abs = fabsf(lat);
        int dir = (lat_abs < 30.0f || lat_abs > 60.0f) ? -1 : 1; /* Trade/Polar Easterlies vs Westerlies */
        float moisture = 0.78f;
        for (int pass = 0; pass < 2; pass++) {
            for (int step = 0; step < gw; step++) {
                int x = (dir > 0) ? step : (gw - 1 - step);
                int idx = y * gw + x;
                float elev = p->elev_m[idx];
                float temp = (p->eq_temp_c + p->report.greenhouse_c) + 19.0f - lat_abs * 0.60f - fmaxf(elev, 0.0f) * 0.0062f;
                if (temp < -6.0f && p->tier == ENG_PLANET_TIER_GEOLOGICAL) temp -= 3.5f; /* Ice-albedo feedback */
                p->temp_c[idx] = temp;

                if (elev < 0.0f) {
                    moisture = fminf(1.0f, moisture + 0.20f * eng_clampf((temp + 15.0f) / 38.0f, 0.15f, 1.0f));
                    p->rain_mm[idx] = moisture * 1150.0f;
                } else {
                    float orographic = eng_clampf(elev / 2400.0f, 0.0f, 1.3f);
                    float drop = moisture * (0.09f + 0.34f * orographic);
                    p->rain_mm[idx] = eng_clampf(drop * 3800.0f, 35.0f, 2600.0f);
                    moisture = fmaxf(0.06f, moisture - drop * 0.85f);
                }
            }
        }
    }

    /* Pass 3 (Tier 2 & Tier 3): Priority depression nudge + D8 flow accumulation + Tier 3 hydraulic erosion */
    if (p->tier >= ENG_PLANET_TIER_HYDROLOGICAL) {
        int eros_passes = (p->tier == ENG_PLANET_TIER_GEOLOGICAL) ? 5 : 1;
        for (int ep = 0; ep < eros_passes; ep++) {
            for (size_t i = 0; i < n; i++) {
                p->river_flux[i] = (p->elev_m[i] > 0.0f) ? (p->rain_mm[i] / 1200.0f) : 0.0f;
            }
            /* Iterative steepest-descent routing from high elevation toward sea level */
            for (int relax = 0; relax < 8; relax++) {
                for (int y = 1; y < gh - 1; y++) {
                    for (int x = 0; x < gw; x++) {
                        int idx = y * gw + x;
                        float h0 = p->elev_m[idx];
                        if (h0 <= 0.0f) continue;
                        int best_n = -1;
                        float best_h = h0;
                        for (int dy = -1; dy <= 1; dy++) {
                            for (int dx = -1; dx <= 1; dx++) {
                                if (dx == 0 && dy == 0) continue;
                                int nx = (x + dx + gw) % gw;
                                int ny = y + dy;
                                float nh = p->elev_m[ny * gw + nx];
                                if (nh < best_h) { best_h = nh; best_n = ny * gw + nx; }
                            }
                        }
                        if (best_n >= 0) {
                            float share = p->river_flux[idx] * 0.28f;
                            p->river_flux[best_n] = fminf(12.0f, p->river_flux[best_n] + share);
                            if (p->tier == ENG_PLANET_TIER_GEOLOGICAL) {
                                /* Stream-power incision dH = -K * A^0.5 * slope */
                                float incision = fminf((h0 - best_h) * 0.14f, 18.0f * sqrtf(p->river_flux[idx]));
                                p->elev_m[idx] -= incision;
                                p->elev_m[best_n] += incision * 0.35f;
                                p->report.erosion_applied += incision;
                            }
                        } else {
                            /* Fill micro-depression slightly so watersheds stay continuous */
                            p->elev_m[idx] += 4.0f;
                        }
                    }
                }
            }
        }
    }
}

eng_gen_planet_t *eng_gen_planet_create(uint64_t seed, eng_planet_tier_t tier,
                                        const eng_gen_star_t *star_opt,
                                        const eng_gen_planet_summary_t *summary_opt,
                                        float radius_km, float sea_level_bias) {
    eng_gen_planet_t *p = (eng_gen_planet_t *)calloc(1, sizeof(eng_gen_planet_t));
    if (!p) return NULL;
    p->seed = seed ? seed : 42ull;
    p->tier = (tier >= ENG_PLANET_TIER_FAST && tier <= ENG_PLANET_TIER_GEOLOGICAL) ? tier : ENG_PLANET_TIER_HYDROLOGICAL;
    p->radius_km = (radius_km > 100.0f) ? radius_km : (summary_opt ? summary_opt->radius_km : 6371.0f);
    p->sea_level_bias = sea_level_bias;
    p->star_temp_k = star_opt ? star_opt->temp_k : 5778.0f;
    p->eq_temp_c = summary_opt ? summary_opt->eq_temp_c : 4.0f;
    p->axial_tilt_deg = summary_opt ? summary_opt->axial_tilt_deg : 23.4f;
    p->gravity_g = summary_opt ? summary_opt->gravity_g : 1.0f;
    p->water_fraction = summary_opt ? summary_opt->water_fraction : 0.65f;
    p->report.greenhouse_c = 14.0f;
    p->report.o2_fraction = 0.21f;
    p->report.magnetic_field = 0.8f;
    p->report.atm_retention = 0.9f;

    if (p->tier == ENG_PLANET_TIER_CLIMATIC) {
        p->gw = 64; p->gh = 32;
        simulate_planet_grid(p);
    } else if (p->tier >= ENG_PLANET_TIER_HYDROLOGICAL) {
        p->gw = 96; p->gh = 48;
        simulate_planet_grid(p);
    }
    return p;
}

void eng_gen_planet_destroy(eng_gen_planet_t *p) {
    if (!p) return;
    free(p->elev_m);
    free(p->temp_c);
    free(p->rain_mm);
    free(p->river_flux);
    free(p->rock_type);
    free(p->ore_mask);
    free(p);
}

eng_planet_tier_t eng_gen_planet_tier(const eng_gen_planet_t *p) { return p ? p->tier : ENG_PLANET_TIER_FAST; }
uint64_t eng_gen_planet_seed(const eng_gen_planet_t *p) { return p ? p->seed : 0ull; }
eng_planet_geo_report_t eng_gen_planet_geo_report(const eng_gen_planet_t *p) {
    eng_planet_geo_report_t z;
    memset(&z, 0, sizeof(z));
    return p ? p->report : z;
}

void eng_gen_planet_sample(const eng_gen_planet_t *p, float lat_deg, float lon_deg, eng_planet_sample_t *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    if (!p) return;
    lat_deg = eng_clampf(lat_deg, -89.9f, 89.9f);
    while (lon_deg < -180.0f) lon_deg += 360.0f;
    while (lon_deg >= 180.0f) lon_deg -= 360.0f;

    eng_vec3_t d = latlon_to_dir(lat_deg, lon_deg);
    if (p->tier == ENG_PLANET_TIER_FAST || !p->elev_m) {
        eval_fast_dir(p, d, out);
        return;
    }

    float fx = ((lon_deg + 180.0f) / 360.0f) * (float)p->gw - 0.5f;
    float fy = ((lat_deg + 90.0f) / 180.0f) * (float)p->gh - 0.5f;
    int x0 = ((int)floorf(fx) % p->gw + p->gw) % p->gw;
    int x1 = (x0 + 1) % p->gw;
    int y0 = (int)floorf(fy); if (y0 < 0) y0 = 0; if (y0 >= p->gh) y0 = p->gh - 1;
    int y1 = (y0 + 1 < p->gh) ? (y0 + 1) : (p->gh - 1);
    float tx = fx - floorf(fx), ty = eng_clampf(fy - (float)y0, 0.0f, 1.0f);

    int i00 = y0 * p->gw + x0, i10 = y0 * p->gw + x1, i01 = y1 * p->gw + x0, i11 = y1 * p->gw + x1;
    float el = eng_lerpf(eng_lerpf(p->elev_m[i00], p->elev_m[i10], tx), eng_lerpf(p->elev_m[i01], p->elev_m[i11], tx), ty);
    float tp = eng_lerpf(eng_lerpf(p->temp_c[i00], p->temp_c[i10], tx), eng_lerpf(p->temp_c[i01], p->temp_c[i11], tx), ty);
    float rn = eng_lerpf(eng_lerpf(p->rain_mm[i00], p->rain_mm[i10], tx), eng_lerpf(p->rain_mm[i01], p->rain_mm[i11], tx), ty);
    float rv = eng_lerpf(eng_lerpf(p->river_flux[i00], p->river_flux[i10], tx), eng_lerpf(p->river_flux[i01], p->river_flux[i11], tx), ty);

    float lat_abs = fabsf(lat_deg);
    out->elevation_m = el;
    out->temp_c = tp;
    out->rainfall_mm = rn;
    out->river_flux = rv;
    out->wind_x = (lat_abs < 30.0f) ? -6.5f : ((lat_abs < 60.0f) ? 8.5f : -4.5f);
    out->wind_z = (lat_deg >= 0.0f) ? -1.8f : 1.8f;
    out->rock_type = p->rock_type[i00];
    out->ore_mask = p->ore_mask[i00];
    out->biome = classify_biome(el, tp, rn, out->rock_type);
    out->fertility = (el > 0.0f) ? eng_clampf((rn / 1100.0f + rv * 0.25f) * (1.0f - fabsf(tp - 18.0f) / 42.0f), 0.0f, 1.0f) : 0.0f;
    out->cave_density = eng_clampf(eng_noise_fbm3d(d.x * 6.0f, d.y * 6.0f, d.z * 6.0f, p->seed ^ 0xCA7Eu, 3, 2.0f, 0.5f) * 0.5f + 0.38f, 0.0f, 1.0f);
}

void eng_gen_planet_sample_dir(const eng_gen_planet_t *p, eng_vec3_t unit_dir, eng_planet_sample_t *out) {
    eng_vec3_t d = eng_v3_norm(unit_dir);
    float lat = asinf(eng_clampf(d.y, -1.0f, 1.0f)) * (180.0f / ENG_PI);
    float lon = atan2f(d.z, d.x) * (180.0f / ENG_PI);
    eng_gen_planet_sample(p, lat, lon, out);
}

void eng_gen_planet_climate_at(const eng_gen_planet_t *p, float lat_deg, float day_of_year,
                               float hour_of_day, eng_climate_state_t *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    eng_planet_sample_t base;
    eng_gen_planet_sample(p, lat_deg, 0.0f, &base);
    float tilt = p ? p->axial_tilt_deg : 23.4f;
    float season_rad = (day_of_year / 365.0f) * 2.0f * ENG_PI;
    float decl = tilt * sinf(season_rad);
    float diurnal = cosf(((hour_of_day - 14.0f) / 24.0f) * 2.0f * ENG_PI);
    out->sun_elevation_deg = eng_clampf(90.0f - fabsf(lat_deg - decl) + diurnal * 38.0f - 28.0f, -60.0f, 90.0f);
    out->local_temp_c = base.temp_c + (lat_deg >= 0.0f ? 1.0f : -1.0f) * sinf(season_rad) * (tilt * 0.45f) + diurnal * 5.5f;
    out->tide_offset_m = 0.85f * sinf((hour_of_day / 12.42f) * 2.0f * ENG_PI);
    float front = eng_noise_perlin2d(day_of_year * 0.14f, lat_deg * 0.05f, p ? p->seed ^ 0xF00Du : 11u);
    out->wind_speed_ms = sqrtf(base.wind_x * base.wind_x + base.wind_z * base.wind_z) * (0.75f + 0.55f * fabsf(front));
    out->rain_intensity = eng_clampf((base.rainfall_mm / 1500.0f) * (front + 0.35f), 0.0f, 1.0f);
}

static eng_vec4_t biome_vertex_color(eng_biome_id_t b, float river_flux) {
    if (river_flux > 0.75f && b >= ENG_BIOME_ICE_SHEET) return (eng_vec4_t){0.14f, 0.38f, 0.58f, 1.0f};
    static const float k_rgb[12][3] = {
        {0.05f, 0.14f, 0.34f}, {0.10f, 0.32f, 0.54f}, {0.88f, 0.92f, 0.96f}, {0.58f, 0.62f, 0.54f},
        {0.18f, 0.36f, 0.22f}, {0.22f, 0.50f, 0.20f}, {0.42f, 0.60f, 0.24f}, {0.80f, 0.68f, 0.42f},
        {0.62f, 0.58f, 0.26f}, {0.10f, 0.42f, 0.14f}, {0.54f, 0.54f, 0.56f}, {0.28f, 0.20f, 0.18f}
    };
    int bi = ((int)b >= 0 && (int)b < 12) ? (int)b : 6;
    return (eng_vec4_t){k_rgb[bi][0], k_rgb[bi][1], k_rgb[bi][2], 1.0f};
}

bool eng_gen_planet_build_chunk(const eng_gen_planet_t *p, int32_t cx, int32_t cz,
                                float chunk_size_m, int grid_res,
                                eng_mesh_data_t *out_mesh, eng_planet_sample_t *out_center_sample) {
    if (!p || !out_mesh || chunk_size_m <= 1.0f) return false;
    if (grid_res < 4) grid_res = 4;
    if (grid_res > 48) grid_res = 48;
    eng_mesh_data_init(out_mesh);

    int stride = grid_res + 1;
    size_t vcount = (size_t)stride * (size_t)stride;
    size_t icount = (size_t)grid_res * (size_t)grid_res * 6u;
    out_mesh->verts = (eng_vertex_t *)calloc(vcount, sizeof(eng_vertex_t));
    out_mesh->indices = (uint32_t *)malloc(icount * sizeof(uint32_t));
    if (!out_mesh->verts || !out_mesh->indices) {
        eng_mesh_data_free(out_mesh);
        return false;
    }
    out_mesh->vert_cap = vcount;
    out_mesh->idx_cap = icount;

    /* Evaluate exact world coordinates at grid vertices so adjacent chunks (cx,cz) and (cx+1,cz) share identical edges */
    float step = chunk_size_m / (float)grid_res;
    float deg_per_m = 0.0025f;
    for (int j = 0; j < stride; j++) {
        for (int i = 0; i < stride; i++) {
            float wx = (float)cx * chunk_size_m + (float)i * step;
            float wz = (float)cz * chunk_size_m + (float)j * step;
            eng_planet_sample_t s;
            eng_gen_planet_sample(p, wz * deg_per_m, wx * deg_per_m, &s);
            float meso = eng_noise_fbm3d(wx * 0.025f, 0.0f, wz * 0.025f, p->seed ^ 0xC40Cu, 3, 2.0f, 0.5f) * 2.4f;
            float wy = s.elevation_m * 0.006f + meso;
            if (s.river_flux > 0.75f && wy > -0.3f) wy -= 0.75f;
            eng_vec4_t col = biome_vertex_color(s.biome, s.river_flux);
            eng_vertex_t *vt = &out_mesh->verts[out_mesh->vert_count++];
            vt->pos[0] = (float)i * step;
            vt->pos[1] = wy;
            vt->pos[2] = (float)j * step;
            vt->norm[0] = 0.0f; vt->norm[1] = 1.0f; vt->norm[2] = 0.0f;
            vt->uv[0] = (float)i / (float)grid_res;
            vt->uv[1] = (float)j / (float)grid_res;
            vt->color[0] = col.x; vt->color[1] = col.y; vt->color[2] = col.z; vt->color[3] = 1.0f;
            vt->weights[0] = 1.0f;
        }
    }
    /* Smooth finite-difference vertex normals */
    for (int j = 0; j < stride; j++) {
        for (int i = 0; i < stride; i++) {
            int i0 = i > 0 ? i - 1 : i, i1 = i + 1 < stride ? i + 1 : i;
            int j0 = j > 0 ? j - 1 : j, j1 = j + 1 < stride ? j + 1 : j;
            float dx = out_mesh->verts[j * stride + i1].pos[1] - out_mesh->verts[j * stride + i0].pos[1];
            float dz = out_mesh->verts[j1 * stride + i].pos[1] - out_mesh->verts[j0 * stride + i].pos[1];
            eng_vec3_t n = eng_v3_norm(eng_v3(-dx, 2.0f * step, -dz));
            eng_vertex_t *vt = &out_mesh->verts[j * stride + i];
            vt->norm[0] = n.x; vt->norm[1] = n.y; vt->norm[2] = n.z;
        }
    }
    for (int j = 0; j < grid_res; j++) {
        for (int i = 0; i < grid_res; i++) {
            uint32_t a = (uint32_t)(j * stride + i);
            uint32_t b = a + 1u;
            uint32_t c = a + (uint32_t)stride;
            uint32_t d = c + 1u;
            out_mesh->indices[out_mesh->idx_count++] = a;
            out_mesh->indices[out_mesh->idx_count++] = c;
            out_mesh->indices[out_mesh->idx_count++] = b;
            out_mesh->indices[out_mesh->idx_count++] = b;
            out_mesh->indices[out_mesh->idx_count++] = c;
            out_mesh->indices[out_mesh->idx_count++] = d;
        }
    }
    if (out_center_sample) {
        float mwx = ((float)cx + 0.5f) * chunk_size_m;
        float mwz = ((float)cz + 0.5f) * chunk_size_m;
        eng_gen_planet_sample(p, mwz * deg_per_m, mwx * deg_per_m, out_center_sample);
    }
    return true;
}

/* ==========================================================================
 * 4. Biologically Accurate & Fantastical Flora, Fauna & Ecosystems
 * ========================================================================== */
eng_bio_env_t eng_bio_env_default(void) {
    return (eng_bio_env_t){
        .gravity_g = 1.0f, .star_temp_k = 5778.0f, .temp_c = 18.0f,
        .moisture = 0.6f, .atm_pressure = 1.0f, .fantasy = 0.0f
    };
}

void eng_gen_species(uint64_t seed, bool is_flora, const eng_bio_env_t *env_opt, eng_gen_species_t *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    eng_bio_env_t env = env_opt ? *env_opt : eng_bio_env_default();
    float g = eng_clampf(env.gravity_g, 0.15f, 3.0f);
    float fan = eng_clampf(env.fantasy, 0.0f, 1.0f);

    out->seed = seed ? seed : 77ull;
    out->is_flora = is_flora;
    eng_rng_t rng;
    eng_rng_seed(&rng, eng_seed_derive(out->seed, is_flora ? 0x464C4F52u : 0x4641554Eu, 0));
    eng_gen_name(NULL, out->seed, ENG_NAME_SPECIES, out->name, sizeof(out->name));
    out->fantastical = (fan > 0.05f && eng_rng_float01(&rng) < fan);

    if (is_flora) {
        snprintf(out->diet, sizeof(out->diet), "%s", out->fantastical && eng_rng_float01(&rng) < 0.35f ? "carnivorous" : "autotroph");
        /* Photopigment shift by stellar Wien temperature (M-dwarf dark crimson -> G-star emerald -> F/A-star cyan) */
        if (env.star_temp_k < 3800.0f) {
            out->primary_rgb = eng_v3(0.36f, 0.10f, 0.14f);
        } else if (env.star_temp_k > 6700.0f) {
            out->primary_rgb = eng_v3(0.32f, 0.72f, 0.78f);
        } else {
            out->primary_rgb = eng_v3(0.18f, 0.56f, 0.22f);
        }
        out->accent_rgb = eng_v3(0.45f, 0.30f, 0.16f);

        if (out->fantastical) {
            bool crys = eng_rng_float01(&rng) < 0.5f;
            out->flora_style = crys ? ENG_FLORA_CRYSTAL : ENG_FLORA_FUNGUS;
            snprintf(out->integument, sizeof(out->integument), "%s", crys ? "crystal" : "fungal");
            snprintf(out->harvest_mat, sizeof(out->harvest_mat), "%s", crys ? "crystal_shard" : "glow_spore");
            snprintf(out->element, sizeof(out->element), "%s", crys ? "astral" : "caustic");
            out->primary_rgb = crys ? eng_v3(0.38f, 0.85f, 0.96f) : eng_v3(0.75f, 0.24f, 0.86f);
        } else {
            if (env.moisture < 0.25f) out->flora_style = ENG_FLORA_CACTUS;
            else if (env.temp_c < 8.0f) out->flora_style = ENG_FLORA_CONIFER;
            else if (env.temp_c > 24.0f) out->flora_style = ENG_FLORA_PALM;
            else out->flora_style = ENG_FLORA_BROADLEAF;
            snprintf(out->integument, sizeof(out->integument), "bark");
            snprintf(out->harvest_mat, sizeof(out->harvest_mat), "%s", env.moisture < 0.25f ? "fiber" : "wood");
            snprintf(out->element, sizeof(out->element), "none");
        }
        /* Hydraulic transpiration height scales inversely with gravity */
        out->height_m = eng_clampf((1.8f + 5.5f * env.moisture) / sqrtf(g), 0.7f, 14.0f);
        out->mass_kg = out->height_m * out->height_m * 18.0f;
        out->health = 30.0f + out->height_m * 12.0f;
        return;
    }

    /* Fauna: gravity/Bergmann scaling + trophic niche + optional mythical dragon/elemental traits */
    float cold_bonus = eng_clampf((18.0f - env.temp_c) / 35.0f, -0.25f, 0.55f);
    out->mass_kg = eng_clampf(eng_rng_rangef(&rng, 12.0f, 380.0f) * (1.0f + cold_bonus) / powf(g, 1.15f), 2.0f, 1800.0f);
    out->height_m = eng_clampf(0.45f * powf(out->mass_kg, 0.30f) / powf(g, 0.25f), 0.35f, 4.8f);
    out->nocturnal = env.temp_c > 32.0f || eng_rng_float01(&rng) < 0.25f;
    out->aquatic = env.moisture > 0.92f || eng_rng_float01(&rng) < 0.12f;

    static const char *const k_diets[4] = {"herbivore", "omnivore", "predator", "scavenger"};
    snprintf(out->diet, sizeof(out->diet), "%s", k_diets[eng_rng_u32(&rng) & 3u]);

    if (out->aquatic) {
        out->animal_arch = ENG_ANIMAL_AQUATIC;
        snprintf(out->integument, sizeof(out->integument), "scales");
    } else if (out->fantastical) {
        int fpick = (int)(eng_rng_u32(&rng) % 3u);
        out->animal_arch = (fpick == 0) ? ENG_ANIMAL_QUADRUPED : (fpick == 1 ? ENG_ANIMAL_SERPENTINE : ENG_ANIMAL_AVIAN);
        out->has_wings = true;
        out->wing_span_m = out->height_m * eng_rng_rangef(&rng, 1.8f, 3.0f);
        out->horn_size = eng_rng_rangef(&rng, 0.55f, 1.4f);
        static const char *const k_elems[4] = {"pyro", "cryo", "voltaic", "caustic"};
        static const char *const k_mats[4] = {"ember_gland", "frost_scale", "storm_horn", "venom_sac"};
        int ei = (int)(eng_rng_u32(&rng) & 3u);
        snprintf(out->element, sizeof(out->element), "%s", k_elems[ei]);
        snprintf(out->harvest_mat, sizeof(out->harvest_mat), "%s", k_mats[ei]);
        snprintf(out->integument, sizeof(out->integument), "dragonscale");
        out->primary_rgb = (ei == 0) ? eng_v3(0.72f, 0.16f, 0.10f) : (ei == 1 ? eng_v3(0.55f, 0.80f, 0.95f)
                         : (ei == 2 ? eng_v3(0.24f, 0.34f, 0.78f) : eng_v3(0.26f, 0.68f, 0.20f)));
        out->accent_rgb = eng_v3(0.95f, 0.76f, 0.25f);
    } else {
        int ap = (int)(eng_rng_u32(&rng) % 5u);
        out->animal_arch = (ap == 0) ? ENG_ANIMAL_QUADRUPED : (ap == 1 ? ENG_ANIMAL_BIPED
                         : (ap == 2 ? ENG_ANIMAL_AVIAN : (ap == 3 ? ENG_ANIMAL_INSECTOID : ENG_ANIMAL_SERPENTINE)));
        out->has_wings = (out->animal_arch == ENG_ANIMAL_AVIAN && (env.atm_pressure / g) >= 0.45f);
        out->wing_span_m = out->has_wings ? (out->height_m * 1.5f) : 0.0f;
        out->horn_size = (out->animal_arch == ENG_ANIMAL_QUADRUPED && eng_rng_float01(&rng) < 0.45f) ? 0.45f : 0.0f;
        snprintf(out->element, sizeof(out->element), "none");
        snprintf(out->integument, sizeof(out->integument), "%s",
                 env.temp_c < 8.0f ? "fur" : (out->animal_arch == ENG_ANIMAL_AVIAN ? "feathers"
                 : (out->animal_arch == ENG_ANIMAL_INSECTOID ? "chitin" : "scales")));
        snprintf(out->harvest_mat, sizeof(out->harvest_mat), "%s",
                 out->animal_arch == ENG_ANIMAL_INSECTOID ? "chitin" : "hide");
        out->primary_rgb = eng_v3(eng_rng_rangef(&rng, 0.22f, 0.72f), eng_rng_rangef(&rng, 0.18f, 0.58f), eng_rng_rangef(&rng, 0.12f, 0.42f));
        out->accent_rgb = eng_v3(eng_rng_rangef(&rng, 0.45f, 0.90f), eng_rng_rangef(&rng, 0.38f, 0.85f), eng_rng_rangef(&rng, 0.25f, 0.75f));
    }

    if (out->aquatic) {
        snprintf(out->element, sizeof(out->element), "none");
        snprintf(out->harvest_mat, sizeof(out->harvest_mat), "scale");
        out->primary_rgb = eng_v3(0.16f, 0.44f, 0.62f);
        out->accent_rgb = eng_v3(0.72f, 0.86f, 0.92f);
    }
    out->speed_ms = eng_clampf((3.2f + (strcmp(out->diet, "predator") == 0 ? 3.5f : 1.4f)) / sqrtf(g), 1.5f, 16.0f);
    out->health = 25.0f + sqrtf(out->mass_kg) * 7.5f + (out->fantastical ? 65.0f : 0.0f);
}

/* ==========================================================================
 * 5. Civilization History, Human Behaviour, Dynasties, Religions & Quests
 * ========================================================================== */
static void roll_ruler(const eng_lang_t *lang, uint64_t seed, int year, const char *gov, eng_hist_ruler_t *r) {
    memset(r, 0, sizeof(*r));
    r->seed = seed;
    eng_rng_t rng;
    eng_rng_seed(&rng, seed);
    eng_gen_name(lang, seed, ENG_NAME_PERSON, r->name, sizeof(r->name));
    const char *title = (strcmp(gov, "empire") == 0) ? "Emperor"
                      : (strcmp(gov, "theocracy") == 0) ? "High Priest"
                      : (strcmp(gov, "republic") == 0) ? "Consul"
                      : (strcmp(gov, "federation") == 0) ? "Chancellor" : "King";
    snprintf(r->title, sizeof(r->title), "%s", title);
    r->ambition = eng_rng_float01(&rng);
    r->honor = eng_rng_float01(&rng);
    r->empathy = eng_rng_float01(&rng);
    r->zeal = eng_rng_float01(&rng);
    r->curiosity = eng_rng_float01(&rng);
    r->born_year = year - 22 - (int)(eng_rng_u32(&rng) % 18u);
    r->reign_start = year;
    r->alive = true;
}

static void push_hist_event(eng_gen_history_t *h, int year, uint8_t kind, int pa, int pb, int sid, const char *msg) {
    if (h->event_count >= ENG_HIST_MAX_EVENTS) return;
    eng_hist_event_t *ev = &h->events[h->event_count++];
    ev->year = year; ev->kind = kind; ev->polity_a = pa; ev->polity_b = pb; ev->settlement_id = sid;
    snprintf(ev->summary, sizeof(ev->summary), "%s", msg);
}

void eng_gen_history_simulate(uint64_t seed, const eng_gen_planet_t *planet_opt,
                              int years, int max_polities, eng_gen_history_t *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    out->seed = seed ? seed : 2026ull;
    if (years < 10) years = 10;
    if (years > 5000) years = 5000;
    if (max_polities < 2) max_polities = 2;
    if (max_polities > ENG_HIST_MAX_POLITIES) max_polities = ENG_HIST_MAX_POLITIES;
    out->years_simulated = years;

    eng_rng_t rng;
    eng_rng_seed(&rng, eng_seed_derive(out->seed, 0x48495354u, 0));

    static const char *const k_govs[6] = {"kingdom", "empire", "republic", "theocracy", "tribe", "federation"};
    static const char *const k_tenets[6] = {"martial", "mercantile", "ascetic", "scholarly", "ecological", "mystic"};
    static const char *const k_myths[4] = {
        "Forged from the First Star's ember", "Raised from the Primeval Flood",
        "Spoken into orbit by the Sky-Architects", "Carved from the World-Titan's ribs"
    };

    /* 1. Found initial polities & geography-scored capitals */
    out->polity_count = max_polities;
    for (int i = 0; i < out->polity_count; i++) {
        eng_hist_polity_t *po = &out->polities[i];
        po->seed = eng_seed_derive(out->seed, 0x504F4C59u, (uint64_t)i);
        eng_gen_language(po->seed, &po->lang);
        eng_gen_name(&po->lang, po->seed, ENG_NAME_POLITY, po->name, sizeof(po->name));
        snprintf(po->gov_type, sizeof(po->gov_type), "%s", k_govs[eng_rng_u32(&rng) % 6u]);
        roll_ruler(&po->lang, eng_seed_derive(po->seed, 0x52554C45u, 0), 0, po->gov_type, &po->ruler);
        po->banner_primary = eng_v3(eng_rng_rangef(&rng, 0.15f, 0.90f), eng_rng_rangef(&rng, 0.15f, 0.85f), eng_rng_rangef(&rng, 0.15f, 0.90f));
        po->banner_accent = eng_v3(eng_rng_rangef(&rng, 0.70f, 1.0f), eng_rng_rangef(&rng, 0.65f, 0.98f), eng_rng_rangef(&rng, 0.25f, 0.95f));
        po->heraldry_charge = (uint8_t)(eng_rng_u32(&rng) & 7u);
        po->treasury = 350 + (int)(eng_rng_u32(&rng) % 400u);
        po->army = 80 + (int)(eng_rng_u32(&rng) % 140u);
        po->tech_era = (strcmp(po->gov_type, "federation") == 0) ? 4 : 1;
        po->active = true;

        /* Pick best fertile/river/coastal site from 12 candidate spots */
        float best_lat = 0.0f, best_lon = 0.0f, best_sc = -1e9f;
        eng_planet_sample_t best_samp;
        memset(&best_samp, 0, sizeof(best_samp));
        for (int c = 0; c < 12; c++) {
            float clat = eng_rng_rangef(&rng, -58.0f, 58.0f);
            float clon = eng_rng_rangef(&rng, -170.0f, 170.0f);
            eng_planet_sample_t s;
            if (planet_opt) {
                eng_gen_planet_sample(planet_opt, clat, clon, &s);
            } else {
                memset(&s, 0, sizeof(s));
                s.elevation_m = 120.0f; s.fertility = 0.7f; s.river_flux = 0.4f; s.ore_mask = ENG_ORE_IRON;
            }
            float sc = (s.elevation_m > 0.0f ? 2.0f : -5.0f) + s.fertility * 3.0f + s.river_flux * 2.5f + (s.ore_mask ? 1.2f : 0.0f);
            if (sc > best_sc) { best_sc = sc; best_lat = clat; best_lon = clon; best_samp = s; }
        }
        int sid = out->settlement_count++;
        eng_hist_settlement_t *st = &out->settlements[sid];
        st->seed = eng_seed_derive(po->seed, 0x53455454u, (uint64_t)sid);
        eng_gen_name(&po->lang, st->seed, ENG_NAME_PLACE, st->name, sizeof(st->name));
        st->polity_id = i;
        st->lat_deg = best_lat; st->lon_deg = best_lon;
        st->population = 1200 + (int)(eng_rng_u32(&rng) % 2500u);
        st->tier = (po->tech_era >= 4) ? 5 : 3;
        st->coastal = (best_samp.elevation_m < 220.0f);
        st->on_river = (best_samp.river_flux > 0.25f);
        st->ore_mask = best_samp.ore_mask;
        po->capital_settlement = sid;

        char buf[96];
        snprintf(buf, sizeof(buf), "%s %s founded %s at %s.", po->ruler.title, po->ruler.name, po->name, st->name);
        push_hist_event(out, 0, 0, i, -1, sid, buf);
    }

    /* 2. Found initial religions */
    out->religion_count = (out->polity_count < 3) ? out->polity_count : 3;
    for (int r = 0; r < out->religion_count; r++) {
        eng_hist_religion_t *rel = &out->religions[r];
        rel->seed = eng_seed_derive(out->seed, 0x52454C49u, (uint64_t)r);
        eng_gen_name(&out->polities[r].lang, rel->seed, ENG_NAME_RELIGION, rel->name, sizeof(rel->name));
        snprintf(rel->tenet, sizeof(rel->tenet), "%s", k_tenets[eng_rng_u32(&rng) % 6u]);
        snprintf(rel->myth_origin, sizeof(rel->myth_origin), "%s", k_myths[eng_rng_u32(&rng) & 3u]);
        rel->founder_polity = r;
        rel->schism_from = -1;
        rel->holy_settlement = out->polities[r].capital_settlement;
    }
    for (int i = 0; i < out->polity_count; i++) out->polities[i].religion_id = i % out->religion_count;

    /* 3. Connect nearest neighboring settlements with road/trade links */
    for (int i = 0; i < out->settlement_count; i++) {
        int best_j = -1;
        float best_d = 1e9f;
        for (int j = 0; j < out->settlement_count; j++) {
            if (i == j) continue;
            float dlat = out->settlements[i].lat_deg - out->settlements[j].lat_deg;
            float dlon = out->settlements[i].lon_deg - out->settlements[j].lon_deg;
            float d2 = dlat * dlat + dlon * dlon;
            if (d2 < best_d) { best_d = d2; best_j = j; }
        }
        if (best_j >= 0 && out->settlements[i].road_count < 4) {
            out->settlements[i].road_links[out->settlements[i].road_count++] = best_j;
        }
    }

    /* 4. Step historical decades driven by ruler behavioural traits */
    int step_y = (years > 400) ? 20 : 10;
    for (int y = step_y; y <= years; y += step_y) {
        for (int i = 0; i < out->polity_count; i++) {
            eng_hist_polity_t *po = &out->polities[i];
            if (!po->active) continue;
            eng_hist_settlement_t *cap = &out->settlements[po->capital_settlement];
            po->treasury += (int)(cap->population / 25) + (cap->ore_mask ? 45 : 10);
            po->army += (int)(cap->population / 180);
            cap->population += 120 + (int)(po->ruler.empathy * 220.0f);

            /* Dynastic succession when ruler ages out */
            if (y - po->ruler.born_year > 62) {
                roll_ruler(&po->lang, eng_seed_derive(po->seed, 0x52554C45u, (uint64_t)y), y, po->gov_type, &po->ruler);
                char msg[96];
                snprintf(msg, sizeof(msg), "%s %s ascended the throne of %s.", po->ruler.title, po->ruler.name, po->name);
                push_hist_event(out, y, 1, i, -1, po->capital_settlement, msg);
            }

            /* Ambitious ruler wages war or founds colony; zealous ruler sparks schism; curious ruler enters golden age */
            float roll = eng_rng_float01(&rng);
            if (po->ruler.ambition > 0.62f && roll < 0.28f && out->polity_count > 1) {
                int target = (i + 1 + (int)(eng_rng_u32(&rng) % (uint32_t)(out->polity_count - 1))) % out->polity_count;
                eng_hist_polity_t *foe = &out->polities[target];
                if (foe->active) {
                    bool win = po->army > foe->army;
                    eng_hist_polity_t *loser = win ? foe : po;
                    loser->army = loser->army / 2 + 20;
                    loser->treasury = loser->treasury / 2;
                    char msg[96];
                    snprintf(msg, sizeof(msg), "%s %s waged war on %s (%s prevailed).",
                             po->ruler.title, po->ruler.name, foe->name, win ? po->name : foe->name);
                    push_hist_event(out, y, 2, i, target, foe->capital_settlement, msg);
                    if (win && po->army > foe->army * 2 && out->settlement_count < ENG_HIST_MAX_SETTLEMENTS) {
                        int rsid = out->settlement_count++;
                        eng_hist_settlement_t *ruin = &out->settlements[rsid];
                        ruin->seed = eng_seed_derive(po->seed, 0x5255494Eu, (uint64_t)y);
                        eng_gen_name(&foe->lang, ruin->seed, ENG_NAME_PLACE, ruin->name, sizeof(ruin->name));
                        ruin->polity_id = target;
                        ruin->lat_deg = out->settlements[foe->capital_settlement].lat_deg + 1.5f;
                        ruin->lon_deg = out->settlements[foe->capital_settlement].lon_deg - 1.5f;
                        ruin->ruined = true;
                        ruin->tier = 2;
                        snprintf(msg, sizeof(msg), "Siege left %s in ruins during the %s campaign.", ruin->name, po->name);
                        push_hist_event(out, y, 7, i, target, rsid, msg);
                    }
                }
            } else if (po->ruler.zeal > 0.72f && out->religion_count < ENG_HIST_MAX_RELIGIONS && roll < 0.35f) {
                int rid = out->religion_count++;
                eng_hist_religion_t *rel = &out->religions[rid];
                rel->seed = eng_seed_derive(po->seed, 0x53434849u, (uint64_t)y);
                eng_gen_name(&po->lang, rel->seed, ENG_NAME_RELIGION, rel->name, sizeof(rel->name));
                snprintf(rel->tenet, sizeof(rel->tenet), "%s", k_tenets[eng_rng_u32(&rng) % 6u]);
                snprintf(rel->myth_origin, sizeof(rel->myth_origin), "%s", k_myths[eng_rng_u32(&rng) & 3u]);
                rel->founder_polity = i;
                rel->schism_from = po->religion_id;
                rel->holy_settlement = po->capital_settlement;
                po->religion_id = rid;
                char msg[96];
                snprintf(msg, sizeof(msg), "Doctrinal schism birthed %s in %s.", rel->name, cap->name);
                push_hist_event(out, y, 5, i, -1, po->capital_settlement, msg);
            } else if (po->ruler.curiosity > 0.65f && roll < 0.30f) {
                if (po->tech_era < 4) po->tech_era++;
                char art[32];
                eng_gen_name(&po->lang, eng_seed_derive(po->seed, 0x41525449u, (uint64_t)y), ENG_NAME_ARTIFACT, art, sizeof(art));
                char msg[96];
                snprintf(msg, sizeof(msg), "Golden age in %s forged %s.", cap->name, art);
                push_hist_event(out, y, 6, i, -1, po->capital_settlement, msg);
            }
        }
    }

    /* 5. Synthesize history-grounded playable quests from simulated events & ruins */
    for (int i = 0; i < out->polity_count && out->quest_count < ENG_HIST_MAX_QUESTS; i++) {
        eng_hist_quest_t *q = &out->quests[out->quest_count++];
        q->seed = eng_seed_derive(out->seed, 0x51554553u, (uint64_t)i);
        q->target_settlement = out->polities[i].capital_settlement;
        q->reward_gold = 180 + (int)(eng_rng_u32(&rng) % 650u);
        char sname[32], rtitle[16], rname[32], art[32];
        snprintf(sname, sizeof(sname), "%s", out->settlements[q->target_settlement].name);
        snprintf(rtitle, sizeof(rtitle), "%s", out->polities[i].ruler.title);
        snprintf(rname, sizeof(rname), "%s", out->polities[i].ruler.name);
        eng_gen_name(&out->polities[i].lang, q->seed, ENG_NAME_ARTIFACT, art, sizeof(art));
        if ((i & 1) == 0) {
            snprintf(q->kind, sizeof(q->kind), "recover_relic");
            snprintf(q->title, sizeof(q->title), "Recover %.36s", art);
            snprintf(q->summary, sizeof(q->summary), "%.15s %.24s seeks %.24s lost near %.24s.", rtitle, rname, art, sname);
        } else {
            snprintf(q->kind, sizeof(q->kind), "explore_ruin");
            snprintf(q->title, sizeof(q->title), "Chronicle of %.30s", sname);
            snprintf(q->summary, sizeof(q->summary), "Investigate ancient records and threats surrounding %.30s.", sname);
        }
    }
}
