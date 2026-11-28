#include "engine/eng_gen.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ==========================================================================
 * 6. Walkable Multi-Story Buildings, Settlements & Vehicles (BFS-Verified)
 * ========================================================================== */
static int add_room(eng_gen_building_t *b, int fl, float x, float y, float z, float w, float h, float d, const char *role) {
    if (b->room_count >= ENG_BLDG_MAX_ROOMS) return -1;
    int id = b->room_count++;
    eng_gen_room_t *r = &b->rooms[id];
    r->floor = fl; r->x = x; r->y = y; r->z = z; r->w = w; r->h = h; r->d = d;
    snprintf(r->role, sizeof(r->role), "%s", role);
    return id;
}

static void add_door(eng_gen_building_t *b, int fl, int ra, int rb, float x, float y, float z, float w, float h, bool axis_x) {
    if (b->door_count >= ENG_BLDG_MAX_DOORS) return;
    eng_gen_door_t *dr = &b->doors[b->door_count++];
    dr->floor = fl; dr->room_a = ra; dr->room_b = rb;
    dr->x = x; dr->y = y; dr->z = z; dr->width = w; dr->height = h; dr->axis_x = axis_x;
}

static void add_prop(eng_gen_building_t *b, int fl, float x, float y, float z, float sx, float sy, float sz,
                     const char *kind, eng_vec3_t col) {
    if (b->prop_count >= ENG_BLDG_MAX_PROPS) return;
    eng_gen_prop_t *pr = &b->props[b->prop_count++];
    pr->floor = fl; pr->x = x; pr->y = y; pr->z = z; pr->sx = sx; pr->sy = sy; pr->sz = sz;
    snprintf(pr->kind, sizeof(pr->kind), "%s", kind);
    pr->color = col;
}

static void add_light_slot(eng_gen_building_t *b, float x, float y, float z, eng_vec3_t col, float range) {
    if (b->light_count >= ENG_BLDG_MAX_LIGHTS) return;
    eng_gen_light_slot_t *lt = &b->lights[b->light_count++];
    lt->x = x; lt->y = y; lt->z = z; lt->color = col; lt->range = range;
}

static bool verify_building_bfs(const eng_gen_building_t *b) {
    if (b->room_count <= 0) return false;
    bool vis[ENG_BLDG_MAX_ROOMS];
    int q[ENG_BLDG_MAX_ROOMS];
    memset(vis, 0, sizeof(vis));
    int qh = 0, qt = 0;
    for (int i = 0; i < b->door_count; i++) {
        if (b->doors[i].room_a == -1 && b->doors[i].room_b >= 0 && b->doors[i].room_b < b->room_count && !vis[b->doors[i].room_b]) {
            vis[b->doors[i].room_b] = true;
            q[qt++] = b->doors[i].room_b;
        }
    }
    while (qh < qt) {
        int cur = q[qh++];
        for (int i = 0; i < b->door_count; i++) {
            int ra = b->doors[i].room_a, rb = b->doors[i].room_b;
            int nxt = (ra == cur) ? rb : ((rb == cur) ? ra : -1);
            if (nxt >= 0 && nxt < b->room_count && !vis[nxt]) {
                vis[nxt] = true;
                q[qt++] = nxt;
            }
        }
    }
    return qt == b->room_count;
}

void eng_gen_building_plan(uint64_t seed, const char *kind, eng_gen_building_t *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    out->seed = seed ? seed : 42ull;
    const char *k = (kind && kind[0]) ? kind : "tavern";
    snprintf(out->kind, sizeof(out->kind), "%s", k);
    eng_rng_t rng;
    eng_rng_seed(&rng, eng_seed_str(out->seed, k));

    bool is_scifi = (strcmp(k, "space_station") == 0 || strcmp(k, "bunker") == 0 || strcmp(k, "skyscraper") == 0);
    bool is_grand = (strcmp(k, "castle") == 0 || strcmp(k, "space_station") == 0 || strcmp(k, "manor") == 0 || strcmp(k, "skyscraper") == 0);

    out->prefer_pocket = is_grand;
    out->floors = (strcmp(k, "cottage") == 0 || strcmp(k, "smithy") == 0) ? 1
                : (strcmp(k, "watchtower") == 0 || strcmp(k, "skyscraper") == 0) ? 3 : 2;
    float fh = is_scifi ? 3.4f : 3.2f;
    out->width  = is_grand ? eng_rng_rangef(&rng, 14.0f, 20.0f) : eng_rng_rangef(&rng, 7.0f, 11.0f);
    out->depth  = is_grand ? eng_rng_rangef(&rng, 14.0f, 22.0f) : eng_rng_rangef(&rng, 7.0f, 12.0f);
    out->height = (float)out->floors * fh;

    if (is_scifi) {
        out->wall_rgb  = eng_v3(0.46f, 0.50f, 0.56f);
        out->roof_rgb  = eng_v3(0.28f, 0.34f, 0.42f);
        out->floor_rgb = eng_v3(0.22f, 0.25f, 0.30f);
    } else if (strcmp(k, "castle") == 0 || strcmp(k, "watchtower") == 0 || strcmp(k, "temple") == 0) {
        out->wall_rgb  = eng_v3(0.56f, 0.54f, 0.50f);
        out->roof_rgb  = eng_v3(0.32f, 0.36f, 0.44f);
        out->floor_rgb = eng_v3(0.38f, 0.36f, 0.34f);
    } else {
        out->wall_rgb  = eng_v3(0.62f, 0.52f, 0.40f);
        out->roof_rgb  = eng_v3(0.48f, 0.24f, 0.16f);
        out->floor_rgb = eng_v3(0.42f, 0.30f, 0.19f);
    }

    static const char *const k_med_roles[6] = {"foyer", "great_hall", "kitchen", "armory", "solar", "library"};
    static const char *const k_sci_roles[6] = {"airlock", "command_deck", "medbay", "hydroponics", "crew_hab", "reactor"};
    static const char *const k_med_props[6] = {"table", "hearth", "table", "anvil", "bed", "bookshelf"};
    static const char *const k_sci_props[6] = {"crate", "console", "med_pod", "planter", "bunk", "reactor_core"};

    int prev_stair_room = -1;
    for (int f = 0; f < out->floors; f++) {
        float y0 = (float)f * fh;
        float hw = out->width * 0.5f;
        float hd = out->depth * 0.5f;
        int r_main = add_room(out, f, -hw * 0.5f, y0, 0.0f, hw, fh, out->depth,
                              is_scifi ? k_sci_roles[(f * 2) % 6] : (f == 0 ? (strcmp(k, "castle") == 0 ? "great_hall" : k_med_roles[0]) : k_med_roles[(f * 2) % 6]));
        int r_side = add_room(out, f,  hw * 0.5f, y0, -hd * 0.5f, hw, fh, hd,
                              is_scifi ? k_sci_roles[(f * 2 + 1) % 6] : k_med_roles[(f * 2 + 1) % 6]);
        int r_back = add_room(out, f,  hw * 0.5f, y0,  hd * 0.5f, hw, fh, hd,
                              is_scifi ? k_sci_roles[(f * 2 + 2) % 6] : k_med_roles[(f * 2 + 2) % 6]);

        if (f == 0) {
            /* Exterior main entrance on +Z facade into r_main */
            add_door(out, 0, -1, r_main, -hw * 0.5f, 1.15f, hd, 1.4f, 2.3f, true);
        } else if (prev_stair_room >= 0) {
            /* Stairwell / lift connecting floor f-1 to floor f */
            add_door(out, f, prev_stair_room, r_main, -hw * 0.5f, y0, 0.0f, 1.6f, fh, true);
            add_prop(out, f - 1, -hw * 0.72f, (float)(f - 1) * fh + 0.5f, -hd * 0.65f, 1.3f, 1.0f, 2.0f, "stairs", out->floor_rgb);
        }
        prev_stair_room = r_main;

        /* Connect interior rooms on floor f cleanly */
        add_door(out, f, r_main, r_side, 0.0f, y0 + 1.15f, -hd * 0.5f, 1.3f, 2.2f, false);
        add_door(out, f, r_main, r_back, 0.0f, y0 + 1.15f,  hd * 0.5f, 1.3f, 2.2f, false);
        add_door(out, f, r_side, r_back, hw * 0.5f, y0 + 1.15f, 0.0f, 1.3f, 2.2f, true);

        /* Non-blocking furniture anchored toward room outer corners + warm/cool interior lights */
        eng_vec3_t lcol = is_scifi ? eng_v3(1.4f, 1.8f, 2.3f) : eng_v3(2.4f, 1.65f, 0.95f);
        add_light_slot(out, -hw * 0.5f, y0 + fh - 0.55f, 0.0f, lcol, out->width * 0.95f);
        add_light_slot(out,  hw * 0.5f, y0 + fh - 0.55f, -hd * 0.4f, lcol, out->width * 0.85f);

        int ri[3] = {r_main, r_side, r_back};
        for (int m = 0; m < 3; m++) {
            const eng_gen_room_t *rm = &out->rooms[ri[m]];
            int pidx = (f * 3 + m) % 6;
            const char *pk = is_scifi ? k_sci_props[pidx] : k_med_props[pidx];
            eng_vec3_t pcol = is_scifi ? eng_v3(0.28f, 0.72f, 0.92f) : eng_v3(0.54f, 0.36f, 0.20f);
            float ox = (m == 0) ? (-rm->w * 0.28f) : (rm->w * 0.24f);
            float oz = (m == 2) ? ( rm->d * 0.22f) : (-rm->d * 0.22f);
            add_prop(out, f, rm->x + ox, y0 + 0.55f, rm->z + oz, 1.3f, 1.1f, 0.9f, pk, pcol);
        }
    }
    out->all_rooms_reachable = verify_building_bfs(out);
}

