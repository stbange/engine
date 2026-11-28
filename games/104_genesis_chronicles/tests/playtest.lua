-- Deterministic automated playtest for 104_genesis_chronicles
return function(t)
    local S = game.state
    assert(S ~= nil, "game.state missing")

    -- 1. Verify full cosmology -> Tier-3 planet -> chunk streamer -> history chain initialized cleanly
    assert(#S.omniverse.multiverses >= 2, "Omniverse should contain multiverses")
    assert(#S.system.planets >= 2, "Star system should contain planets")
    assert(S.planet.tectonic_plates >= 6 and S.planet.erosion_applied > 0.0, "Tier-3 geological planet must simulate tectonics & erosion")
    assert(S.loaded_chunks == 9, "3x3 lazy planet chunk streamer should load 9 chunks, got " .. tostring(S.loaded_chunks))
    assert(#S.history.polities >= 2 and #S.history.events >= 4 and #S.history.quests >= 1, "400-yr history must produce polities, events & quests")
    assert(S.keep.plan.all_rooms_reachable == true, "Pocket castle keep must pass BFS reachability")
    assert(S.starship.cabin ~= nil and S.starship.plan.walkable_interior == true, "Spaceship must have walkable portal cabin")

    -- 2. Cast pyro spell into systemic chemistry crucible and verify real fire ignites!
    t.step(10)
    eng.input.inject("fire", true)
    t.step(2)
    eng.input.inject("fire", false)
    t.step(25)
    assert(S.spells_cast >= 1, "Pyro spell must cast")
    local fires = eng.sim.active_fires(0)
    assert(fires >= 1, "Pyro spell must ignite systemic oil/wood crucible, got fires=" .. tostring(fires))
    assert(S.target_dummy.hp < 120.0, "Spell status effect must damage target dummy")

    -- 3. Cycle to voltaic spell and cast into copper node
    eng.input.inject("switch_crew", true)
    t.step(1)
    eng.input.inject("switch_crew", false)
    t.step(1)
    eng.input.inject("fire", true)
    t.step(2)
    eng.input.inject("fire", false)
    t.step(10)
    assert(S.spells_cast >= 2, "Voltaic spell must cast")

    -- 4. Salvage & re-craft blade with Interact (`E`)
    eng.input.inject("interact", true)
    t.step(2)
    eng.input.inject("interact", false)
    t.step(5)
    assert(S.craft_count == 2 and S.last_salvage_parts >= 1, "Salvage + recraft must succeed")

    -- 5. Walk West then North straight through the Pocket Castle Keep doorway!
    S.yaw = math.pi * 0.5
    S.pitch = 0.0
    eng.input.inject("up", true)
    t.step(105)
    S.yaw = 0.0
    t.step(115)
    eng.input.inject("up", false)
    assert(S.pocket == S.keep.pocket_id, "Explorer should walk through castle doorway into pocket keep, got pocket=" .. tostring(S.pocket))
end
