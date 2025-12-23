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
        if Game.Player.IsMovementDisabled() then
            Game.Player.SetMovementDisabled(false)
        end
        if Game.Player.IsFiberwireKillDisabled() then
            Game.Player.SetFiberwireKillDisabled(false)
        end
        print("[Godmode] Script unloaded, reset player states.")
    end
end

function OnDrawUI(showUI)
    if not ImGui.Begin("Godmode") then
        ImGui.End()
        return
    end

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

        ImGui.Separator()

        -- Infinite Ammo
        local isInfiniteAmmo = Game.Player.IsInfiniteAmmoEnabled()
        local newInfiniteAmmo, pressedInfiniteAmmo = ImGui.Checkbox("Infinite Ammo", isInfiniteAmmo)

        if pressedInfiniteAmmo then
            Game.Player.SetInfiniteAmmo(newInfiniteAmmo)
            print("[Godmode] Infinite Ammo: " .. tostring(newInfiniteAmmo))
        end

        ImGui.Separator()

        -- Movement Changer
        local isMovementDisabled = Game.Player.IsMovementDisabled()
        local newMovementDisabled, pressedMovementDisabled = ImGui.Checkbox("Disable Movement", isMovementDisabled)
        if pressedMovementDisabled then
            Game.Player.SetMovementDisabled(newMovementDisabled)
            print("[Godmode] Movement Disabled: " .. tostring(newMovementDisabled))
        end

        ImGui.Separator()

        local isFiberwireDisabled = Game.Player.IsFiberwireKillDisabled()
        local newFiberwireDisabled, pressedFiberwireDisabled = ImGui.Checkbox("Disable Fiberwire Kill", isFiberwireDisabled)
        if pressedFiberwireDisabled then
            Game.Player.SetFiberwireKillDisabled(newFiberwireDisabled)
            print("[Godmode] Fiberwire Kill Disabled: " .. tostring(newFiberwireDisabled))
        end

        Imgui.Seperator()

        -- Ledges
        local isLedgesDisabled = Game.Player.IsLedgesDisabled()
        local newLedgesDisabled, pressedLedgesDisabled = ImGui.Checkbox("Disable Ledge Grab", isLedgesDisabled)
        if pressedLedgesDisabled then
            Game.Player.SetLedgesDisabled(newLedgesDisabled)
            print("[Godmode] Ledge Grab Disabled: " .. tostring(newLedgesDisabled))
        end
    else
        ImGui.Text("Player not found")
    end

    ImGui.End()
end