void eng_gen_settlement_plan(uint64_t seed, const char *kind, eng_gen_settlement_t *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    out->seed = seed ? seed : 42ull;
    const char *k = (kind && kind[0]) ? kind : "village";
    snprintf(out->kind, sizeof(out->kind), "%s", k);
    eng_rng_t rng;
    eng_rng_seed(&rng, eng_seed_str(out->seed, k));

    bool is_space = (strcmp(k, "spaceport") == 0);
    bool is_walled = (strcmp(k, "walled_town") == 0 || strcmp(k, "castle_town") == 0 || strcmp(k, "city") == 0);
    int n_lots = (strcmp(k, "camp") == 0) ? 4
               : (strcmp(k, "village") == 0) ? 7
               : (strcmp(k, "city") == 0 || is_space) ? 14 : 10;
    out->radius_m = 16.0f + (float)n_lots * 2.4f;
    out->has_walls = is_walled;
    out->wall_height_m = is_walled ? 5.0f : 0.0f;

    static const char *const k_med_lots[6] = {"cottage", "tavern", "smithy", "temple", "manor", "watchtower"};
    static const char *const k_sci_lots[4] = {"space_station", "bunker", "skyscraper", "watchtower"};

    /* Centerpiece lot (castle keep / town hall / spaceport hub) */
    eng_gen_lot_t *center = &out->lots[out->lot_count++];
    center->x = 0.0f; center->z = -out->radius_m * 0.28f; center->yaw_deg = 0.0f;
    center->w = 14.0f; center->d = 14.0f;
    center->seed = eng_seed_derive(out->seed, 0x4C4F5453u, 0);
    snprintf(center->building_kind, sizeof(center->building_kind), "%s",
             is_space ? "space_station" : (strcmp(k, "castle_town") == 0 || strcmp(k, "city") == 0 ? "castle" : "tavern"));

    /* Radial ring(s) of non-overlapping parcels around the central plaza */
    for (int i = 1; i < n_lots && out->lot_count < 24; i++) {
        float ring_r = (i <= 8) ? (out->radius_m * 0.56f) : (out->radius_m * 0.84f);
        int per_ring = (i <= 8) ? 8 : (n_lots - 8);
        int idx_in_ring = (i <= 8) ? (i - 1) : (i - 9);
        float ang = ((float)idx_in_ring / (float)per_ring) * 2.0f * ENG_PI + 0.25f;
        eng_gen_lot_t *lot = &out->lots[out->lot_count++];
        lot->x = cosf(ang) * ring_r;
        lot->z = sinf(ang) * ring_r;
        lot->yaw_deg = -ang * (180.0f / ENG_PI) - 90.0f;
        lot->w = 8.5f; lot->d = 9.0f;
        lot->seed = eng_seed_derive(out->seed, 0x4C4F5453u, (uint64_t)i);
        const char *bk = is_space ? k_sci_lots[eng_rng_u32(&rng) & 3u] : k_med_lots[eng_rng_u32(&rng) % 6u];
        snprintf(lot->building_kind, sizeof(lot->building_kind), "%s", bk);
    }
}

