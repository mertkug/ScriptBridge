#pragma once

#include <IPluginInterface.h>

// Math types must be included first
#include <Glacier/ZMath.h>
#include <Glacier/ZPrimitives.h>

#include <Glacier/SGameUpdateEvent.h>
#include <Glacier/ZScene.h>
#include <Glacier/ZActor.h>
#include <Glacier/ZEntity.h>
#include <sol/sol.hpp>

class ScriptBridge : public IPluginInterface {
public:
    void OnEngineInitialized() override;
    ~ScriptBridge() override;
    void OnDrawMenu() override;
    void OnDrawUI(bool p_HasFocus) override;

private:
    void OnFrameUpdate(const SGameUpdateEvent& p_UpdateEvent);

    DECLARE_PLUGIN_DETOUR(ScriptBridge, void, OnLoadScene, ZEntitySceneContext*, SSceneInitParameters&);
    DECLARE_PLUGIN_DETOUR(ScriptBridge, void, OnClearScene, ZEntitySceneContext*, bool);
    DECLARE_PLUGIN_DETOUR(ScriptBridge, void, OnActorCreated, ZActor*, ZComponentCreateInfo*);

    // Camera Detours for Invisibility
    DECLARE_PLUGIN_DETOUR(ScriptBridge, void, ZSecuritySystemCameraManager_OnFrameUpdate, ZSecuritySystemCameraManager*, const SGameUpdateEvent* const);
    DECLARE_PLUGIN_DETOUR(ScriptBridge, void, ZSecuritySystemCamera_FrameUpdate, ZSecuritySystemCamera*, const SGameUpdateEvent* const);

    bool m_ShowMessage = false;

    // Camera FOV Control
    float m_TargetFov = 0.785398f; // 45 degrees in radians

    sol::protected_function m_LuaGetCameraData;
    sol::protected_function m_LuaSetCameraFov;

    sol::state m_Lua;  // Persistent LuaJIT state
};

DECLARE_ZHM_PLUGIN(ScriptBridge)
