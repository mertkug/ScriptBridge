-- Godmode Script for ScriptBridge

function OnLoad()
    print("[AICrippleExplore] loaded")
end

function OnUnload()
    if Game.Player.IsValid() then
        if Game.Player.IsAIBehaviorsDisabled() then
            Game.Player.SetAIBehaviorsDisabled(false)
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
        local isInvincible = Game.Player.IsAIBehaviorsDisabled()
        local newInvincible, pressedInvincible = ImGui.Checkbox("IsAIBehaviorsDisabled", isInvincible)

        if pressedInvincible then
            Game.Player.SetAIBehaviorsDisabled(newInvincible)
            print("[Godmode] Invincibility: " .. tostring(newInvincible))
        end

    else
        ImGui.Text("Player not found")
    end

    ImGui.End()
end

