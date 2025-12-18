--[[
    Camera Control Script for ScriptBridge

    This script provides camera manipulation with its own UI.
    Load it from the ScriptBridge UI to enable camera features.
]]

-- State
local currentFov = 45.0  -- degrees
local showWindow = true

function OnLoad()
    print("[camera] Camera control script loaded!")
    -- Get initial FOV
    local cam = Game.Camera.GetCurrent()
    if cam and cam:IsValid() then
        currentFov = cam.Fov * (180.0 / 3.14159)
    end
end

function OnUnload()
    -- Reset FOV when unloading
    local cam = Game.Camera.GetCurrent()
    if cam and cam:IsValid() then
        cam.Fov = 45.0 * (3.14159 / 180.0)
    end
    print("[camera] Camera control script unloaded")
end

-- This function is called every frame to draw UI
function OnDrawUI()
    if not showWindow then return end

    if ImGui.Begin("Camera Control") then
        local cam = Game.Camera.GetCurrent()

        if cam and cam:IsValid() then
            ImGui.TextColored(0, 1, 0, 1, "Camera Active")
            ImGui.Separator()

            -- FOV Slider
            local newFov, changed = ImGui.SliderFloat("FOV", currentFov, 10.0, 120.0)
            if changed then
                currentFov = newFov
                cam.Fov = currentFov * (3.14159 / 180.0)
            end

            -- Quick FOV buttons
            ImGui.Separator()
            ImGui.Text("Quick Presets:")

            if ImGui.Button("45°") then
                currentFov = 45.0
                cam.Fov = currentFov * (3.14159 / 180.0)
            end
            ImGui.SameLine()

            if ImGui.Button("60°") then
                currentFov = 60.0
                cam.Fov = currentFov * (3.14159 / 180.0)
            end
            ImGui.SameLine()

            if ImGui.Button("90°") then
                currentFov = 90.0
                cam.Fov = currentFov * (3.14159 / 180.0)
            end
            ImGui.SameLine()

            if ImGui.Button("120°") then
                currentFov = 120.0
                cam.Fov = currentFov * (3.14159 / 180.0)
            end

            ImGui.Separator()

            -- Info
            ImGui.Text(string.format("Current FOV: %.1f°", currentFov))
            ImGui.Text(string.format("NearZ: %.3f", cam.NearZ))
            ImGui.Text(string.format("FarZ: %.1f", cam.FarZ))

        else
            ImGui.TextColored(1, 1, 0, 1, "Waiting for Camera...")
            ImGui.TextWrapped("Enter a level to access camera controls.")
        end
    end
    -- ImGui.End() must ALWAYS be called after ImGui.Begin(), even if Begin() returns false
    ImGui.End()
end

-- Console functions (can be called from Lua console if available)
function SetFOV(degrees)
    local cam = Game.Camera.GetCurrent()
    if cam and cam:IsValid() then
        currentFov = degrees
        cam.Fov = degrees * (3.14159 / 180.0)
        print(string.format("[camera] FOV set to %.1f°", degrees))
    end
end

function GetFOV()
    return currentFov
end

