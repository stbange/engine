-- Deterministic automated playtest for 105_human_atelier
return function(t)
    local S = game.state
    assert(S ~= nil, "game.state missing")
    assert(#S.styles == 10, "Expected 10 procedural human styles, got " .. tostring(#S.styles))
    assert(#S.models == 10, "Expected all 10 style models spawned")
    assert(S.monarch ~= nil and S.monarch.equipped ~= nil and #S.monarch.equipped == 1, "Monarch must hold equipped procedural blade")

    -- 1. Step 20 frames and verify animated bone socket tracks monarch hand
    t.step(20)
    local hx, hy, hz = eng.anim.bone_pos(S.monarch.entity, S.monarch.sockets.hand_r)
    assert(hx ~= nil and hy > 0.2 and hz ~= nil, "Monarch hand_r bone socket must return valid world position")

    -- 2. Toggle Caricature mode across all 10 styles with Interact (E)
    eng.input.inject("interact", true)
    t.step(2)
    eng.input.inject("interact", false)
    t.step(10)
    assert(S.caricature_mode == true, "Interact must enable caricature mode across gallery")

    -- 3. Re-seed outfits & builds with Tab (switch_crew)
    local old_seed = S.base_seed
    eng.input.inject("switch_crew", true)
    t.step(2)
    eng.input.inject("switch_crew", false)
    t.step(10)
    assert(S.base_seed > old_seed, "Tab must re-seed gallery outfits & faces")

    -- 4. Cycle expression & toggle idle/walk with Fire (Enter)
    eng.input.inject("fire", true)
    t.step(2)
    eng.input.inject("fire", false)
    t.step(15)
    assert(S.walking == false and S.expr_idx == 3, "Fire must cycle expression and toggle gait")

    -- 5. Walk forward through the sunlit gallery between the 10 pedestals
    eng.input.inject("up", true)
    t.step(40)
    eng.input.inject("up", false)
    assert(S.pz < 2.5, "Visitor should advance into gallery, pz=" .. tostring(S.pz))
end
