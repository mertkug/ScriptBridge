#pragma once

#include <IPluginInterface.h>

#include <Glacier/SGameUpdateEvent.h>
#include <Glacier/ZScene.h>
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

private:
    bool m_ShowMessage = false;
    sol::state m_Lua;  // Persistent LuaJIT state
};

DEFINE_ZHM_PLUGIN(ScriptBridge)
