-- Entity Property System Test Script

local foundEntities = {}
local selectedIndex = 0
local searchType = "ZActor"
local showProperties = false
local showInterfaces = false

function OnLoad()
    print("[EntityTest] Script loaded")
end

function OnUnload()
    print("[EntityTest] Script unloaded")
end

function OnDrawUI()
    if not ImGui.Begin("Entity Test") then
        ImGui.End()
        return
    end

    -- Search section
    ImGui.Text("Search for entities by type:")
    local changed
    searchType, changed = ImGui.InputText("Type", searchType, 256)

    if ImGui.Button("Search") then
        foundEntities = Game.Entity.FindByType(searchType)
        selectedIndex = 0
        print("[EntityTest] Found " .. #foundEntities .. " entities of type '" .. searchType .. "'")
    end

    ImGui.SameLine()
    if ImGui.Button("Get Player") then
        local player = Game.Entity.GetPlayer()
        if player and player:IsValid() then
            foundEntities = {player}
            selectedIndex = 1
            print("[EntityTest] Got player")
        else
            print("[EntityTest] No player found")
        end
    end

    ImGui.SameLine()
    if ImGui.Button("Find ZActor") then
        foundEntities = Game.Entity.FindByType("ZActor")
        selectedIndex = 0
        print("[EntityTest] Found " .. #foundEntities .. " ZActor entities")
    end

    ImGui.Separator()
    ImGui.Text("Found: " .. #foundEntities .. " entities")

    -- Entity list (show first 50)
    if #foundEntities > 0 then
        local maxShow = math.min(#foundEntities, 50)
        for i = 1, maxShow do
            local entity = foundEntities[i]
            local ok, valid = pcall(function() return entity:IsValid() end)
            if ok and valid then
                local ok2, typeName = pcall(function() return entity:GetTypeName() end)
                local label = i .. ": " .. (ok2 and typeName or "???")
                if ImGui.Selectable(label, selectedIndex == i) then
                    selectedIndex = i
                end
            end
        end
        if #foundEntities > 50 then
            ImGui.Text("... and " .. (#foundEntities - 50) .. " more")
        end
    end

    ImGui.Separator()

    -- Selected entity info
    if selectedIndex > 0 and selectedIndex <= #foundEntities then
        local entity = foundEntities[selectedIndex]
        local ok, valid = pcall(function() return entity and entity:IsValid() end)

        if ok and valid then
            -- Type name
            local ok1, typeName = pcall(function() return entity:GetTypeName() end)
            ImGui.Text("Type: " .. (ok1 and typeName or "ERROR"))

            -- ID (hex string)
            local ok2, id = pcall(function() return entity:GetId() end)
            ImGui.Text("ID: " .. (ok2 and id or "ERROR"))

            -- Position
            local ok3, pos = pcall(function() return entity:GetPosition() end)
            if ok3 and pos then
                ImGui.Text(string.format("Pos: %.2f, %.2f, %.2f", pos.x, pos.y, pos.z))
            elseif not ok3 then
                ImGui.Text("Pos: ERROR")
            else
                ImGui.Text("Pos: N/A (not spatial)")
            end

            ImGui.Separator()

            -- Interfaces toggle
            showInterfaces = ImGui.Checkbox("Show Interfaces", showInterfaces)
            if showInterfaces then
                local ok4, interfaces = pcall(function() return entity:GetInterfaces() end)
                if ok4 and interfaces then
                    ImGui.Text("Interfaces (" .. #interfaces .. "):")
                    for j, iface in ipairs(interfaces) do
                        ImGui.Text("  - " .. iface)
                        if j > 15 then
                            ImGui.Text("  ... and " .. (#interfaces - 15) .. " more")
                            break
                        end
                    end
                else
                    ImGui.Text("Interfaces: ERROR")
                end
            end

            -- Properties toggle
            showProperties = ImGui.Checkbox("Show Properties", showProperties)
            if showProperties then
                local ok5, props = pcall(function() return entity:GetProperties() end)
                if ok5 and props then
                    ImGui.Text("Properties (" .. #props .. "):")
                    for j, prop in ipairs(props) do
                        if j > 25 then
                            ImGui.Text("... and " .. (#props - 25) .. " more")
                            break
                        end
                        local ok6, val = pcall(function() return entity:GetProperty(prop.name) end)
                        local valStr = "?"
                        if ok6 and val ~= nil then
                            if type(val) == "boolean" then
                                valStr = tostring(val)
                            elseif type(val) == "number" then
                                valStr = string.format("%.2f", val)
                            elseif type(val) == "string" then
                                valStr = '"' .. val .. '"'
                            elseif type(val) == "table" and val.x then
                                valStr = string.format("(%.1f, %.1f, %.1f)", val.x, val.y, val.z or 0)
                            else
                                valStr = tostring(val)
                            end
                        elseif not ok6 then
                            valStr = "ERROR"
                        end
                        ImGui.Text("  " .. prop.name .. " (" .. prop.type .. ") = " .. valStr)
                    end
                else
                    ImGui.Text("Properties: ERROR getting list")
                end
            end
        else
            ImGui.Text("Entity invalid or error checking validity")
        end
    end

    ImGui.End()
end