void eng_gen_vehicle_plan(uint64_t seed, const char *kind, eng_gen_vehicle_t *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    out->seed = seed ? seed : 99ull;
    const char *k = (kind && kind[0]) ? kind : "spaceship";
    snprintf(out->kind, sizeof(out->kind), "%s", k);
    eng_rng_t rng;
    eng_rng_seed(&rng, eng_seed_str(out->seed, k));

    static const char *const k_roles[4] = {"civilian", "cargo", "explorer", "warship"};
    snprintf(out->role, sizeof(out->role), "%s", k_roles[eng_rng_u32(&rng) & 3u]);

    if (strcmp(k, "cart") == 0) {
        out->length = 3.2f; out->width = 1.9f; out->height = 1.6f; out->mass_kg = 280.0f; out->density_kgm3 = 580.0f;
        out->max_speed_ms = 8.0f; out->has_wheels = true;
    } else if (strcmp(k, "car") == 0 || strcmp(k, "truck") == 0) {
        bool tr = strcmp(k, "truck") == 0;
        out->length = tr ? 8.2f : 4.4f; out->width = tr ? 2.6f : 1.95f; out->height = tr ? 3.2f : 1.55f;
        out->mass_kg = tr ? 8500.0f : 1450.0f; out->density_kgm3 = 1400.0f;
        out->max_speed_ms = tr ? 28.0f : 48.0f; out->has_wheels = true; out->walkable_interior = tr;
    } else if (strcmp(k, "train") == 0) {
        out->length = 18.0f; out->width = 3.2f; out->height = 4.0f; out->mass_kg = 42000.0f; out->density_kgm3 = 1800.0f;
        out->max_speed_ms = 45.0f; out->has_wheels = true; out->walkable_interior = true;
    } else if (strcmp(k, "sailing_ship") == 0) {
        out->length = 22.0f; out->width = 6.5f; out->height = 14.0f; out->mass_kg = 48000.0f; out->density_kgm3 = 520.0f;
        out->max_speed_ms = 11.0f; out->has_sails = true; out->walkable_interior = true;
    } else if (strcmp(k, "submarine") == 0) {
        out->length = 20.0f; out->width = 4.8f; out->height = 4.6f; out->mass_kg = 92000.0f; out->density_kgm3 = 1020.0f;
        out->max_speed_ms = 14.0f; out->submersible = true; out->walkable_interior = true;
    } else if (strcmp(k, "prop_plane") == 0 || strcmp(k, "vtol") == 0) {
        bool vt = strcmp(k, "vtol") == 0;
        out->length = vt ? 13.0f : 9.5f; out->width = vt ? 11.0f : 11.5f; out->height = 3.6f;
        out->mass_kg = vt ? 7200.0f : 1850.0f; out->density_kgm3 = 900.0f;
        out->max_speed_ms = vt ? 95.0f : 65.0f; out->has_wings = true; out->walkable_interior = vt;
    } else if (strcmp(k, "mech") == 0) {
        out->length = 6.5f; out->width = 5.8f; out->height = 12.5f; out->mass_kg = 34000.0f; out->density_kgm3 = 2200.0f;
        out->max_speed_ms = 14.0f; out->walkable_interior = true;
    } else {
        /* spaceship */
        out->length = eng_rng_rangef(&rng, 16.0f, 34.0f); out->width = out->length * 0.48f; out->height = out->length * 0.28f;
        out->mass_kg = out->length * 2400.0f; out->density_kgm3 = 1100.0f;
        out->max_speed_ms = 240.0f; out->has_wings = true; out->space_capable = true; out->walkable_interior = true;
    }
    out->thrust_n = out->mass_kg * out->max_speed_ms * 0.45f;
    out->primary_rgb = eng_v3(eng_rng_rangef(&rng, 0.25f, 0.85f), eng_rng_rangef(&rng, 0.25f, 0.80f), eng_rng_rangef(&rng, 0.28f, 0.88f));
    out->accent_rgb  = eng_v3(eng_rng_rangef(&rng, 0.70f, 1.0f), eng_rng_rangef(&rng, 0.40f, 0.95f), eng_rng_rangef(&rng, 0.15f, 0.90f));

    /* Build BFS-verified linear walkable deck (airlock/ramp -> cargo -> crew_hab -> cockpit/bridge) */
    eng_gen_building_t *in = &out->interior;
    in->seed = eng_seed_derive(out->seed, 0x43414249u, 0);
    snprintf(in->kind, sizeof(in->kind), "%s_cabin", k);
    in->prefer_pocket = true;
    in->floors = 1;
    in->width = fmaxf(out->width * 1.1f, 6.0f);
    in->height = fmaxf(out->height * 0.8f, 3.6f);
    in->depth = fmaxf(out->length * 0.9f, 12.0f);
    in->wall_rgb = out->primary_rgb;
    in->floor_rgb = eng_v3(0.24f, 0.27f, 0.32f);
    in->roof_rgb = eng_v3(0.18f, 0.20f, 0.26f);

    float bay_d = in->depth / 3.0f;
    int r_aft = add_room(in, 0, 0.0f, 0.0f,  bay_d, in->width, in->height, bay_d, out->space_capable ? "airlock_cargo" : "aft_hold");
    int r_mid = add_room(in, 0, 0.0f, 0.0f,   0.0f, in->width, in->height, bay_d, "crew_hab");
    int r_fwd = add_room(in, 0, 0.0f, 0.0f, -bay_d, in->width, in->height, bay_d, "bridge");
    add_door(in, 0, -1, r_aft, 0.0f, 1.15f, in->depth * 0.5f, 1.5f, 2.3f, true);
    add_door(in, 0, r_aft, r_mid, 0.0f, 1.15f,  bay_d * 0.5f, 1.4f, 2.2f, true);
    add_door(in, 0, r_mid, r_fwd, 0.0f, 1.15f, -bay_d * 0.5f, 1.4f, 2.2f, true);
    add_prop(in, 0, 0.0f, 0.65f, -bay_d - 0.5f, 2.2f, 1.1f, 0.8f, "helm_console", out->accent_rgb);
    add_prop(in, 0, -in->width * 0.32f, 0.6f, 0.0f, 1.0f, 1.2f, 2.0f, "crew_bunk", eng_v3(0.35f, 0.42f, 0.55f));
    add_prop(in, 0,  in->width * 0.32f, 0.8f, bay_d, 1.2f, 1.6f, 1.2f, out->space_capable ? "reactor_core" : "cargo_crate", out->accent_rgb);
    add_light_slot(in, 0.0f, in->height - 0.5f, -bay_d, eng_v3(1.5f, 2.0f, 2.6f), 12.0f);
    add_light_slot(in, 0.0f, in->height - 0.5f,  bay_d, eng_v3(2.2f, 1.7f, 1.1f), 12.0f);
    in->all_rooms_reachable = verify_building_bfs(in);
}

/* ==========================================================================
 * 7. Weapons (4 Genres), Armor, Utilities, Combinatorial Magic & Crafting
 * ========================================================================== */
