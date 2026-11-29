-- High-level composable procedural world, architecture, creature, vehicle & magic builders (merged into eng.gen)
local M = {}

local CHARGE_NAMES = { "lion", "eagle", "crown", "sun", "sword", "star", "tree", "dragon" }
local TIER_KINDS = { "camp", "village", "walled_town", "castle_town", "city", "spaceport" }

local function rgba(rgb, fallback)
    local c = rgb or fallback or { 0.65, 0.62, 0.58 }
    return { c[1], c[2], c[3], 1.0 }
end

local function spawn_box(eng_root, pid, name, x, y, z, sx, sy, sz, mesh, col, solid)
    local e = eng_root.scene.spawn(name)
    eng_root.scene.set_pocket(e, pid)
    eng_root.scene.set_pos(e, x, y, z)
    eng_root.scene.set_scale(e, sx, sy, sz)
    eng_root.scene.set_mesh(e, mesh, { color = col, roughness = 0.72, cast_shadow = true })
    if solid then
        eng_root.physics.add_body(e, {
            shape = "aabb", motion = "static", pocket = pid,
            half_extents = { sx * 0.5, sy * 0.5, sz * 0.5 },
        })
    end
    return e
end

local function furnish_plan(eng_root, plan, pid, ox, oy, oz, box, pfx, out_ents)
    local floor_col = rgba(plan.floor_rgb, { 0.36, 0.30, 0.24 })
    local f_h = plan.height / math.max(1, plan.floors)
    for fl = 1, plan.floors - 1 do
        -- Leave a stairwell opening on the -X edge so upper stories remain reachable
        local sw = math.max(1.5, plan.width - 2.4)
        out_ents[#out_ents + 1] = spawn_box(eng_root, pid, pfx .. "_fl_" .. fl,
            ox + 1.0, oy + fl * f_h, oz, sw, 0.25, plan.depth - 0.5, box, floor_col, true)
    end
    for i = 1, #plan.props do
        local pr = plan.props[i]
        out_ents[#out_ents + 1] = spawn_box(eng_root, pid, pfx .. "_p_" .. i,
            ox + pr.x, oy + pr.y + pr.sy * 0.5, oz + pr.z,
            pr.sx, pr.sy, pr.sz, box, rgba(pr.color), false)
    end
    for i = 1, #plan.lights do
        local lt = plan.lights[i]
        eng_root.render.add_light({
            type = "point", pocket = pid,
            pos = { ox + lt.x, oy + lt.y, oz + lt.z },
            color = lt.color, range = lt.range,
        })
    end
end

