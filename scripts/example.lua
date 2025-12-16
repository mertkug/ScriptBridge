--[[
    Example ScriptBridge Lua Script

    This is an example script showing how to use the ScriptBridge API.

    Lifecycle Functions:
    - OnLoad()    : Called when script is loaded
    - OnUnload()  : Called when script is unloaded
    - OnUpdate(dt): Called every frame (if registered)

    Available APIs:
    - Game.Player.IsValid()
    - Game.Player.GetPosition()
    - Game.Player.SetPosition(x, y, z)
    - Game.Player.Teleport(x, y, z)
    - Game.Player.SetInvincible(bool)
    - Game.Player.IsInvincible()
    - Game.Player.SetInvisible(bool)
    - Game.Player.IsInvisible()
    - Game.Player.GetOutfitName()

    - Game.Camera.GetCurrent()
    - cam.Fov, cam.NearZ, cam.FarZ
]]

-- Called when this script is loaded
function OnLoad()
    print("[example] Script loaded!")
    print("[example] Script name: " .. SCRIPT_NAME)
    print("[example] Script path: " .. SCRIPT_PATH)

    -- Check if player is valid
    if Game.Player.IsValid() then
        local pos = Game.Player.GetPosition()
        print(string.format("[example] Player at: %.2f, %.2f, %.2f", pos.x, pos.y, pos.z))
    else
        print("[example] Player not available yet")
    end
end

-- Called when this script is unloaded
function OnUnload()
    print("[example] Script unloaded!")
end

-- You can define custom functions too
function GodMode()
    if Game.Player.IsValid() then
        Game.Player.SetInvincible(true)
        Game.Player.SetInvisible(true)
        print("[example] God mode enabled!")
    end
end

function TeleportUp(distance)
    distance = distance or 10

    if Game.Player.IsValid() then
        local pos = Game.Player.GetPosition()
        Game.Player.SetPosition(pos.x, pos.y, pos.z + distance)
        print(string.format("[example] Teleported up by %.2f", distance))
    end
end