static const eng_craft_mat_t k_mats[] = {
    {"wood",         600.0f, 0.25f, 0.55f, 0.02f, 0.30f, 0.25f, 0.4f, {0.48f, 0.30f, 0.16f}, 0.00f, 0.82f},
    {"ironwood",     950.0f, 0.48f, 0.82f, 0.05f, 0.50f, 0.45f, 1.1f, {0.32f, 0.22f, 0.14f}, 0.05f, 0.68f},
    {"stone",       2600.0f, 0.55f, 0.40f, 0.01f, 0.72f, 0.20f, 0.3f, {0.50f, 0.50f, 0.52f}, 0.00f, 0.88f},
    {"obsidian",    2550.0f, 0.92f, 0.30f, 0.02f, 0.82f, 0.65f, 1.6f, {0.10f, 0.08f, 0.14f}, 0.15f, 0.12f},
    {"scrap_iron",  7200.0f, 0.44f, 0.46f, 0.75f, 0.55f, 0.08f, 0.45f,{0.48f, 0.34f, 0.26f}, 0.65f, 0.78f},
    {"bronze",      8800.0f, 0.58f, 0.70f, 0.85f, 0.65f, 0.35f, 0.95f,{0.78f, 0.54f, 0.26f}, 0.88f, 0.32f},
    {"iron",        7800.0f, 0.65f, 0.74f, 0.88f, 0.70f, 0.22f, 1.0f, {0.60f, 0.62f, 0.65f}, 0.85f, 0.40f},
    {"steel",       7850.0f, 0.82f, 0.88f, 0.85f, 0.75f, 0.25f, 1.5f, {0.74f, 0.77f, 0.82f}, 0.94f, 0.22f},
    {"titanium",    4500.0f, 0.88f, 0.94f, 0.60f, 0.88f, 0.30f, 2.6f, {0.72f, 0.75f, 0.80f}, 0.92f, 0.25f},
    {"tungsten",   19250.0f, 0.95f, 0.82f, 0.78f, 0.96f, 0.20f, 3.0f, {0.34f, 0.36f, 0.40f}, 0.90f, 0.30f},
    {"carbon_fiber",1600.0f, 0.72f, 0.92f, 0.30f, 0.82f, 0.15f, 2.2f, {0.16f, 0.17f, 0.20f}, 0.20f, 0.38f},
    {"polymer",     1150.0f, 0.45f, 0.78f, 0.02f, 0.48f, 0.05f, 0.9f, {0.22f, 0.24f, 0.26f}, 0.05f, 0.55f},
    {"leather",      900.0f, 0.22f, 0.76f, 0.01f, 0.60f, 0.30f, 0.7f, {0.46f, 0.28f, 0.15f}, 0.00f, 0.76f},
    {"dragonscale", 2900.0f, 0.90f, 0.95f, 0.25f, 0.98f, 0.92f, 4.2f, {0.68f, 0.16f, 0.14f}, 0.35f, 0.28f},
    {"crystal",     2700.0f, 0.86f, 0.55f, 0.40f, 0.78f, 0.98f, 3.4f, {0.42f, 0.88f, 0.98f}, 0.10f, 0.08f},
    {"mythril",     3600.0f, 0.96f, 0.96f, 0.90f, 0.90f, 0.95f, 5.0f, {0.76f, 0.88f, 0.98f}, 0.96f, 0.14f}
};
static const int k_mat_count = (int)(sizeof(k_mats) / sizeof(k_mats[0]));

bool eng_gen_find_material(const char *name, eng_craft_mat_t *out) {
    if (!name || !out) return false;
    const char *q = (strcmp(name, "mithril") == 0) ? "mythril" : name;
    for (int i = 0; i < k_mat_count; i++) {
        if (strcmp(k_mats[i].name, q) == 0) { *out = k_mats[i]; return true; }
    }
    return false;
}

static eng_item_genre_t infer_weapon_genre(const char *k, int genre_opt, eng_rng_t *rng) {
    if (genre_opt >= 0 && genre_opt <= 3) return (eng_item_genre_t)genre_opt;
    if (k) {
        if (strstr(k, "pipe") || strstr(k, "rebar") || strstr(k, "molotov") || strstr(k, "scrap")) return ENG_GENRE_MAKESHIFT;
        if (strstr(k, "pistol") || strstr(k, "smg") || strstr(k, "rifle") || strstr(k, "shotgun") || strstr(k, "grenade"))
            return strstr(k, "laser") || strstr(k, "plasma") || strstr(k, "rail") ? ENG_GENRE_SCI_FI : ENG_GENRE_CONTEMPORARY;
        if (strstr(k, "laser") || strstr(k, "plasma") || strstr(k, "rail") || strstr(k, "arc") || strstr(k, "cryo") || strstr(k, "vibro"))
            return ENG_GENRE_SCI_FI;
        if (strstr(k, "sword") || strstr(k, "axe") || strstr(k, "hammer") || strstr(k, "spear") || strstr(k, "bow") || strstr(k, "staff"))
            return ENG_GENRE_FANTASY;
    }
    return (eng_item_genre_t)(eng_rng_u32(rng) & 3u);
}

