#include "LuaBinder.h"
#include "ImGuiStackTracker.h"
#include <imgui.h>
#include <string>
#include <Logging.h>

// Fork maintained at: libs/sol_ImGui (originally from MSeys/sol2_ImGui_Bindings)
#include "sol_ImGui.h"

void BindImGuiModule(sol::state& lua) {

    sol_ImGui::Init(lua);
    

    sol::table imgui = lua["ImGui"];
    

    sol::function origBegin1 = imgui["Begin"];
    sol::function origEnd = imgui["End"];
    sol::function origBeginChild = imgui["BeginChild"];
    sol::function origEndChild = imgui["EndChild"];
    sol::function origBeginCombo = imgui["BeginCombo"];
    sol::function origEndCombo = imgui["EndCombo"];
    sol::function origBeginPopup = imgui["BeginPopup"];
    sol::function origBeginPopupModal = imgui["BeginPopupModal"];
    sol::function origEndPopup = imgui["EndPopup"];
    
    imgui["Begin"] = [origBegin1](sol::variadic_args args) {
        ImGuiStackTracker::OnBegin();
        return origBegin1(args);
    };
    
    imgui["End"] = [origEnd]() {
        ImGuiStackTracker::OnEnd();
        origEnd();
    };
    
    imgui["BeginChild"] = [origBeginChild](sol::variadic_args args) {
        ImGuiStackTracker::OnBeginChild();
        return origBeginChild(args);
    };
    
    imgui["EndChild"] = [origEndChild]() {
        ImGuiStackTracker::OnEndChild();
        origEndChild();
    };
    
    imgui["BeginCombo"] = [origBeginCombo](sol::variadic_args args) {
        auto result = origBeginCombo(args);
        if (result.valid()) {
            sol::object resultObj = result;
            if (resultObj.is<bool>() && resultObj.as<bool>()) {
                ImGuiStackTracker::OnBeginCombo();
            }
        }
        return result;
    };
    
    imgui["EndCombo"] = [origEndCombo]() {
        ImGuiStackTracker::OnEndCombo();
        origEndCombo();
    };
    
    imgui["BeginPopup"] = [origBeginPopup](sol::variadic_args args) {
        auto result = origBeginPopup(args);
        if (result.valid()) {
            sol::object resultObj = result;
            if (resultObj.is<bool>() && resultObj.as<bool>()) {
                ImGuiStackTracker::OnBeginPopup();
            }
        }
        return result;
    };
    
    imgui["BeginPopupModal"] = [origBeginPopupModal](sol::variadic_args args) {
        auto result = origBeginPopupModal(args);
        if (result.valid()) {
            sol::object resultObj = result;
            if (resultObj.is<bool>() && resultObj.as<bool>()) {
                ImGuiStackTracker::OnBeginPopup();
            }
        }
        return result;
    };
    
    imgui["EndPopup"] = [origEndPopup]() {
        ImGuiStackTracker::OnEndPopup();
        origEndPopup();
    };
    
    Logger::Debug("[BindImGui] ImGui bindings initialized with stack tracking");
}
