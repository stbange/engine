-- Flagship Game 105: Human Atelier — 10-Style Procedural Low-Poly Human & Caricature Showcase

local S = game.state

local SHOWCASE_PROFILES = {
    { style = "realistic_lowres", sex = "female", build = "fit",      hair = "ponytail",      beard = "none",       era = "modern",   top = "jacket",        bottom = "trousers",    shoes = "boots",      hat = "none",       accessory = "scarf"    },
    { style = "caricature",       sex = "male",   build = "fat",      hair = "bald",          beard = "full_beard", era = "medieval", top = "vest",          bottom = "trousers",    shoes = "tall_boots", hat = "beret",      accessory = "monocle",  archetype = "jolly" },
    { style = "ps1_retro",        sex = "male",   build = "fit",      hair = "short_crop",    beard = "stubble",    era = "modern",   top = "hoodie",        bottom = "cargo_pants", shoes = "sneakers",   hat = "beanie",     accessory = "backpack" },
    { style = "faceted_crystal",  sex = "female", build = "slender",  hair = "bob",           beard = "none",       era = "medieval", top = "dress",         bottom = "skirt_long",  shoes = "sandals",    hat = "none",       accessory = "cape"     },
    { style = "heroic_comic",     sex = "male",   build = "muscular", hair = "spiky_locks",   beard = "goatee",     era = "medieval", top = "armor_cuirass", bottom = "greaves",     shoes = "sabatons",   hat = "helmet",     accessory = "cape",     archetype = "brute" },
    { style = "chibi_tactics",    sex = "female", build = "average",  hair = "twin_tails",    beard = "none",       era = "medieval", top = "robe",          bottom = "skirt_short", shoes = "boots",      hat = "wizard_hat", accessory = "none"     },
    { style = "noir_angular",     sex = "male",   build = "slender",  hair = "side_part",     beard = "mustache",   era = "gunpowder",top = "trenchcoat",    bottom = "trousers",    shoes = "shoes",      hat = "fedora",     accessory = "glasses",  archetype = "gaunt" },
    { style = "tabletop_mini",    sex = "male",   build = "heavy",    hair = "braids",        beard = "full_beard", era = "medieval", top = "armor_cuirass", bottom = "greaves",     shoes = "sabatons",   hat = "crown",      accessory = "cape",     plinth = true },
    { style = "anime_cel",        sex = "female", build = "fit",      hair = "long_straight", beard = "none",       era = "sci_fi",   top = "jacket",        bottom = "skirt_short", shoes = "tall_boots", hat = "none",       accessory = "scarf",    outline = true },
    { style = "wooden_mannequin", sex = "androgynous", build = "average", hair = "bald",      beard = "none",       era = "modern",   top = "shirt",         bottom = "trousers",    shoes = "shoes",      hat = "none",       accessory = "none"     },
}

local EXPRESSIONS = { "neutral", "smile", "smirk", "scowl", "surprised" }

local function rebuild_gallery()
    local expr = EXPRESSIONS[S.expr_idx]
    local det = S.details[S.detail_idx]
    for i = 1, #S.models do
        local m = S.models[i]
        local p = SHOWCASE_PROFILES[i]
        local opts = {
            seed = S.base_seed + i * 37,
            style = p.style,
            detail = det,
            archetype = p.archetype,
            sex = p.sex,
            build = p.build,
            hair = p.hair,
            beard = p.beard,
            era = p.era,
            expression = expr,
            caricature = S.caricature_mode and 0.90 or (p.style == "caricature" and 0.85 or 0.0),
            outfit = { top = p.top, bottom = p.bottom, shoes = p.shoes, hat = p.hat, accessory = p.accessory },
            plinth = p.plinth,
            outline = p.outline,
        }
        m.info = eng.gen.human(m.entity, opts)
        eng.anim.set_gait_speed(m.entity, S.walking and 0.85 or 0.0)
        eng.anim.set_talk(m.entity, S.walking and 0.65 or 0.0)
    end
end