function M.spawn_building(eng_root, kind, opts)
    opts = opts or {}
    local plan = eng_root.gen.building_plan(kind or "tavern", opts.seed or 42)
    local pos = opts.pos or { 0.0, 0.0, 0.0 }
    local box = opts.mesh_id or eng_root.asset.box(1, 1, 1)
    local pfx = opts.prefix or (plan.kind .. "_" .. tostring(math.floor(plan.seed % 997)))
    local mode = opts.interior or (plan.prefer_pocket and "pocket" or "inline")
    local ents = {}

    if mode == "pocket" then
        local ext_w = math.min(plan.width, 6.0)
        local ext_h = math.min(plan.height, 4.5)
        local ext_d = math.min(plan.depth, 6.0)
        local res = eng_root.space.create_pocket_building(eng_root, {
            outer_pocket = opts.pocket or "world",
            pocket = pfx .. "_in",
            exterior_pos = pos,
            exterior_size = { ext_w, ext_h, ext_d },
            interior_size = { plan.width, plan.height, plan.depth },
            door_size = { 1.4, 2.3 },
            mesh_id = box,
            exterior_color = rgba(plan.wall_rgb),
            interior_color = rgba(plan.floor_rgb),
        })
        furnish_plan(eng_root, plan, res.pocket_id, 0.0, 0.0, 0.0, box, pfx, ents)
        return { plan = plan, mode = "pocket", pocket_id = res.pocket_id, portal = res.portal, entities = ents }
    end

    local pid = eng_root.scene.register_pocket(opts.pocket or "world")
    local ox, oy, oz = pos[1], pos[2], pos[3]
    local w, h, d = plan.width, plan.height, plan.depth
    local wall_col = rgba(plan.wall_rgb)
    local roof_col = rgba(plan.roof_rgb)
    local floor_col = rgba(plan.floor_rgb)

    ents[#ents + 1] = spawn_box(eng_root, pid, pfx .. "_floor", ox, oy + 0.04, oz, math.max(1.0, w - 0.36), 0.08, math.max(1.0, d - 0.36), box, floor_col, true)
    ents[#ents + 1] = spawn_box(eng_root, pid, pfx .. "_roof", ox, oy + h + 0.15, oz, w + 0.4, 0.3, d + 0.4, box, roof_col, false)
    ents[#ents + 1] = spawn_box(eng_root, pid, pfx .. "_back", ox, oy + h * 0.5, oz - d * 0.5, w, h, 0.3, box, wall_col, true)
    ents[#ents + 1] = spawn_box(eng_root, pid, pfx .. "_left", ox - w * 0.5, oy + h * 0.5, oz, 0.3, h, math.max(1.0, d - 0.36), box, wall_col, true)
    ents[#ents + 1] = spawn_box(eng_root, pid, pfx .. "_right", ox + w * 0.5, oy + h * 0.5, oz, 0.3, h, math.max(1.0, d - 0.36), box, wall_col, true)

    local dw = eng_root.space.cut_wall_with_door(eng_root, opts.pocket or "world",
        { ox, oy, oz + d * 0.5 }, { w, h, 0.3 }, { 1.6, 2.4 }, box, wall_col)
    for i = 1, #dw do ents[#ents + 1] = dw[i] end
    furnish_plan(eng_root, plan, pid, ox, oy + 0.08, oz, box, pfx, ents)
    return { plan = plan, mode = "inline", pocket_id = pid, entities = ents }
end

function M.spawn_settlement(eng_root, kind_or_tbl, opts)
    opts = opts or {}
    local kind = kind_or_tbl
    local seed = opts.seed or 42
    if type(kind_or_tbl) == "table" then
        seed = kind_or_tbl.seed or seed
        kind = TIER_KINDS[(kind_or_tbl.tier or 1) + 1] or "village"
    end
    local plan = eng_root.gen.settlement_plan(kind or "village", seed)
    local pos = opts.pos or { 0.0, 0.0, 0.0 }
    local pid = eng_root.scene.register_pocket(opts.pocket or "world")
    local box = opts.mesh_id or eng_root.asset.box(1, 1, 1)
    local ents, bldgs = {}, {}

    ents[#ents + 1] = spawn_box(eng_root, pid, "plaza_" .. plan.kind,
        pos[1], pos[2] - 0.12, pos[3], plan.radius_m * 0.7, 0.2, plan.radius_m * 0.7,
        box, { 0.52, 0.49, 0.44, 1.0 }, false)

    if plan.has_walls then
        local r, wh = plan.radius_m + 4.0, plan.wall_height_m
        local wcol = { 0.48, 0.47, 0.45, 1.0 }
        ents[#ents + 1] = spawn_box(eng_root, pid, "wall_w", pos[1] - r, pos[2] + wh * 0.5, pos[3], 1.2, wh, r * 2.0 - 1.4, box, wcol, true)
        ents[#ents + 1] = spawn_box(eng_root, pid, "wall_e", pos[1] + r, pos[2] + wh * 0.5, pos[3], 1.2, wh, r * 2.0 - 1.4, box, wcol, true)
        ents[#ents + 1] = spawn_box(eng_root, pid, "wall_n", pos[1], pos[2] + wh * 0.5, pos[3] - r, r * 2.0, wh, 1.2, box, wcol, true)
        local gate = eng_root.space.cut_wall_with_door(eng_root, opts.pocket or "world",
            { pos[1], pos[2], pos[3] + r }, { r * 2.0, wh, 1.2 }, { 5.0, math.min(wh - 0.8, 3.8) }, box, wcol)
        for i = 1, #gate do ents[#ents + 1] = gate[i] end
    end

    local limit = math.min(#plan.lots, opts.max_lots or #plan.lots)
    for i = 1, limit do
        local lot = plan.lots[i]
        bldgs[#bldgs + 1] = M.spawn_building(eng_root, lot.kind, {
            seed = lot.seed,
            pos = { pos[1] + lot.x, pos[2], pos[3] + lot.z },
            pocket = opts.pocket or "world",
            interior = opts.interior or "inline",
            mesh_id = box,
            prefix = "lot" .. i .. "_" .. lot.kind,
        })
    end
    return { plan = plan, buildings = bldgs, entities = ents }
end

function M.spawn_vehicle(eng_root, kind, opts)
    opts = opts or {}
    local plan = eng_root.gen.vehicle_plan(kind or "spaceship", opts.seed or 99)
    local pos = opts.pos or { 0.0, 0.0, 0.0 }
    local pid = eng_root.scene.register_pocket(opts.pocket or "world")
    local box = opts.mesh_id or eng_root.asset.box(1, 1, 1)
    local cyl = eng_root.asset.cylinder(0.45, 0.45, 0.35, 10)
    local pfx = opts.prefix or (plan.kind .. "_" .. tostring(math.floor(plan.seed % 997)))

    local hull = eng_root.scene.spawn(pfx .. "_hull")
    eng_root.scene.set_pocket(hull, pid)
    eng_root.scene.set_pos(hull, pos[1], pos[2] + plan.height * 0.5 + 0.05, pos[3])
    eng_root.scene.set_scale(hull, plan.width, plan.height, plan.length)
    eng_root.scene.set_mesh(hull, box, { color = rgba(plan.primary_rgb), metallic = 0.45, roughness = 0.42, cast_shadow = true })

    local bid = eng_root.physics.add_body(hull, {
        shape = "aabb",
        motion = opts.motion or "kinematic",
        pocket = pid,
        half_extents = { plan.width * 0.5, plan.height * 0.5, plan.length * 0.5 },
        density = plan.density,
    })

    local parts = {}
    if plan.has_wings then
        local w = eng_root.scene.spawn(pfx .. "_wings")
        eng_root.scene.set_pocket(w, pid)
        eng_root.scene.set_parent(w, hull)
        eng_root.scene.set_pos(w, 0.0, 0.0, 0.0)
        eng_root.scene.set_scale(w, 2.4, 0.08, 0.38)
        eng_root.scene.set_mesh(w, box, { color = rgba(plan.accent_rgb), metallic = 0.5, roughness = 0.35 })
        parts[#parts + 1] = w
    end
    if plan.has_wheels then
        for i = 1, 4 do
            local sx = (i % 2 == 1) and -0.52 or 0.52
            local sz = (i <= 2) and -0.35 or 0.35
            local wh = eng_root.scene.spawn(pfx .. "_wh_" .. i)
            eng_root.scene.set_pocket(wh, pid)
            eng_root.scene.set_parent(wh, hull)
            eng_root.scene.set_pos(wh, sx, -0.48, sz)
            eng_root.scene.set_rot_deg(wh, 0.0, 0.0, 90.0)
            eng_root.scene.set_scale(wh, 0.25, 0.25, 0.25)
            eng_root.scene.set_mesh(wh, cyl, { color = { 0.14, 0.14, 0.16, 1.0 }, roughness = 0.85 })
            parts[#parts + 1] = wh
        end
    end
    if plan.has_sails then
        local mast = eng_root.scene.spawn(pfx .. "_sail")
        eng_root.scene.set_pocket(mast, pid)
        eng_root.scene.set_parent(mast, hull)
        eng_root.scene.set_pos(mast, 0.0, 1.15, 0.0)
        eng_root.scene.set_scale(mast, 0.85, 1.5, 0.05)
        eng_root.scene.set_mesh(mast, box, { color = { 0.92, 0.89, 0.80, 1.0 }, roughness = 0.9 })
        parts[#parts + 1] = mast
    end

    local cabin = nil
    if plan.walkable_interior and opts.interior ~= false then
        local icfg = {
            pocket = pfx .. "_cabin",
            interior_size = { plan.interior.width, plan.interior.height, plan.interior.depth },
            door_size = { 1.4, 2.2 },
            door_local_pos = { 0.0, 0.0, 0.55 },
            hatch_local_pos = { 0.0, 0.0, 0.55 },
            mesh_id = box,
        }
        if opts.steerable then
            cabin = eng_root.space.create_steerable_vehicle(eng_root, hull, icfg)
        else
            cabin = eng_root.space.attach_vehicle_interior(eng_root, hull, icfg)
        end
        furnish_plan(eng_root, plan.interior, cabin.pocket_id, 0.0, 0.0, 0.0, box, pfx .. "_in", parts)
    end
    return { plan = plan, entity = hull, body_id = bid, parts = parts, cabin = cabin }
end

function M.spawn_creature(eng_root, opts)
    opts = opts or {}
    local sp = eng_root.gen.species(opts)
    local pos = opts.pos or { 0.0, 0.0, 0.0 }
    local pid = eng_root.scene.register_pocket(opts.pocket or "world")
    local ent = eng_root.scene.spawn(opts.name or ("creature_" .. sp.name))
    eng_root.scene.set_pocket(ent, pid)
    eng_root.scene.set_pos(ent, pos[1], pos[2], pos[3])
    local scale = math.max(0.45, math.min(2.2, sp.height_m / 1.4))
    eng_root.procgen.animal(ent, sp.seed, sp.archetype, {
        scale = scale,
        has_wings = sp.has_wings,
        wing_span_mult = sp.has_wings and 1.25 or 1.0,
        horn_size = sp.horn_size,
        primary_rgb = sp.primary_rgb,
        accent_rgb = sp.accent_rgb,
    })
    return { species = sp, entity = ent }
end

function M.spawn_flora(eng_root, opts)
    opts = opts or {}
    local req = {
        seed = opts.seed or 77,
        flora = true,
        gravity_g = opts.gravity_g,
        star_temp_k = opts.star_temp_k,
        temp_c = opts.temp_c,
        moisture = opts.moisture,
        fantasy = opts.fantasy,
    }
    local sp = eng_root.gen.species(req)
    local pos = opts.pos or { 0.0, 0.0, 0.0 }
    local pid = eng_root.scene.register_pocket(opts.pocket or "world")
    local mid = eng_root.gen.flora_mesh(sp.seed, sp.flora_style, sp.height_m, sp.height_m * 0.065, sp.primary_rgb)
    local ent = eng_root.scene.spawn(opts.name or ("flora_" .. sp.name))
    eng_root.scene.set_pocket(ent, pid)
    eng_root.scene.set_pos(ent, pos[1], pos[2], pos[3])
    eng_root.scene.set_mesh(ent, mid, { color = { 1.0, 1.0, 1.0, 1.0 }, roughness = 0.85, cast_shadow = true })
    return { species = sp, entity = ent, mesh_id = mid }
end

function M.spawn_item(eng_root, item, opts)
    opts = opts or {}
    local pos = opts.pos or { 0.0, 0.8, 0.0 }
    local pid = eng_root.scene.register_pocket(opts.pocket or "world")
    local mid = item.mesh_id or eng_root.asset.box(0.35, 0.25, 0.35)
    local ent = eng_root.scene.spawn(opts.name or ("item_" .. (item.kind or "loot")))
    eng_root.scene.set_pocket(ent, pid)
    eng_root.scene.set_pos(ent, pos[1], pos[2], pos[3])
    eng_root.scene.set_mesh(ent, mid, {
        color = rgba(item.color, { 0.85, 0.78, 0.55 }),
        metallic = item.metallic or 0.4,
        roughness = 0.45,
        cast_shadow = true,
    })
    return ent
end

local spell_em_fire, spell_em_arc = nil, nil

function M.cast_spell(eng_root, spell, origin, dir, opts)
    opts = opts or {}
    local pid = eng_root.scene.register_pocket(opts.pocket or "world")
    local d = opts.dist or math.min(spell.range or 8.0, 6.0)
    local tx = origin[1] + dir[1] * d
    local ty = origin[2] + dir[2] * d
    local tz = origin[3] + dir[3] * d
    local col = spell.color or { 1.0, 0.5, 0.2 }

    local em = opts.emitter
    if not em then
        if spell.essence == "pyro" then
            if not spell_em_fire then
                spell_em_fire = eng_root.particles.create({
                    pocket = pid, pos = { tx, ty, tz }, dir = { 0, 1, 0 }, rate = 0.0,
                    life = 0.85, speed = 3.2, spread = 1.4,
                    size_start = 0.34, size_end = 0.08,
                    blackbody = true, temp_start = 2600, temp_end = 900, turbulence = 1.6,
                })
            end
            em = spell_em_fire
        else
            if not spell_em_arc then
                spell_em_arc = eng_root.particles.create({
                    pocket = pid, pos = { tx, ty, tz }, dir = { 0, 1, 0 }, rate = 0.0,
                    life = 0.75, speed = 3.6, spread = 1.6,
                    size_start = 0.30, size_end = 0.06,
                    color_start = { col[1], col[2], col[3], 1.0 },
                    color_end = { col[1] * 0.4, col[2] * 0.4, col[3] * 0.4, 0.0 },
                    additive = true, turbulence = 1.4,
                })
            end
            em = spell_em_arc
        end
    end
    eng_root.particles.set_pos(em, tx, ty, tz, pid)
    eng_root.particles.burst(em, 24)

    local clip = eng_root.audio.synth("saw", spell.synth_freq_hz or 320.0, 0.22, (spell.synth_freq_hz or 320.0) * 0.45)
    eng_root.audio.play(clip, tx, ty, tz, pid)
    local hits = eng_root.physics.blast(pid, tx, ty, tz, spell.radius or 3.0, (spell.power or 25.0) * 0.35)

    local sc = opts.sim_cell
    if sc then
        local gx, gy, gz = sc[1], sc[2], sc[3]
        if spell.essence == "pyro" then
            eng_root.sim.set_temp(gx, gy, gz, 560.0, pid)
            eng_root.sim.ignite(gx, gy, gz, pid)
        elseif spell.essence == "cryo" then
            eng_root.sim.set_temp(gx, gy, gz, -30.0, pid)
            eng_root.sim.set_cell(gx, gy, gz, "ice", pid)
        elseif spell.essence == "voltaic" then
            eng_root.sim.set_voltage(gx, gy, gz, 48.0, pid)
        elseif spell.essence == "caustic" then
            eng_root.sim.set_cell(gx, gy, gz, "acid", pid)
        end
    end
    return { impact = { tx, ty, tz }, emitter = em, clip = clip, blast_hits = hits }
end

function M.chunk_streamer(eng_root, planet, opts)
    opts = opts or {}
    local csz = opts.chunk_size or 24.0
    local rad = opts.radius or 1
    local gres = opts.grid_res or 10
    local pid = eng_root.scene.register_pocket(opts.pocket or "world")
    local loaded = {}
    local streamer = { chunk_size = csz, radius = rad, loaded = loaded }

    function streamer:update(wx, wz)
        local ccx = math.floor(wx / csz + 0.5)
        local ccz = math.floor(wz / csz + 0.5)
        local added = {}
        for dz = -rad, rad do
            for dx = -rad, rad do
                local cx, cz = ccx + dx, ccz + dz
                local key = tostring(cx) .. ":" .. tostring(cz)
                if not loaded[key] then
                    local ch = eng_root.gen.planet_chunk(planet, cx, cz, csz, gres)
                    local e = eng_root.scene.spawn("chunk_" .. cx .. "_" .. cz)
                    eng_root.scene.set_pocket(e, pid)
                    eng_root.scene.set_pos(e, 0.0, 0.0, 0.0)
                    eng_root.scene.set_mesh(e, ch.mesh_id, { color = { 1.0, 1.0, 1.0, 1.0 }, roughness = 0.92 })
                    ch.entity = e
                    loaded[key] = ch
                    added[#added + 1] = ch
                end
            end
        end
        for key, ch in pairs(loaded) do
            if math.abs(ch.cx - ccx) > rad + 1 or math.abs(ch.cz - ccz) > rad + 1 then
                eng_root.scene.despawn(ch.entity)
                loaded[key] = nil
            end
        end
        local count = 0
        for _ in pairs(loaded) do count = count + 1 end
        return count, added
    end

    function streamer:clear()
        for key, ch in pairs(loaded) do
            eng_root.scene.despawn(ch.entity)
            loaded[key] = nil
        end
    end

    return streamer
end

function M.heraldry(polity)
    local p = polity or {}
    local idx = ((p.charge or 0) % #CHARGE_NAMES) + 1
    local charge = CHARGE_NAMES[idx]
    return {
        charge = charge,
        primary = p.banner_primary or { 0.72, 0.16, 0.16 },
        accent = p.banner_accent or { 0.92, 0.78, 0.24 },
        motto = "Under the " .. charge .. " of " .. (p.name or "the Realm"),
    }
end

function M.tech_tree(seed, genre)
    local g = genre or "fantasy"
    local nodes = {
        { id = 1, era = 0, name = "Fire & Stone",     prereq = {},    unlock = "makeshift" },
        { id = 2, era = 1, name = "Bronze & Masonry", prereq = { 1 }, unlock = "smithy" },
        { id = 3, era = 2, name = "Steel & Guilds",   prereq = { 2 }, unlock = "castle" },
        { id = 4, era = 3, name = "Rifling & Steam",  prereq = { 3 }, unlock = "contemporary" },
        { id = 5, era = 4, name = "Fusion & Warp",    prereq = { 4 }, unlock = "sci_fi" },
    }
    return { seed = seed or 42, genre = g, nodes = nodes }
end

function M.status_apply(target, kind, power)
    local p = power or 10.0
    if kind == "burn" then
        target.temp_c = (target.temp_c or 37.0) + p * 0.8
        target.hp = math.max(0.0, (target.hp or 100.0) - p)
    elseif kind == "freeze" then
        target.temp_c = (target.temp_c or 37.0) - p * 0.9
        target.speed_mult = math.max(0.25, (target.speed_mult or 1.0) * 0.65)
    elseif kind == "shock" then
        target.hp = math.max(0.0, (target.hp or 100.0) - p * 1.15)
        target.speed_mult = math.max(0.3, (target.speed_mult or 1.0) * 0.75)
    elseif kind == "poison" or kind == "bleed" then
        target.hp = math.max(0.0, (target.hp or 100.0) - p * 0.75)
    elseif kind == "haste" then
        target.speed_mult = math.min(2.0, (target.speed_mult or 1.0) * 1.35)
    elseif kind == "shield" then
        target.armor_bonus = (target.armor_bonus or 0.0) + p
    end
    return target
end

function M.merchant(eng_root, seed, settlement, war_factor)
    local st = settlement or { tier = 2, population = 400 }
    local wf = war_factor or 0.0
    local scarcity = math.max(0.5, math.min(2.0, 1.45 - (st.tier or 2) * 0.14))
    local stock = eng_root.gen.loot_roll("merchant", (st.tier or 2) + 1, "", seed or 77)
    for i = 1, #stock.weapons do
        stock.weapons[i].price = math.floor(eng_root.gen.economy_price(stock.weapons[i].value, scarcity, wf, 0.3) + 0.5)
    end
    for i = 1, #stock.armors do
        stock.armors[i].price = math.floor(eng_root.gen.economy_price(stock.armors[i].value, scarcity, wf, 0.3) + 0.5)
    end
    for i = 1, #stock.utilities do
        stock.utilities[i].price = math.floor(eng_root.gen.economy_price(stock.utilities[i].value, scarcity, wf, 0.3) + 0.5)
    end
    return { name = eng_root.gen.name(seed or 77, "person"), stock = stock, scarcity = scarcity, war_factor = wf }
end

function M.schedule(role, hour)
    local h = (hour or 12) % 24
    if h < 6 or h >= 22 then return (role == "guard") and "patrol" or "sleep" end
    if h >= 18 then return (role == "priest") and "pray" or "tavern" end
    if role == "smith" then return "craft" end
    if role == "merchant" then return "trade" end
    if role == "scholar" then return "research" end
    return (role == "guard") and "patrol" or "work"
end

function M.equip_human(eng_root, human, item, slot)
    local sk = slot or "hand_r"
    local bidx = human.sockets and human.sockets[sk] or 13
    local bx, by, bz = eng_root.anim.bone_pos(human.entity, bidx)
    local pid = eng_root.scene.get_pocket(human.entity)
    local ient = M.spawn_item(eng_root, item, {
        pos = { bx or 0.0, by or 1.0, bz or 0.0 },
        pocket = pid,
        name = "eq_" .. sk .. "_" .. (item.kind or "item"),
    })
    local rec = { entity = ient, bone = bidx, slot = sk, item = item }
    human.equipped = human.equipped or {}
    human.equipped[#human.equipped + 1] = rec
    return rec
end

function M.sync_equipment(eng_root, human)
    if not human.equipped then return end
    for i = 1, #human.equipped do
        local rec = human.equipped[i]
        local bx, by, bz = eng_root.anim.bone_pos(human.entity, rec.bone)
        if bx then eng_root.scene.set_pos(rec.entity, bx, by, bz) end
    end
end

function M.spawn_human(eng_root, opts)
    opts = opts or {}
    local pos = opts.pos or { 0.0, 0.0, 0.0 }
    local pid = eng_root.scene.register_pocket(opts.pocket or "world")
    local ent = eng_root.scene.spawn(opts.name or ("human_" .. (opts.style or "realistic") .. "_" .. tostring(opts.seed or 42)))
    eng_root.scene.set_pocket(ent, pid)
    eng_root.scene.set_pos(ent, pos[1], pos[2], pos[3])
    if opts.rot_deg then
        eng_root.scene.set_rot_deg(ent, opts.rot_deg[1] or 0.0, opts.rot_deg[2] or 0.0, opts.rot_deg[3] or 0.0)
    end
    local info = eng_root.gen.human(ent, opts)
    info.entity = ent
    info.pocket_id = pid
    if opts.gait_speed then eng_root.anim.set_gait_speed(ent, opts.gait_speed) end
    if opts.weapon then M.equip_human(eng_root, info, opts.weapon, "hand_r") end
    return info
end

return M
