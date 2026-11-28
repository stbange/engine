-- Flagship Game 104: Genesis Chronicles — Hierarchical Worldgen, History, Architecture, Crafting & Magic

local S = game.state

function init()
    eng.xr.set_mode("first_person")
    eng.render.set_pipeline("forward")
    eng.render.set_retro({
        preset = "lowres_realism",
        pixel_height = 360,
        volumetric_fog = 0.48,
        ssao = 0.65,
        fog_sun_scatter = 0.78,
        fog_density = 0.011,
        fog_color = { 0.55, 0.68, 0.84 },
        fog_height = 4.2,
        bloom = 0.36,
    })

    local root_seed = 1042026
    -- 1. Full Cosmology DAG: Omniverse -> Multiverse -> Universe -> Galaxy -> Sector -> Star System
    S.omniverse = eng.gen.omniverse(root_seed)
    S.multiverse = eng.gen.multiverse(S.omniverse.multiverses[1])
    S.universe = eng.gen.universe(S.multiverse.universes[1].seed, 0.78)
    S.galaxy = eng.gen.galaxy({ seed = eng.gen.seed_derive(S.universe.seed, "galaxy", 1), type = "spiral" })
    S.sector = eng.gen.galaxy_sector(S.galaxy, 2, 0, -1)
    S.system = eng.gen.star_system(S.sector.stars[1] and S.sector.stars[1].seed or eng.gen.seed_derive(S.galaxy.seed, "sys", 1))

    local star = S.system.stars[1]
    local sc = star.color or { 1.0, 0.94, 0.84 }
    eng.render.set_sky(0.14 * sc[1], 0.34 * sc[2], 0.68 * sc[3], 0.62 * sc[1], 0.74 * sc[2], 0.88 * sc[3], 0.16, 0.22, 0.15)
    eng.render.add_light({ type = "dir", pocket = 0, dir = { -0.45, -0.78, -0.42 }, color = { 1.35 * sc[1], 1.28 * sc[2], 1.15 * sc[3] }, shadow = true })
    eng.render.set_water({ enabled = true, level = -2.4, wave_height = 0.14, clarity = 0.72, shallow_color = { 0.12, 0.46, 0.48 }, deep_color = { 0.03, 0.14, 0.26 } })

    -- 2. Tier-3 4.5-Gyr Geological Planet + Lazy Seamless Chunk Streamer
    local pl_seed = S.system.planets[1] and S.system.planets[1].seed or eng.gen.seed_derive(S.system.seed, "planet", 1)
    S.planet = eng.gen.planet({ seed = pl_seed, tier = "geological", radius_km = 6400 })
    S.center_sample = eng.gen.planet_sample(S.planet, 28.0, 14.0)
    S.climate = eng.gen.planet_climate(S.planet, 28.0, 140.0, 11.5)
    S.streamer = eng.gen.chunk_streamer(eng, S.planet, { chunk_size = 24.0, radius = 1, grid_res = 8, pocket = "world" })
    S.loaded_chunks = S.streamer:update(0.0, 0.0)

    -- Flat plaza pad at y=0 so settlement, keep, crucible & starship sit cleanly above streamed chunks
    local box = eng.asset.box(1, 1, 1)
    local stone_tex = eng.procgen.texture("cobble", 104, 128)
    local plaza = eng.scene.spawn("genesis_plaza")
    eng.scene.set_pocket(plaza, 0)
    eng.scene.set_pos(plaza, 0.0, -0.25, -8.0)
    eng.scene.set_scale(plaza, 34.0, 0.5, 34.0)
    eng.scene.set_mesh(plaza, box, { tex = stone_tex, color = { 0.72, 0.70, 0.66, 1.0 }, roughness = 0.85 })
    eng.physics.add_body(plaza, { shape = "aabb", motion = "static", pocket = 0, half_extents = { 17.0, 0.25, 17.0 } })

    -- 3. 400-Year Civilization History Simulator, Heraldry, Quests & Dynamic Merchant
    S.history = eng.gen.history({ seed = eng.gen.seed_derive(pl_seed, "hist", 1), planet = S.planet, years = 400, polities = 5 })
    S.polity = S.history.polities[1]
    S.heraldry = eng.gen.heraldry(S.polity)
    S.tech = eng.gen.tech_tree(pl_seed, "fantasy")
    S.merchant = eng.gen.merchant(eng, eng.gen.seed_derive(pl_seed, "merch", 1), S.history.settlements[1], 0.25)

    -- 4. Walkable Pocket Castle Keep, Inline Furnished Smithy & Walkable Procedural Starship
    S.keep = eng.gen.spawn_building(eng, "castle", {
        seed = eng.gen.seed_derive(pl_seed, "keep", 1),
        pos = { -8.5, 0.0, -9.0 },
        pocket = "world",
        interior = "pocket",
        mesh_id = box,
        prefix = "royal_keep",
    })
    S.smithy = eng.gen.spawn_building(eng, "smithy", {
        seed = eng.gen.seed_derive(pl_seed, "smithy", 2),
        pos = { 10.5, 0.0, -9.0 },
        pocket = "world",
        interior = "inline",
        mesh_id = box,
        prefix = "guild_smithy",
    })
    S.starship = eng.gen.spawn_vehicle(eng, "spaceship", {
        seed = eng.gen.seed_derive(S.system.seed, "ship", 1),
        pos = { 0.0, 0.0, -34.0 },
        pocket = "world",
        mesh_id = box,
        prefix = "genesis_ark",
    })

    -- 5. Realistic & Fantastical Flora + Winged Elemental Creature
    S.flora = {
        eng.gen.spawn_flora(eng, { seed = 301, temp_c = 16, moisture = 0.75, fantasy = 0.0, pos = { -14.0, 0.0, -3.5 } }),
        eng.gen.spawn_flora(eng, { seed = 302, temp_c = 4,  moisture = 0.60, fantasy = 0.0, pos = { 14.0, 0.0, -3.5 } }),
        eng.gen.spawn_flora(eng, { seed = 303, temp_c = 22, moisture = 0.85, fantasy = 0.95, pos = { -13.5, 0.0, -14.5 } }),
        eng.gen.spawn_flora(eng, { seed = 304, temp_c = 18, moisture = 0.45, fantasy = 0.95, pos = { 13.5, 0.0, -14.5 } }),
    }
    S.beast = eng.gen.spawn_creature(eng, {
        seed = 505, gravity_g = 0.85, temp_c = 18.0, moisture = 0.65, fantasy = 0.95,
        pos = { 5.2, 0.0, -4.5 }, name = "mythic_guardian",
    })

    -- 6. 4-Genre Weapons, Layered Armor, Property Crafting, Salvage & Combinatorial Magic
    S.crafted_weapon = eng.gen.craft_weapon("sword", "mithril", "leather", 4, 701)
    S.scifi_weapon = eng.gen.weapon("plasma_rifle", { genre = "sci_fi", seed = 702 })
    S.makeshift_weapon = eng.gen.weapon("pipe_shotgun", { genre = "makeshift", seed = 703 })
    S.armor = eng.gen.armor("eva_suit", { genre = "sci_fi", seed = 704 })
    S.weapon_ent = eng.gen.spawn_item(eng, S.crafted_weapon, { pos = { 3.2, 1.0, -5.2 }, name = "crafted_blade" })
    S.craft_count = 1
    S.last_salvage_parts = 0

    S.magic_sys = eng.gen.magic_system(S.universe.seed, S.universe.arcane_flux)
    S.spells = {
        eng.gen.spell({ seed = 801, delivery = "projectile", essence = "pyro" }),
        eng.gen.spell({ seed = 802, delivery = "beam",       essence = "voltaic" }),
        eng.gen.spell({ seed = 803, delivery = "nova",       essence = "cryo" }),
    }
    S.spell_idx = 1
    S.spells_cast = 0
    S.target_dummy = { hp = 120.0, temp_c = 37.0, speed_mult = 1.0, armor_bonus = 0.0 }

    -- 7. Live Systemic Chemistry Crucible right ahead of spawn so spells physically ignite/freeze/electrify it!
    eng.sim.init({ gx = 8, gy = 4, gz = 8, cell_size = 0.6, origin = { -2.4, 0.0, -7.2 }, pocket = 0 })
    eng.sim.fill_box(0, 0, 0, 7, 0, 7, "stone", 0)
    eng.sim.fill_box(2, 1, 2, 5, 1, 5, "wood", 0)
    eng.sim.set_cell(3, 1, 3, "oil", 0)
    eng.sim.set_cell(4, 1, 3, "copper", 0)
    eng.sim.set_cell(5, 1, 3, "water", 0)
    S.sim_ent = eng.scene.spawn("spell_crucible")
    eng.scene.set_pocket(S.sim_ent, 0)
    eng.scene.set_pos(S.sim_ent, -2.4, 0.0, -7.2)
    eng.scene.set_mesh(S.sim_ent, eng.sim.build_mesh(true, 0), { color = { 1.0, 1.0, 1.0, 1.0 }, roughness = 0.78 })
    S.fire_light = eng.render.add_light({ type = "point", pocket = 0, pos = { 0.0, 1.4, -4.8 }, color = { 0.0, 0.0, 0.0 }, range = 1.0 })

    -- Player state (starts south of plaza facing north toward crucible, keep, smithy & starship)
    S.px, S.py, S.pz = 0.0, 1.65, 2.5
    S.yaw, S.pitch = 0.0, -0.05
    S.pocket = 0
    S.t = 0.0
    S.sim_accum = 0.0
    eng.camera.set(S.px, S.py, S.pz, S.pitch, S.yaw, 0.0, S.pocket)