void eng_gen_weapon(uint64_t seed, const char *kind_opt, int genre_opt,
                    const char *mat_opt, float enchant_chance, eng_gen_weapon_t *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    out->seed = seed ? seed : 42ull;
    eng_rng_t rng;
    eng_rng_seed(&rng, eng_seed_derive(out->seed, 0x57454150u, 0));

    static const char *const k_fant[7] = {"longsword", "greatsword", "battleaxe", "warhammer", "spear", "longbow", "staff"};
    static const char *const k_make[4] = {"pipe_club", "rebar_machete", "pipe_shotgun", "molotov"};
    static const char *const k_cont[6] = {"pistol", "smg", "assault_rifle", "sniper_rifle", "shotgun", "grenade_launcher"};
    static const char *const k_scif[6] = {"vibroblade", "laser_rifle", "plasma_carbine", "railgun", "arc_caster", "cryo_gun"};

    out->genre = infer_weapon_genre(kind_opt, genre_opt, &rng);
    const char *k = (kind_opt && kind_opt[0]) ? kind_opt
                  : (out->genre == ENG_GENRE_FANTASY ? k_fant[eng_rng_u32(&rng) % 7u]
                  : (out->genre == ENG_GENRE_MAKESHIFT ? k_make[eng_rng_u32(&rng) % 4u]
                  : (out->genre == ENG_GENRE_CONTEMPORARY ? k_cont[eng_rng_u32(&rng) % 6u]
                  : k_scif[eng_rng_u32(&rng) % 6u])));
    snprintf(out->kind, sizeof(out->kind), "%s", k);

    eng_craft_mat_t mat;
    if (!mat_opt || !eng_gen_find_material(mat_opt, &mat)) {
        static const char *const k_def_m[4][3] = {
            {"iron", "steel", "obsidian"}, {"scrap_iron", "wood", "stone"},
            {"steel", "polymer", "carbon_fiber"}, {"titanium", "carbon_fiber", "crystal"}
        };
        eng_gen_find_material(k_def_m[out->genre][eng_rng_u32(&rng) % 3u], &mat);
    }
    snprintf(out->material, sizeof(out->material), "%s", mat.name);
    out->primary_rgb = mat.color_rgb;
    out->accent_rgb = eng_v3(0.32f, 0.22f, 0.14f);
    out->metallic = mat.metallic;

    bool ranged = (strstr(k, "bow") || strstr(k, "staff") || strstr(k, "shotgun") || strstr(k, "molotov") ||
                   strstr(k, "pistol") || strstr(k, "smg") || strstr(k, "rifle") || strstr(k, "launcher") ||
                   strstr(k, "carbine") || strstr(k, "railgun") || strstr(k, "caster") || strstr(k, "gun"));
    bool energy = (out->genre == ENG_GENRE_SCI_FI && ranged && !strstr(k, "railgun")) || strstr(k, "staff");
    out->is_ranged = ranged;
    out->is_energy = energy;

    float rroll = eng_rng_float01(&rng);
    out->rarity = (rroll > 0.96f) ? 4 : (rroll > 0.85f ? 3 : (rroll > 0.62f ? 2 : (rroll > 0.35f ? 1 : 0)));
    float q_mult = 1.0f + 0.18f * (float)out->rarity;

    /* Physical mass & performance derived from weapon silhouette + material properties */
    float vol_l = (strstr(k, "greatsword") || strstr(k, "warhammer") || strstr(k, "railgun") || strstr(k, "sniper")) ? 0.45f
                : (strstr(k, "pistol") || strstr(k, "molotov")) ? 0.14f : 0.28f;
    out->mass_kg = eng_clampf(vol_l * (mat.density / 1000.0f) * 0.72f + 0.45f, 0.4f, 14.0f);
    out->length_m = (strstr(k, "spear") || strstr(k, "staff")) ? 1.85f : (strstr(k, "pistol") ? 0.24f : 1.05f);
    out->durability = (60.0f + 160.0f * mat.toughness) * (out->genre == ENG_GENRE_MAKESHIFT ? 0.55f : 1.0f) * q_mult;
    out->jam_chance = (out->genre == ENG_GENRE_MAKESHIFT && ranged) ? eng_rng_rangef(&rng, 0.08f, 0.22f) : 0.0f;

    if (!ranged) {
        out->damage_physical = (14.0f + 26.0f * mat.hardness + out->mass_kg * 3.8f) * q_mult;
        out->fire_rate_hz = eng_clampf(2.4f / sqrtf(out->mass_kg), 0.55f, 2.8f);
        out->range_m = out->length_m + 0.9f;
        out->proj_speed_ms = 0.0f;
        out->mag_size = 0;
    } else {
        float base_dmg = (strstr(k, "sniper") || strstr(k, "railgun") || strstr(k, "launcher")) ? 78.0f
                       : (strstr(k, "shotgun") ? 64.0f : (strstr(k, "smg") ? 17.0f : 32.0f));
        out->damage_physical = base_dmg * (0.75f + 0.45f * mat.hardness) * q_mult;
        out->fire_rate_hz = strstr(k, "smg") ? 11.5f : (strstr(k, "assault") || strstr(k, "carbine") ? 8.0f
                          : (strstr(k, "sniper") || strstr(k, "railgun") ? 0.85f : 2.2f));
        out->proj_speed_ms = strstr(k, "laser") ? 900.0f : (strstr(k, "railgun") ? 1400.0f : (strstr(k, "bow") ? 65.0f : 420.0f));
        out->range_m = strstr(k, "sniper") || strstr(k, "railgun") ? 280.0f : (strstr(k, "shotgun") ? 28.0f : 95.0f);
        out->recoil = eng_clampf((out->damage_physical * 0.04f) / fmaxf(out->mass_kg, 0.5f), 0.15f, 5.0f);
        out->spread_deg = strstr(k, "shotgun") ? 7.5f : (strstr(k, "sniper") || strstr(k, "laser") ? 0.25f : 1.8f);
        out->mag_size = strstr(k, "bow") || strstr(k, "molotov") ? 1 : (strstr(k, "shotgun") ? 6 : (strstr(k, "smg") ? 32 : 24));
    }

    snprintf(out->enchant_element, sizeof(out->enchant_element), "none");
    if (strstr(k, "molotov") || strstr(k, "plasma")) {
        snprintf(out->enchant_element, sizeof(out->enchant_element), "pyro");
        out->damage_elemental = out->damage_physical * 0.55f;
    } else if (strstr(k, "arc")) {
        snprintf(out->enchant_element, sizeof(out->enchant_element), "voltaic");
        out->damage_elemental = out->damage_physical * 0.65f;
    } else if (strstr(k, "cryo")) {
        snprintf(out->enchant_element, sizeof(out->enchant_element), "cryo");
        out->damage_elemental = out->damage_physical * 0.50f;
    } else if (eng_rng_float01(&rng) < eng_clampf(enchant_chance + mat.magic_aff * 0.25f * (float)(out->rarity >= 2), 0.0f, 1.0f)) {
        static const char *const k_el[5] = {"pyro", "cryo", "voltaic", "caustic", "astral"};
        static const char *const k_en[5] = {"of Embers", "of Rime", "of Storms", "of Venom", "of the Void"};
        int ei = (int)(eng_rng_u32(&rng) % 5u);
        snprintf(out->enchant_element, sizeof(out->enchant_element), "%s", k_el[ei]);
        snprintf(out->enchant_name, sizeof(out->enchant_name), "%s", k_en[ei]);
        out->damage_elemental = (8.0f + 16.0f * mat.magic_aff) * q_mult;
        out->accent_rgb = (ei == 0) ? eng_v3(1.0f, 0.35f, 0.08f) : (ei == 1 ? eng_v3(0.45f, 0.88f, 1.0f)
                        : (ei == 2 ? eng_v3(0.55f, 0.68f, 1.0f) : (ei == 3 ? eng_v3(0.38f, 0.92f, 0.20f) : eng_v3(0.75f, 0.40f, 1.0f))));
    }

    if (out->enchant_name[0]) {
        snprintf(out->name, sizeof(out->name), "%.14s %.14s %.16s", mat.name, out->kind, out->enchant_name);
    } else {
        snprintf(out->name, sizeof(out->name), "%.18s %.22s", mat.name, out->kind);
    }
    out->value_gold = (int)((25.0f + out->damage_physical * 2.5f + out->damage_elemental * 4.0f) * mat.value_mult * q_mult);
}