function init()
    eng.xr.set_mode("first_person")
    eng.render.set_pipeline("forward")
    eng.render.set_retro({
        preset = "lowres_realism",
        pixel_height = 360,
        volumetric_fog = 0.35,
        ssao = 0.65,
        fog_sun_scatter = 0.72,
        fog_density = 0.008,
        fog_color = { 0.76, 0.80, 0.86 },
        fog_height = 5.0,
        bloom = 0.28,
    })

    eng.render.set_sky(0.28, 0.50, 0.82, 0.78, 0.82, 0.88, 0.24, 0.24, 0.26)
    eng.render.add_light({ type = "dir", pocket = 0, dir = { -0.45, -0.80, -0.38 }, color = { 1.45, 1.38, 1.26 }, shadow = true })
    eng.render.add_light({ type = "point", pocket = 0, pos = { 0.0, 4.2, 2.0 }, color = { 0.95, 0.98, 1.05 }, range = 18.0 })

    local box = eng.asset.box(1, 1, 1)
    local marble = eng.procgen.texture("marble", 105, 128)
    local stone = eng.procgen.texture("stone_brick", 106, 128)

    -- Atelier gallery floor & perimeter walls with solid colliders
    local floor = eng.scene.spawn("atelier_floor")
    eng.scene.set_pocket(floor, 0)
    eng.scene.set_pos(floor, 0.0, -0.25, -2.0)
    eng.scene.set_scale(floor, 22.0, 0.5, 18.0)
    eng.scene.set_mesh(floor, box, { tex = marble, color = { 0.82, 0.80, 0.76, 1.0 }, roughness = 0.55 })
    eng.physics.add_body(floor, { shape = "aabb", motion = "static", pocket = 0, half_extents = { 11.0, 0.25, 9.0 } })

    local walls = {
        { "wall_n",  0.0, 2.5, -10.8, 22.0, 5.0, 0.4 },
        { "wall_s",  0.0, 2.5,   6.8, 22.0, 5.0, 0.4 },
        { "wall_w", -10.8, 2.5, -2.0, 0.4, 5.0, 17.2 },
        { "wall_e",  10.8, 2.5, -2.0, 0.4, 5.0, 17.2 },
    }
    for i = 1, #walls do
        local w = walls[i]
        local e = eng.scene.spawn(w[1])
        eng.scene.set_pocket(e, 0)
        eng.scene.set_pos(e, w[2], w[3], w[4])
        eng.scene.set_scale(e, w[5], w[6], w[7])
        eng.scene.set_mesh(e, box, { tex = stone, color = { 0.68, 0.66, 0.64, 1.0 }, roughness = 0.82 })
        eng.physics.add_body(e, { shape = "aabb", motion = "static", pocket = 0, half_extents = { w[5] * 0.5, w[6] * 0.5, w[7] * 0.5 } })
    end

    -- Spawn all 10 styles in 2 museum rows facing South (+Z) toward visitor
    S.styles = eng.gen.human_styles()
    S.details = eng.gen.human_details()
    S.detail_idx = 1
    S.base_seed = 1050
    S.caricature_mode = false
    S.walking = true
    S.expr_idx = 2
    S.models = {}

    for i = 1, #SHOWCASE_PROFILES do
        local p = SHOWCASE_PROFILES[i]
        local col_idx = ((i - 1) % 5) - 2
        local row_idx = (i <= 5) and 0 or 1
        local px = col_idx * 3.1
        local pz = -2.2 - row_idx * 4.0

        local ped = eng.scene.spawn("pedestal_" .. i)
        eng.scene.set_pocket(ped, 0)
        eng.scene.set_pos(ped, px, 0.12, pz)
        eng.scene.set_scale(ped, 1.35, 0.24, 1.35)
        eng.scene.set_mesh(ped, box, { color = { 0.28, 0.29, 0.33, 1.0 }, roughness = 0.5 })

        local h = eng.gen.spawn_human(eng, {
            seed = S.base_seed + i * 37,
            style = p.style,
            detail = S.details[S.detail_idx],
            archetype = p.archetype,
            sex = p.sex,
            build = p.build,
            hair = p.hair,
            beard = p.beard,
            era = p.era,
            expression = EXPRESSIONS[S.expr_idx],
            outfit = { top = p.top, bottom = p.bottom, shoes = p.shoes, hat = p.hat, accessory = p.accessory },
            plinth = p.plinth,
            outline = p.outline,
            pos = { px, 0.24, pz },
            rot_deg = { 0.0, 180.0, 0.0 },
            gait_speed = 0.85,
            name = "style_" .. p.style,
        })
        S.models[i] = { entity = h.entity, info = h, px = px, pz = pz }
    end

    -- Centerpiece Monarch at AA Near-Realistic tier (4 GPU LODs, 46 bones, 1024px SSS/pore atlas) holding a crafted blade!
    S.history = eng.gen.history({ seed = 105, years = 300, polities = 3 })
    local blade = eng.gen.craft_weapon("sword", "mythril", "leather", 4, 105)
    S.monarch = eng.gen.spawn_human(eng, {
        from_polity = S.history.polities[1],
        style = "realistic_lowres",
        detail = "near_realistic",
        caricature = 0.25,
        weapon = blade,
        pos = { 0.0, 0.0, -8.8 },
        rot_deg = { 0.0, 180.0, 0.0 },
        gait_speed = 0.6,
        name = "atelier_monarch",
    })

    S.px, S.py, S.pz = 0.0, 1.65, 4.2
    S.yaw, S.pitch = 0.0, -0.05
    S.t = 0.0
    eng.camera.set(S.px, S.py, S.pz, S.pitch, S.yaw, 0.0, 0)
