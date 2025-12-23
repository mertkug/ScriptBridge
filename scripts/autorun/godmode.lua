-- Godmode Script for ScriptBridge

function OnLoad()
    print("[Godmode] Script loaded!")
end

function OnUnload()
    if Game.Player.IsValid() then
        if Game.Player.IsInvincible() then
            Game.Player.SetInvincible(false)
        end
        if Game.Player.IsInfiniteAmmoEnabled() then
            Game.Player.SetInfiniteAmmo(false)
        end
    end
end

function OnDrawUI(showUI)
    if ImGui.Begin("Godmode") then
        if Game.Player.IsValid() then
            -- Invincibility
            local isInvincible = Game.Player.IsInvincible()
            local newInvincible, pressedInvincible = ImGui.Checkbox("Invincible", isInvincible)

            if pressedInvincible then
                Game.Player.SetInvincible(newInvincible)
                print("[Godmode] Invincibility: " .. tostring(newInvincible))
            end

            ImGui.SameLine()

            -- Invisibility
            local isInvisible = Game.Player.IsInvisible()
            local newInvisible, pressedInvisible = ImGui.Checkbox("Invisible", isInvisible)

            if pressedInvisible then
                Game.Player.SetInvisible(newInvisible)
                print("[Godmode] Invisibility: " .. tostring(newInvisible))
            end

            ImGui.SameLine()

            -- Infinite Ammo
            local isInfiniteAmmo = Game.Player.IsInfiniteAmmoEnabled()
            local newInfiniteAmmo, pressedInfiniteAmmo = ImGui.Checkbox("Infinite Ammo", isInfiniteAmmo)

            if pressedInfiniteAmmo then
                Game.Player.SetInfiniteAmmo(newInfiniteAmmo)
                print("[Godmode] Infinite Ammo: " .. tostring(newInfiniteAmmo))
            end
        else
            ImGui.Text("Player not found")
        end
    end
    ImGui.End()
end