bool eng_gen_weapon_build_mesh(const eng_gen_weapon_t *w, eng_mesh_data_t *out_mesh) {
    if (!w || !out_mesh) return false;
    eng_mesh_data_init(out_mesh);
    eng_vec4_t pc = {w->primary_rgb.x, w->primary_rgb.y, w->primary_rgb.z, 1.0f};
    eng_vec4_t ac = {w->accent_rgb.x, w->accent_rgb.y, w->accent_rgb.z, 1.0f};

    if (!w->is_ranged) {
        /* Modular melee: pommel + grip + crossguard + blade/head oriented along +Y */
        eng_mesh_append_sphere(out_mesh, eng_v3(0, -0.22f, 0), 0.045f, 5, 6, ac);
        eng_mesh_append_cylinder(out_mesh, eng_v3(0, -0.20f, 0), 0.025f, 0.025f, 0.24f, 6, ac);
        eng_mesh_append_box(out_mesh, eng_v3(0, 0.05f, 0), eng_v3(0.24f, 0.04f, 0.05f), ac);
        if (strstr(w->kind, "axe") || strstr(w->kind, "hammer")) {
            eng_mesh_append_cylinder(out_mesh, eng_v3(0, 0.05f, 0), 0.026f, 0.024f, 0.72f, 6, ac);
            eng_mesh_append_box(out_mesh, eng_v3(0.08f, 0.68f, 0), eng_v3(0.24f, 0.22f, 0.08f), pc);
        } else {
            eng_mesh_append_box(out_mesh, eng_v3(0, 0.48f, 0), eng_v3(0.075f, 0.82f, 0.022f), pc);
        }
    } else {
        /* Modular firearm / energy / bow silhouette oriented forward along -Z */
        eng_mesh_append_box(out_mesh, eng_v3(0, 0.0f, 0.0f), eng_v3(0.07f, 0.11f, 0.38f), pc);       /* receiver */
        eng_mesh_append_box(out_mesh, eng_v3(0, -0.10f, 0.10f), eng_v3(0.05f, 0.14f, 0.07f), ac);    /* grip */
        eng_mesh_append_box(out_mesh, eng_v3(0, -0.02f, 0.28f), eng_v3(0.055f, 0.10f, 0.22f), ac);   /* stock */
        eng_mesh_append_box(out_mesh, eng_v3(0, 0.02f, -0.36f), eng_v3(0.04f, 0.04f, 0.42f), pc);    /* barrel / coils */
        if (w->mag_size > 1) {
            eng_mesh_append_box(out_mesh, eng_v3(0, -0.12f, -0.05f), eng_v3(0.045f, 0.16f, 0.07f), ac);
        }
        if (w->is_energy || strstr(w->kind, "sniper") || strstr(w->kind, "railgun")) {
            eng_mesh_append_box(out_mesh, eng_v3(0, 0.09f, -0.04f), eng_v3(0.045f, 0.045f, 0.18f), ac); /* optic/cell */
        }
    }
    return out_mesh->vert_count > 0;
}

void eng_gen_armor(uint64_t seed, const char *kind_opt, int genre_opt,
                   const char *mat_opt, eng_gen_armor_t *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    out->seed = seed ? seed : 19ull;
    eng_rng_t rng;
    eng_rng_seed(&rng, eng_seed_derive(out->seed, 0x41524D52u, 0));

    out->genre = (genre_opt >= 0 && genre_opt <= 3) ? (eng_item_genre_t)genre_opt
               : ((kind_opt && (strstr(kind_opt, "eva") || strstr(kind_opt, "power") || strstr(kind_opt, "exo"))) ? ENG_GENRE_SCI_FI
               : ((kind_opt && (strstr(kind_opt, "kevlar") || strstr(kind_opt, "riot") || strstr(kind_opt, "tactical"))) ? ENG_GENRE_CONTEMPORARY
               : ((kind_opt && strstr(kind_opt, "scrap")) ? ENG_GENRE_MAKESHIFT : ENG_GENRE_FANTASY)));

    static const char *const k_kinds[4][3] = {
        {"plate_cuirass", "chainmail", "kite_shield"},
        {"scrap_cuirass", "tarp_coat", "scrap_shield"},
        {"kevlar_vest", "tactical_helmet", "riot_shield"},
        {"eva_suit", "power_armor", "exo_rig"}
    };
    const char *k = (kind_opt && kind_opt[0]) ? kind_opt : k_kinds[out->genre][eng_rng_u32(&rng) % 3u];
    snprintf(out->kind, sizeof(out->kind), "%s", k);
    snprintf(out->slot, sizeof(out->slot), "%s",
             strstr(k, "shield") ? "shield" : (strstr(k, "helmet") ? "head"
             : (strstr(k, "suit") || strstr(k, "power") ? "full_suit" : "torso")));

    eng_craft_mat_t mat;
    if (!mat_opt || !eng_gen_find_material(mat_opt, &mat)) {
        const char *dm = (out->genre == ENG_GENRE_SCI_FI) ? "titanium"
                       : (out->genre == ENG_GENRE_CONTEMPORARY ? "carbon_fiber"
                       : (out->genre == ENG_GENRE_MAKESHIFT ? "scrap_iron" : "steel"));
        eng_gen_find_material(dm, &mat);
    }
    snprintf(out->material, sizeof(out->material), "%s", mat.name);
    out->primary_rgb = mat.color_rgb;
    out->accent_rgb = eng_v3(0.24f, 0.26f, 0.30f);

    out->rarity = (int)(eng_rng_u32(&rng) % 4u);
    float q = 1.0f + 0.14f * (float)out->rarity;
    float base_p = eng_clampf((0.28f + 0.45f * mat.hardness) * q, 0.15f, 0.88f);
    out->resist[0] = base_p;                                                  /* slash */
    out->resist[1] = base_p * 0.90f;                                          /* pierce */
    out->resist[2] = eng_clampf((0.22f + 0.42f * mat.toughness) * q, 0.1f, 0.85f); /* blunt */
    out->resist[3] = (out->genre >= ENG_GENRE_CONTEMPORARY) ? eng_clampf(base_p * 1.05f, 0.25f, 0.90f) : base_p * 0.45f; /* ballistic */
    out->resist[4] = eng_clampf(mat.thermal_res * 0.78f, 0.1f, 0.90f);        /* thermal */
    out->resist[5] = eng_clampf(mat.thermal_res * 0.72f, 0.1f, 0.88f);        /* cryo */
    out->resist[6] = eng_clampf((1.0f - mat.conductivity) * 0.75f, 0.05f, 0.88f); /* electric */
    out->resist[7] = eng_clampf((out->genre == ENG_GENRE_SCI_FI ? 0.75f : 0.35f) * mat.toughness, 0.1f, 0.88f); /* caustic */

    bool is_eva = strstr(k, "eva") != NULL || strstr(k, "power") != NULL;
    out->mass_kg = is_eva ? 22.0f : (strstr(k, "plate") ? 16.0f : (strstr(k, "helmet") ? 1.8f : 7.5f));
    out->thermal_insulation = is_eva ? 0.95f : eng_clampf(mat.thermal_res * 0.8f, 0.15f, 0.92f);
    out->waterproof = is_eva || strstr(k, "tarp") ? 0.96f : (mat.metallic > 0.5f ? 0.55f : 0.35f);
    out->o2_supply_sec = is_eva ? 1800.0f : 0.0f;
    out->speed_mult = strstr(k, "power") || strstr(k, "exo") ? 1.18f : eng_clampf(1.04f - out->mass_kg * 0.012f, 0.72f, 1.0f);
    out->durability = (90.0f + 180.0f * mat.toughness) * q;
    out->value_gold = (int)((40.0f + base_p * 180.0f + (is_eva ? 220.0f : 0.0f)) * mat.value_mult * q);
    snprintf(out->name, sizeof(out->name), "%s %s", mat.name, out->kind);
}

