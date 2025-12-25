-- teleport.lua
-- Teleport Hitman to any location using an ImGui window

-- Custom coordinates (persistent across frames)
local x = 0.0
local y = 0.0
local z = 0.0

function OnLoad()
    print("[teleport] Script loaded!")
end

function OnDrawUI()
    if not ImGui.Begin("Teleport") then
        ImGui.End()
        return
    end
    
    -- Current position display
    if Game.Player.IsValid() then
        local pos = Game.Player.GetPosition()
        if pos then
            ImGui.Text(string.format("Current: %.2f, %.2f, %.2f", pos.x, pos.y, pos.z))
        end
    else
        ImGui.Text("Player not available")
    end
    
    ImGui.Separator()
    
    -- Custom coordinate inputs
    -- Note: InputFloat returns (newValue, changed) not (changed, newValue)
    ImGui.Text("Teleport to coordinates:")
    x = ImGui.InputFloat("X", x)
    y = ImGui.InputFloat("Y", y)
    z = ImGui.InputFloat("Z", z)
    
    if ImGui.Button("Teleport") then
        Game.Player.Teleport(x, y, z)
        print(string.format("[Teleport] Moved to %.2f, %.2f, %.2f", x, y, z))
    end
    
    ImGui.SameLine()
    
    if ImGui.Button("Get Current") then
        local currentPos = Game.Player.GetPosition()
        if currentPos then
            x = currentPos.x
            y = currentPos.y
            z = currentPos.z
        end
    end
    
    ImGui.Separator()
    
    -- Quick offset buttons
    ImGui.Text("Quick Offset:")
    
    if ImGui.Button("Up +5") then
        local p = Game.Player.GetPosition()
        if p then
            Game.Player.Teleport(p.x, p.y + 5, p.z)
        end
    end
    
    ImGui.SameLine()
    
    if ImGui.Button("Down -5") then
        local p = Game.Player.GetPosition()
        if p then
            Game.Player.Teleport(p.x, p.y - 5, p.z)
        end
    end
    
    ImGui.SameLine()
    
    if ImGui.Button("Forward +5") then
        local p = Game.Player.GetPosition()
        if p then
            Game.Player.Teleport(p.x, p.y, p.z + 5)
        end
    end
    
    ImGui.End()
end
