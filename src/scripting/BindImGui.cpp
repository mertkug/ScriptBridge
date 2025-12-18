#include "LuaBinder.h"
#include <imgui.h>
#include <string>

// Fork maintained at: libs/sol_ImGui (originally from MSeys/sol2_ImGui_Bindings)
#include "sol_ImGui.h"

/**
 * @brief Bind ImGui functions to Lua using sol_ImGui
 *
 * This allows Lua scripts to create their own UI elements.
 * Scripts can define OnDrawUI() function which will be called every frame.
 *
 * Example Lua usage:
 *   function OnDrawUI()
 *       if ImGui.Begin("My Window") then
 *           ImGui.Text("Hello from Lua!")
 *           if ImGui.Button("Click Me") then
 *               print("Button clicked!")
 *           end
 *       end
 *       ImGui.End()  -- Always call End() after Begin()
 *   end
 *
 * Available functions: See sol_ImGui.h for complete list
 * Includes: Windows, Widgets, Layout, Trees, Tables, Menus, Popups, etc.
 */
void BindImGuiModule(sol::state& lua) {
    // Initialize all ImGui bindings via sol_ImGui
    sol_ImGui::Init(lua);
}
