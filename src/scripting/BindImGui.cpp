#include "LuaBinder.h"
#include <imgui.h>
#include <string>

/**
 * @brief Bind ImGui functions to Lua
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
 *           ImGui.End()
 *       end
 *   end
 */
void BindImGuiModule(sol::state& lua) {
    // Create ImGui namespace
    auto imgui = lua.create_named_table("ImGui");

    // =========================================================================
    // WINDOW MANAGEMENT
    // =========================================================================

    imgui.set_function("Begin", [](const std::string& name) -> bool {
        return ImGui::Begin(name.c_str());
    });

    imgui.set_function("BeginWithFlags", [](const std::string& name, int flags) -> bool {
        return ImGui::Begin(name.c_str(), nullptr, flags);
    });

    imgui.set_function("End", []() {
        ImGui::End();
    });

    imgui.set_function("SetNextWindowSize", [](float w, float h, int cond) {
        ImGui::SetNextWindowSize(ImVec2(w, h), cond);
    });

    imgui.set_function("SetNextWindowPos", [](float x, float y, int cond) {
        ImGui::SetNextWindowPos(ImVec2(x, y), cond);
    });

    // =========================================================================
    // COLLAPSING HEADERS & TREES
    // =========================================================================

    imgui.set_function("CollapsingHeader", [](const std::string& label) -> bool {
        return ImGui::CollapsingHeader(label.c_str());
    });

    imgui.set_function("CollapsingHeaderOpen", [](const std::string& label) -> bool {
        return ImGui::CollapsingHeader(label.c_str(), ImGuiTreeNodeFlags_DefaultOpen);
    });

    imgui.set_function("TreeNode", [](const std::string& label) -> bool {
        return ImGui::TreeNode(label.c_str());
    });

    imgui.set_function("TreePop", []() {
        ImGui::TreePop();
    });

    // =========================================================================
    // TEXT & LABELS
    // =========================================================================

    imgui.set_function("Text", [](const std::string& text) {
        ImGui::Text("%s", text.c_str());
    });

    imgui.set_function("TextColored", [](float r, float g, float b, float a, const std::string& text) {
        ImGui::TextColored(ImVec4(r, g, b, a), "%s", text.c_str());
    });

    imgui.set_function("TextWrapped", [](const std::string& text) {
        ImGui::TextWrapped("%s", text.c_str());
    });

    imgui.set_function("BulletText", [](const std::string& text) {
        ImGui::BulletText("%s", text.c_str());
    });

    // =========================================================================
    // BUTTONS
    // =========================================================================

    imgui.set_function("Button", [](const std::string& label) -> bool {
        return ImGui::Button(label.c_str());
    });

    imgui.set_function("ButtonSized", [](const std::string& label, float w, float h) -> bool {
        return ImGui::Button(label.c_str(), ImVec2(w, h));
    });

    imgui.set_function("SmallButton", [](const std::string& label) -> bool {
        return ImGui::SmallButton(label.c_str());
    });

    // =========================================================================
    // CHECKBOX & RADIO
    // =========================================================================

    imgui.set_function("Checkbox", [](const std::string& label, bool value) -> std::tuple<bool, bool> {
        bool changed = ImGui::Checkbox(label.c_str(), &value);
        return std::make_tuple(value, changed);
    });

    // =========================================================================
    // SLIDERS
    // =========================================================================

    imgui.set_function("SliderFloat", [](const std::string& label, float value, float min, float max) -> std::tuple<float, bool> {
        bool changed = ImGui::SliderFloat(label.c_str(), &value, min, max);
        return std::make_tuple(value, changed);
    });

    imgui.set_function("SliderInt", [](const std::string& label, int value, int min, int max) -> std::tuple<int, bool> {
        bool changed = ImGui::SliderInt(label.c_str(), &value, min, max);
        return std::make_tuple(value, changed);
    });

    // =========================================================================
    // INPUT FIELDS
    // =========================================================================

    imgui.set_function("InputFloat", [](const std::string& label, float value) -> std::tuple<float, bool> {
        bool changed = ImGui::InputFloat(label.c_str(), &value);
        return std::make_tuple(value, changed);
    });

    imgui.set_function("InputFloat3", [](const std::string& label, float x, float y, float z) -> std::tuple<float, float, float, bool> {
        float values[3] = {x, y, z};
        bool changed = ImGui::InputFloat3(label.c_str(), values);
        return std::make_tuple(values[0], values[1], values[2], changed);
    });

    imgui.set_function("InputInt", [](const std::string& label, int value) -> std::tuple<int, bool> {
        bool changed = ImGui::InputInt(label.c_str(), &value);
        return std::make_tuple(value, changed);
    });

    // =========================================================================
    // LAYOUT & SPACING
    // =========================================================================

    imgui.set_function("Separator", []() {
        ImGui::Separator();
    });

    imgui.set_function("SameLine", []() {
        ImGui::SameLine();
    });

    imgui.set_function("SameLineSpaced", [](float offset, float spacing) {
        ImGui::SameLine(offset, spacing);
    });

    imgui.set_function("NewLine", []() {
        ImGui::NewLine();
    });

    imgui.set_function("Spacing", []() {
        ImGui::Spacing();
    });

    imgui.set_function("Indent", []() {
        ImGui::Indent();
    });

    imgui.set_function("Unindent", []() {
        ImGui::Unindent();
    });

    // =========================================================================
    // TOOLTIPS & POPUPS
    // =========================================================================

    imgui.set_function("BeginTooltip", []() {
        ImGui::BeginTooltip();
    });

    imgui.set_function("EndTooltip", []() {
        ImGui::EndTooltip();
    });

    imgui.set_function("SetTooltip", [](const std::string& text) {
        ImGui::SetTooltip("%s", text.c_str());
    });

    imgui.set_function("IsItemHovered", []() -> bool {
        return ImGui::IsItemHovered();
    });

    // =========================================================================
    // WINDOW FLAGS (Constants)
    // =========================================================================

    imgui["WindowFlags_None"] = ImGuiWindowFlags_None;
    imgui["WindowFlags_NoTitleBar"] = ImGuiWindowFlags_NoTitleBar;
    imgui["WindowFlags_NoResize"] = ImGuiWindowFlags_NoResize;
    imgui["WindowFlags_NoMove"] = ImGuiWindowFlags_NoMove;
    imgui["WindowFlags_NoCollapse"] = ImGuiWindowFlags_NoCollapse;
    imgui["WindowFlags_AlwaysAutoResize"] = ImGuiWindowFlags_AlwaysAutoResize;

    // Condition flags
    imgui["Cond_None"] = ImGuiCond_None;
    imgui["Cond_Always"] = ImGuiCond_Always;
    imgui["Cond_Once"] = ImGuiCond_Once;
    imgui["Cond_FirstUseEver"] = ImGuiCond_FirstUseEver;
    imgui["Cond_Appearing"] = ImGuiCond_Appearing;
}
