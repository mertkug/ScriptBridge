-- Actor Spawner Test Script

local spawnedActor = nil
local availableOutfits = {}
local selectedOutfitIndex = 1
local selectedOutfitName = ""
local outfitsLoaded = false

function OnLoad()
    print("[ActorSpawner] Script loaded")
end

function OnUnload()
    print("[ActorSpawner] Script unloaded")
end

function OnDrawUI(showUI)
    if not ImGui.Begin("Actor Spawner") then
        ImGui.End()
        return
    end

    -- Load outfits once
    if not outfitsLoaded then
        local outfits = Game.Actors.GetAvailableOutfits()
        for i, outfit in ipairs(outfits) do
            table.insert(availableOutfits, outfit.name)
        end
        if #availableOutfits > 0 then
            selectedOutfitName = availableOutfits[1]
        end
        outfitsLoaded = true
        print("[ActorSpawner] Loaded " .. #availableOutfits .. " outfits")
    end

    -- Outfit selector
    ImGui.Text("Select Outfit:")
    if ImGui.BeginCombo("##OutfitCombo", selectedOutfitName) then
        for i, name in ipairs(availableOutfits) do
            local isSelected = (i == selectedOutfitIndex)
            if ImGui.Selectable(name, isSelected) then
                selectedOutfitIndex = i
                selectedOutfitName = name
            end
        end
        ImGui.EndCombo()
    end

    ImGui.Separator()

    -- Spawn buttons
    if ImGui.Button("Spawn at Player") then
        if selectedOutfitName ~= "" then
            spawnedActor = Game.Actors.Spawn("TestNPC", selectedOutfitName)
            if spawnedActor then
                print("[ActorSpawner] Spawned: " .. spawnedActor:GetName())
            else
                print("[ActorSpawner] Spawn failed!")
            end
        end
    end

    ImGui.SameLine()

    if ImGui.Button("Spawn at Offset") then
        if selectedOutfitName ~= "" then
            local playerPos = Game.Player.GetPosition()
            local spawnPos = Vector3(playerPos.x + 2, playerPos.y, playerPos.z + 2)
            spawnedActor = Game.Actors.SpawnAt("TestNPC", selectedOutfitName, spawnPos)
            if spawnedActor then
                print("[ActorSpawner] Spawned at: " .. spawnedActor:GetPosition():ToString())
            end
        end
    end

    ImGui.Separator()

    -- Actor info
    if spawnedActor and spawnedActor:IsValid() then
        ImGui.Text("Actor: " .. spawnedActor:GetName())
        local pos = spawnedActor:GetPosition()
        ImGui.Text("Position: " .. pos:ToString())

        if ImGui.Button("Delete Actor") then
            spawnedActor:Kill()
            spawnedActor = nil
        end
    else
        ImGui.Text("No actor spawned")
    end

    ImGui.Separator()

    if ImGui.Button("Delete All") then
        Game.Actors.DeleteAll()
        spawnedActor = nil
    end

    ImGui.SameLine()

    if ImGui.Button("Reload Outfits") then
        availableOutfits = {}
        outfitsLoaded = false
    end

    ImGui.Separator()
    ImGui.Text("Kill Actors:")

    -- Kill actors in radius around player
    if ImGui.Button("Kill Near (5m)") then
        local playerPos = Game.Player.GetPosition()
        if playerPos then
            local count = Game.Actors.KillInRadius(playerPos, 5.0)
            print("[ActorSpawner] Killed " .. count .. " actors near player")
        end
    end

    ImGui.SameLine()

    -- Kill closest actor to player
    if ImGui.Button("Kill Closest") then
        local playerPos = Game.Player.GetPosition()
        if playerPos then
            local killed = Game.Actors.KillClosest(playerPos, 10.0)
            if killed then
                print("[ActorSpawner] Killed closest actor")
                spawnedActor = nil
            else
                print("[ActorSpawner] No actors nearby to kill")
            end
        end
    end

    ImGui.SameLine()

    -- Teleport closest actor away (underground)
    if ImGui.Button("Teleport Away") then
        local playerPos = Game.Player.GetPosition()
        if playerPos then
            local teleported = Game.Actors.TeleportAway(playerPos, 10.0)
            if teleported then
                print("[ActorSpawner] Teleported closest actor underground")
            else
                print("[ActorSpawner] No actors nearby")
            end
        end
    end


    ImGui.Separator()
    ImGui.Text("Kill with Style:")

    -- Kill with different damage types
    if ImGui.Button("Shoot Closest") then
        local playerPos = Game.Player.GetPosition()
        if playerPos then
            Game.Actors.KillClosest(playerPos, 10.0, DamageEvent.Shoot, DeathBehavior.ImpactAnim)
        end
    end

    ImGui.SameLine()

    if ImGui.Button("Electrocute Closest") then
        local playerPos = Game.Player.GetPosition()
        if playerPos then
            Game.Actors.KillClosest(playerPos, 10.0, DamageEvent.Electric, DeathBehavior.NoRagdoll)
        end
    end

    ImGui.SameLine()

    if ImGui.Button("Poison Closest") then
        local playerPos = Game.Player.GetPosition()
        if playerPos then
            Game.Actors.KillClosest(playerPos, 10.0, DamageEvent.Poison, DeathBehavior.NoImpactAnim)
        end
    end

    if ImGui.Button("Burn All (10m)") then
        local playerPos = Game.Player.GetPosition()
        if playerPos then
            local count = Game.Actors.KillInRadius(playerPos, 10.0, DamageEvent.Burn, DeathBehavior.ImpactAnim)
            print("[ActorSpawner] Burned " .. count .. " actors")
        end
    end

    ImGui.Separator()

    -- Show actors in radius
    if ImGui.Button("List Actors (10m)") then
        local playerPos = Game.Player.GetPosition()
        if playerPos then
            local actors = Game.Actors.GetInRadius(playerPos, 10.0)
            print("[ActorSpawner] Found " .. #actors .. " actors within 10m:")
            for i, actor in ipairs(actors) do
                local pos = actor:GetPosition()
                print("  " .. i .. ": " .. actor:GetName() .. " at " .. pos:ToString())
            end
        end
    end


    ImGui.Separator()

    ImGui.Text("Debug / Reverse Engineering:")

    -- Dump vtable of closest actor for analysis
    if ImGui.Button("Dump VTable (closest actor)") then
        local playerPos = Game.Player.GetPosition()
        if playerPos then
            local result = Game.Actors.DisableClosest(playerPos, 10.0)
            if result then
                print("[ActorSpawner] VTable dumped! Check the ZHM Mod SDK log for details.")
            else
                print("[ActorSpawner] No actors found to analyze")
            end
        end
    end

    -- VTable index testing
    ImGui.Text("Test VTable Index:")
    vtableTestIndex = vtableTestIndex or 0
    local changed
    changed, vtableTestIndex = ImGui.InputInt("##vtableIndex", vtableTestIndex)
    
    ImGui.SameLine()
    if ImGui.Button("Call VTable") then
        local playerPos = Game.Player.GetPosition()
        if playerPos then
            print("[ActorSpawner] Calling vtable[" .. vtableTestIndex .. "] on closest actor...")
            local result = Game.Actors.TestVTableCall(playerPos, vtableTestIndex)
            if result then
                print("[ActorSpawner] Call succeeded! Check log for details.")
            else
                print("[ActorSpawner] Call failed or crashed!")
            end
        end
    end

    -- Quick test buttons for interesting indices from dump
    ImGui.Text("Working: vtable[33]. Testing nearby indices:")
    
    -- Row 1: indices 28-35
    for i = 28, 35 do
        if i > 28 then ImGui.SameLine() end
        if ImGui.Button("[" .. i .. "]") then
            local pos = Game.Player.GetPosition()
            if pos then 
                print("[Test] Calling vtable[" .. i .. "]")
                Game.Actors.TestVTableCall(pos, i) 
            end
        end
    end

    -- Row 2: Stub functions (should be safe)
    ImGui.Text("Stub tests (0x387D0 - should be safe):")
    local stubs = {8, 9, 14, 16, 17, 18, 26, 48}
    for idx, i in ipairs(stubs) do
        if idx > 1 then ImGui.SameLine() end
        if ImGui.Button("S[" .. i .. "]") then
            local pos = Game.Player.GetPosition()
            if pos then Game.Actors.TestVTableCall(pos, i) end
        end
    end

    -- Test vtable[33] with explicit true/false parameter
    ImGui.Text("vtable[33] with bool param:")
    if ImGui.Button("[33](true)") then
        local pos = Game.Player.GetPosition()
        if pos then 
            print("[Test] Calling vtable[33](true)")
            Game.Actors.TestVTableCallBool(pos, 33, true) 
        end
    end
    ImGui.SameLine()
    if ImGui.Button("[33](false)") then
        local pos = Game.Player.GetPosition()
        if pos then 
            print("[Test] Calling vtable[33](false)")
            Game.Actors.TestVTableCallBool(pos, 33, false) 
        end
    end

    ImGui.End()
end
