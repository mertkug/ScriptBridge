-- Godmode Script for ScriptBridge

function OnLoad()
    print("[Godmode] Script loaded!")
end

function OnUnload()
    if Game.Player.IsValid() and Game.Player.IsInvincible() then
        Game.Player.SetInvincible(false)
    end
end

function OnDrawUI(showUI)
    if ImGui.Begin("Godmode") then
        if Game.Player.IsValid() then
            -- Get actual state from the game/engine
            local isInvincible = Game.Player.IsInvincible()

            -- sol_ImGui::Checkbox returns (newValue, pressed)
            local isInvincible = Game.Player.IsInvincible()
            local newInvincible, pressedInvincible = ImGui.Checkbox("Is Invincible", isInvincible)

            if pressedInvincible then
                Game.Player.SetInvincible(newInvincible)
                print("[Godmode] Invincibility Toggled: " .. tostring(newInvincible))
            end

            ImGui.SameLine()

            local isInvisible = Game.Player.IsInvisible()
            local newInvisible, pressedInvisible = ImGui.Checkbox("Is Invisible", isInvisible)

            if pressedInvisible then
                Game.Player.SetInvisible(newInvisible)
                print("[Godmode] Invisibility Toggled: " .. tostring(newInvisible))
            end
        else
            ImGui.Text("Player not found")
        end
    end
    ImGui.End()
end