end

function update(dt)
    S.t = S.t + dt
    local nyaw, npitch, dx, dz = eng.camera.fps_steer(S.yaw, S.pitch, 5.2, dt)
    S.yaw, S.pitch = nyaw, npitch
    S.px, S.pz = eng.physics.slide_move(0, S.px, S.py - 0.85, S.pz, dx, dz, 0.35)

    -- Subtle head tracking toward the visitor & animated weapon socket tracking
    for i = 1, #S.models do
        local m = S.models[i]
        local look = math.max(-35.0, math.min(35.0, (S.px - m.px) * 4.5))
        eng.anim.set_head_look(m.entity, look, 0.0)
    end
    eng.gen.sync_equipment(eng, S.monarch)

    if eng.input.pressed("interact") then
        S.caricature_mode = not S.caricature_mode
        rebuild_gallery()
    end
    if eng.input.pressed("jump") then
        S.detail_idx = (S.detail_idx % #S.details) + 1
        rebuild_gallery()
    end
    if eng.input.pressed("switch_crew") then
        S.base_seed = S.base_seed + 101
        rebuild_gallery()
    end
    if eng.input.pressed("fire") then
        S.expr_idx = (S.expr_idx % #EXPRESSIONS) + 1
        S.walking = not S.walking
        rebuild_gallery()
    end

    eng.camera.set(S.px, S.py, S.pz, S.pitch, S.yaw, 0.0, 0)
end

function draw()
    local mode = S.caricature_mode and "CARICATURE (0.90)" or "NATURAL STYLE DEFAULT"
    local det_str = S.details[S.detail_idx] .. " (" .. tostring(S.detail_idx - 1) .. "/5)"
    eng.ui.label(eng.i18n.t("title") .. " | Detail: " .. det_str .. " | Mode: " .. mode, 18, 16, 1.0, { 0.98, 0.96, 0.90, 1.0 })
    eng.ui.label("Expression: " .. EXPRESSIONS[S.expr_idx] .. " | Anim: " .. (S.walking and "Walk+Talk" or "Idle Breathe") .. " | Monarch (near_realistic): " .. S.monarch.name, 18, 38, 0.82, { 0.84, 0.92, 1.0, 1.0 })
    eng.ui.label("Front Row: realistic_lowres | caricature | ps1_retro | faceted_crystal | heroic_comic", 18, 60, 0.74, { 0.96, 0.88, 0.65, 1.0 })
    eng.ui.label("Back Row:  chibi_tactics | noir_angular | tabletop_mini | anime_cel | wooden_mannequin", 18, 78, 0.74, { 0.80, 0.95, 0.82, 1.0 })
    eng.ui.label(eng.i18n.t("hud_controls"), 18, 100, 0.72, { 0.86, 0.86, 0.90, 0.92 })
end