void eng_gen_utility(uint64_t seed, const char *kind_opt, int genre_opt, eng_gen_utility_t *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    out->seed = seed ? seed : 55ull;
    eng_rng_t rng;
    eng_rng_seed(&rng, eng_seed_derive(out->seed, 0x5554494Cu, 0));
    out->genre = (genre_opt >= 0 && genre_opt <= 3) ? (eng_item_genre_t)genre_opt : (eng_item_genre_t)(eng_rng_u32(&rng) & 3u);

    static const char *const k_u[11] = {
        "torch", "lantern", "grappling_hook", "lockpick", "medkit", "potion",
        "trap", "scanner", "jetpack", "grenade", "repair_kit"
    };
    static const char *const k_eff[11] = {
        "light", "light", "grapple", "unlock", "heal", "heal",
        "snare", "scan", "fly", "blast", "repair"
    };
    int idx = (int)(eng_rng_u32(&rng) % 11u);
    if (kind_opt && kind_opt[0]) {
        for (int i = 0; i < 11; i++) {
            if (strcmp(k_u[i], kind_opt) == 0) { idx = i; break; }
        }
    }
    snprintf(out->kind, sizeof(out->kind), "%s", (kind_opt && kind_opt[0]) ? kind_opt : k_u[idx]);
    snprintf(out->effect, sizeof(out->effect), "%s", k_eff[idx]);
    out->power = eng_rng_rangef(&rng, 25.0f, 85.0f);
    out->range_m = (strcmp(out->effect, "grapple") == 0 || strcmp(out->effect, "scan") == 0) ? eng_rng_rangef(&rng, 16.0f, 35.0f)
                 : (strcmp(out->effect, "blast") == 0 ? 7.5f : 5.0f);
    out->duration_sec = (strcmp(out->effect, "light") == 0 || strcmp(out->effect, "fly") == 0) ? 120.0f : 4.0f;
    out->charges = (strcmp(out->effect, "heal") == 0 || strcmp(out->effect, "blast") == 0) ? (1 + (int)(eng_rng_u32(&rng) % 3u)) : 12;
    out->mass_kg = (strcmp(out->kind, "jetpack") == 0) ? 8.5f : eng_rng_rangef(&rng, 0.25f, 2.2f);
    out->value_gold = (int)(18.0f + out->power * 1.4f + (float)out->charges * 4.0f);
    out->color_rgb = (strcmp(out->effect, "heal") == 0) ? eng_v3(0.92f, 0.22f, 0.26f)
                   : (strcmp(out->effect, "scan") == 0 ? eng_v3(0.24f, 0.88f, 0.96f) : eng_v3(0.85f, 0.68f, 0.30f));
    snprintf(out->name, sizeof(out->name), "%s", out->kind);
}

void eng_gen_magic_system(uint64_t seed, float arcane_flux, eng_gen_magic_sys_t *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    out->seed = seed ? seed : 108ull;
    eng_rng_t rng;
    eng_rng_seed(&rng, eng_seed_derive(out->seed, 0x4D414749u, 0));
    static const char *const k_res[4] = {"mana", "stamina_heat", "reagents", "runic_charge"};
    static const char *const k_ess[9] = {"pyro", "cryo", "voltaic", "caustic", "kinetic", "geo", "verdant", "lumina", "astral"};
    eng_gen_name(NULL, out->seed, ENG_NAME_RELIGION, out->name, sizeof(out->name));
    snprintf(out->resource, sizeof(out->resource), "%s", k_res[eng_rng_u32(&rng) & 3u]);
    snprintf(out->dominant_essence, sizeof(out->dominant_essence), "%s", k_ess[eng_rng_u32(&rng) % 9u]);
    out->arcane_flux = eng_clampf(arcane_flux >= 0.0f ? arcane_flux : eng_rng_rangef(&rng, 0.25f, 0.95f), 0.05f, 1.0f);
    out->overload_risk = eng_clampf(0.05f + 0.35f * (1.0f - out->arcane_flux), 0.02f, 0.45f);
}

