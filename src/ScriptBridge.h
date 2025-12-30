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
#include <memory>
#include <atomic>
#include <thread>
#include <chrono>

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
    
    // Shutdown coordination flags
    std::atomic<bool> m_PendingShutdown{false};    // Set by destructor
    std::atomic<bool> m_ShutdownComplete{false};   // Set by OnFrameUpdate when done

    // Camera FOV Control
    float m_TargetFov = 0.785398f; // 45 degrees in radians

    // IMPORTANT: m_Lua as unique_ptr allows deferred destruction
    // This enables reset() to be called outside Lua callback context
    std::unique_ptr<sol::state> m_Lua;
    
    sol::protected_function m_LuaGetCameraData;
    sol::protected_function m_LuaSetCameraFov;
};

DECLARE_ZHM_PLUGIN(ScriptBridge)
