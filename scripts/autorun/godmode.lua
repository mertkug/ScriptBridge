--[[
    Autorun Script: God Mode

    This script is in the 'autorun' folder, so it will automatically
    load when a level is loaded.

    It enables invincibility and invisibility for the player.
]]

local isEnabled = false

function OnLoad()
    print("[godmode] Autorun script loaded!")

    -- Wait a moment for player to be ready
    -- In a real implementation, you might want to use a callback system
end

function EnableGodMode()
    if Game.Player.IsValid() then
        Game.Player.SetInvincible(true)
        Game.Player.SetInvisible(true)
        isEnabled = true
        print("[godmode] God mode ENABLED - You are invincible and invisible!")
    else
        print("[godmode] Cannot enable god mode - player not valid")
    end
end

function DisableGodMode()
    if Game.Player.IsValid() then
        Game.Player.SetInvincible(false)
        Game.Player.SetInvisible(false)
        isEnabled = false
        print("[godmode] God mode DISABLED")
    end
end

function ToggleGodMode()
    if isEnabled then
        DisableGodMode()
    else
        EnableGodMode()
    end
end

function OnUnload()
    -- Disable god mode when script is unloaded
    if isEnabled then
        DisableGodMode()
    end
    print("[godmode] Script unloaded")
end