void eng_gen_spell(uint64_t seed, const eng_gen_magic_sys_t *ms_opt,
                   const char *delivery_opt, const char *essence_opt, eng_gen_spell_t *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    out->seed = seed ? seed : 108ull;
    eng_rng_t rng;
    eng_rng_seed(&rng, eng_seed_derive(out->seed, 0x5350454Cu, 0));

    static const char *const k_del[9] = {"self_aura", "touch", "bolt", "orb", "beam", "cone", "sigil", "nova", "blink"};
    static const char *const k_ess[9] = {"pyro", "cryo", "voltaic", "caustic", "kinetic", "geo", "verdant", "lumina", "astral"};
    static const char *const k_mod[8] = {"homing", "ricochet", "chain_arc", "split_volley", "piercing", "lingering", "siphon", "delayed_blast"};
    static const float k_col[9][3] = {
        {1.0f, 0.38f, 0.08f}, {0.42f, 0.86f, 1.0f}, {0.55f, 0.66f, 1.0f},
        {0.36f, 0.92f, 0.18f}, {0.82f, 0.86f, 0.92f}, {0.62f, 0.48f, 0.30f},
        {0.24f, 0.84f, 0.34f}, {1.0f, 0.95f, 0.65f}, {0.72f, 0.32f, 1.0f}
    };
    static const float k_hz[9] = {240.0f, 520.0f, 760.0f, 310.0f, 180.0f, 140.0f, 440.0f, 660.0f, 580.0f};

    int di = (int)(eng_rng_u32(&rng) % 9u);
    int ei = (int)(eng_rng_u32(&rng) % 9u);
    if (delivery_opt && delivery_opt[0]) {
        for (int i = 0; i < 9; i++) if (strcmp(k_del[i], delivery_opt) == 0) { di = i; break; }
    }
    if (essence_opt && essence_opt[0]) {
        for (int i = 0; i < 9; i++) if (strcmp(k_ess[i], essence_opt) == 0) { ei = i; break; }
    }

    float flux = ms_opt ? ms_opt->arcane_flux : 0.65f;
    snprintf(out->delivery, sizeof(out->delivery), "%s", k_del[di]);
    snprintf(out->essence, sizeof(out->essence), "%s", k_ess[ei]);
    out->color_rgb = eng_v3(k_col[ei][0], k_col[ei][1], k_col[ei][2]);
    out->synth_freq_hz = k_hz[ei];

    /* Roll 0..3 unique modifiers, capped at 3 to prevent runaway cost/chain explosions */
    out->mod_count = (int)(eng_rng_u32(&rng) % 3u) + (flux > 0.7f ? 1 : 0);
    if (out->mod_count > 3) out->mod_count = 3;
    int used_mask = 0;
    for (int m = 0; m < out->mod_count; m++) {
        int mi = (int)(eng_rng_u32(&rng) & 7u);
        while (used_mask & (1 << mi)) mi = (mi + 1) & 7;
        used_mask |= (1 << mi);
        snprintf(out->mods[m], sizeof(out->mods[m]), "%s", k_mod[mi]);
    }

    out->power = eng_rng_rangef(&rng, 20.0f, 60.0f) * (0.75f + 0.65f * flux);
    out->radius_m = (di == 7 || di == 6) ? eng_rng_rangef(&rng, 3.5f, 7.5f) : (di == 3 || di == 5 ? 2.5f : 1.1f);
    out->range_m = (di == 0 || di == 1) ? 2.5f : (di == 4 || di == 2 ? 28.0f : 14.0f);
    out->duration_sec = (di == 0 || di == 6) ? 8.0f : 1.2f;
    float mod_mult = 1.0f + 0.35f * (float)out->mod_count;
    out->cost = (8.0f + out->power * 0.25f + out->radius_m * 2.2f) * mod_mult;
    out->cooldown_sec = 0.45f + out->cost * 0.035f;
    out->overload_risk = (ms_opt ? ms_opt->overload_risk : 0.08f) * mod_mult;
    snprintf(out->name, sizeof(out->name), "%s %s", out->essence, out->delivery);
}

void eng_gen_craft_weapon(uint64_t seed, const char *kind, const char *primary_mat,
                          const char *secondary_mat, int station_tier, eng_gen_weapon_t *out) {
    if (!out) return;
    int genre = (station_tier <= 0) ? ENG_GENRE_MAKESHIFT
              : (station_tier == 1 ? ENG_GENRE_FANTASY : (station_tier == 2 ? ENG_GENRE_CONTEMPORARY : ENG_GENRE_SCI_FI));
    eng_gen_weapon(seed, kind, genre, primary_mat, station_tier >= 3 ? 0.45f : 0.15f, out);
    eng_craft_mat_t sec;
    if (secondary_mat && eng_gen_find_material(secondary_mat, &sec)) {
        out->durability *= (0.85f + 0.35f * sec.toughness);
        out->mass_kg = out->mass_kg * 0.78f + (sec.density / 7800.0f) * 0.45f;
        out->accent_rgb = sec.color_rgb;
    }
    float st_bonus = 0.90f + 0.12f * (float)eng_clampf((float)station_tier, 0.0f, 4.0f);
    out->damage_physical *= st_bonus;
    out->value_gold = (int)((float)out->value_gold * st_bonus);
}

void eng_gen_salvage_weapon(uint64_t seed, const eng_gen_weapon_t *w, float tool_quality, eng_gen_salvage_t *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    if (!w) return;
    eng_rng_t rng;
    eng_rng_seed(&rng, eng_seed_derive(seed ^ w->seed, 0x53414C56u, 0));
    float tq = eng_clampf(tool_quality, 0.2f, 1.5f);
    snprintf(out->part_names[out->part_count], 24, "%s", w->material);
    out->part_qty[out->part_count++] = 1 + (int)(w->mass_kg * 0.55f * tq);
    snprintf(out->part_names[out->part_count], 24, "%s",
             w->is_energy ? "power_cell" : (w->is_ranged ? "spring_mech" : "grip_wrap"));
    out->part_qty[out->part_count++] = 1 + (eng_rng_float01(&rng) < tq * 0.5f ? 1 : 0);
    if (strcmp(w->enchant_element, "none") != 0) {
        snprintf(out->part_names[out->part_count], 24, "%s_essence", w->enchant_element);
        out->part_qty[out->part_count++] = 1;
    }
}

float eng_gen_economy_price(float base_value, float scarcity, float war_factor, float distance_factor) {
    float sc = eng_clampf(scarcity, 0.25f, 4.0f);
    float wf = eng_clampf(war_factor, 0.0f, 2.0f);
    float df = eng_clampf(distance_factor, 0.0f, 3.0f);
    return fmaxf(1.0f, base_value * sc * (1.0f + 0.45f * wf) * (1.0f + 0.18f * df));
}

void eng_gen_loot_roll(uint64_t seed, const char *container_kind, int danger_tier,
                       int genre_opt, eng_gen_loot_t *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    uint64_t s = eng_seed_str(seed ? seed : 42ull, container_kind ? container_kind : "chest");
    eng_rng_t rng;
    eng_rng_seed(&rng, s);
    int dt = danger_tier < 1 ? 1 : (danger_tier > 5 ? 5 : danger_tier);
    float ench = (float)(dt - 1) * 0.18f;

    out->weapon_count = 1 + ((dt >= 3 && eng_rng_float01(&rng) < 0.45f) ? 1 : 0);
    for (int i = 0; i < out->weapon_count; i++) {
        eng_gen_weapon(eng_seed_derive(s, 0x57504E31u, (uint64_t)i), NULL, genre_opt, NULL, ench, &out->weapons[i]);
    }
    out->armor_count = (dt >= 2 || (container_kind && strstr(container_kind, "armory"))) ? 1 : 0;
    for (int i = 0; i < out->armor_count; i++) {
        eng_gen_armor(eng_seed_derive(s, 0x41524D31u, (uint64_t)i), NULL, genre_opt, NULL, &out->armors[i]);
    }
    out->utility_count = 1 + (int)(eng_rng_u32(&rng) % 2u);
    for (int i = 0; i < out->utility_count; i++) {
        eng_gen_utility(eng_seed_derive(s, 0x55544C31u, (uint64_t)i), NULL, genre_opt, &out->utilities[i]);
    }
    out->gold = (int)(eng_rng_rangef(&rng, 20.0f, 75.0f) * (float)dt * (float)dt);
}