end

function update(dt)
    S.t = S.t + dt

    -- Rotate showcase crafted weapon & gently animate guardian creature
    eng.scene.set_rot_deg(S.weapon_ent, 15.0, S.t * 65.0, 0.0)
    eng.anim.set_gait_speed(S.beast.entity, 1.0)
    local bx = 5.2 + math.sin(S.t * 0.7) * 1.4
    local bz = -4.5 + math.cos(S.t * 0.7) * 1.2
    eng.scene.set_pos(S.beast.entity, bx, 0.0, bz)

    -- FPS walk + solid wall sliding + cross-portal walking into Pocket Keep / Starship!
    local nyaw, npitch, dx, dz = eng.camera.fps_steer(S.yaw, S.pitch, 5.5, dt)
    S.yaw, S.pitch = nyaw, npitch
    local x0, z0 = S.px, S.pz
    local nx, nz = eng.physics.slide_move(S.pocket, x0, S.py - 0.85, z0, dx, dz, 0.35)
    local np, tx, ty, tz = eng.portal.check_crossing(S.pocket, x0, S.py, z0, nx, S.py, nz, 0.0, 0.0, 0.0)
    if np then
        S.pocket, S.px, S.py, S.pz = np, tx, math.max(1.5, ty), tz
    else
        S.px, S.pz = nx, nz
    end

    -- Lazily stream planetary chunks around player in exterior world
    if S.pocket == 0 then
        S.loaded_chunks = S.streamer:update(S.px, S.pz)
    end

    -- Cycle spell with Tab (`switch_crew`)
    if eng.input.pressed("switch_crew") then
        S.spell_idx = (S.spell_idx % #S.spells) + 1
    end

    -- Cast active procedural spell into live world & chemistry crucible!
    if eng.input.pressed("fire") then
        local sp = S.spells[S.spell_idx]
        local fx, fz = -math.sin(S.yaw), -math.cos(S.yaw)
        local sc = (S.pocket == 0) and { 3, 1, 3 } or nil
        if sp.essence == "voltaic" and sc then sc = { 4, 1, 3 } end
        eng.gen.cast_spell(eng, sp, { S.px, S.py - 0.2, S.pz }, { fx, 0.0, fz }, {
            pocket = S.pocket, dist = 4.2, sim_cell = sc,
        })
        local st_kind = (sp.essence == "pyro") and "burn" or ((sp.essence == "cryo") and "freeze" or "shock")
        eng.gen.status_apply(S.target_dummy, st_kind, sp.power * 0.25)
        S.spells_cast = S.spells_cast + 1
    end

    -- Salvage & re-craft weapon on Interact (`E`)
    if eng.input.pressed("interact") then
        local parts = eng.gen.salvage_weapon(S.crafted_weapon, 1.0, 700 + S.craft_count)
        S.last_salvage_parts = #parts
        S.craft_count = S.craft_count + 1
        local mats = { "mythril", "titanium", "obsidian", "dragonscale" }
        local m = mats[((S.craft_count - 1) % #mats) + 1]
        S.crafted_weapon = eng.gen.craft_weapon("sword", m, "leather", 4, 700 + S.craft_count)
        eng.scene.set_mesh(S.weapon_ent, S.crafted_weapon.mesh_id, {
            color = { S.crafted_weapon.color[1], S.crafted_weapon.color[2], S.crafted_weapon.color[3], 1.0 },
            metallic = S.crafted_weapon.metallic, roughness = 0.35, cast_shadow = true,
        })
    end

    -- Step systemic chemistry grid & dynamic firelight
    eng.sim.step(dt, 0)
    eng.sim_ext.update_firelight(eng, S.fire_light, S.t, 0)
    S.sim_accum = S.sim_accum + dt
    if S.sim_accum >= 0.2 then
        S.sim_accum = 0.0
        eng.scene.set_mesh(S.sim_ent, eng.sim.build_mesh(true, 0), { color = { 1.0, 1.0, 1.0, 1.0 }, roughness = 0.78 })
    end

    eng.camera.set(S.px, S.py, S.pz, S.pitch, S.yaw, 0.0, S.pocket)
end

function draw()
    local sp = S.spells[S.spell_idx]
    local q = S.history.quests[1]
    eng.ui.label(eng.i18n.t("title") .. " — " .. S.system.name .. " (" .. S.center_sample.biome .. ")", 18, 16, 1.0, { 0.96, 0.94, 0.85, 1.0 })
    eng.ui.label("Realm: " .. S.polity.name .. " | Ruler: " .. S.polity.ruler_title .. " " .. S.polity.ruler_name .. " | " .. S.heraldry.motto, 18, 38, 0.82, { 0.82, 0.90, 1.0, 1.0 })
    eng.ui.label("Spell [" .. S.spell_idx .. "/3]: " .. sp.name .. " (" .. sp.essence .. ") | Blade: " .. S.crafted_weapon.name .. " | Chunks: " .. tostring(S.loaded_chunks), 18, 58, 0.82, { 1.0, 0.85, 0.55, 1.0 })
    if q then
        eng.ui.label("Quest: " .. q.title .. " (" .. tostring(q.reward_gold) .. "g) | Merchant: " .. S.merchant.name, 18, 78, 0.78, { 0.78, 0.95, 0.78, 1.0 })
    end
    eng.ui.label(eng.i18n.t("hud_controls"), 18, 100, 0.74, { 0.85, 0.85, 0.88, 0.92 })
end
