Every plugin has several virtual functions that you can override. Some of the main ones are listed below:

Init(): Called when the plugin is loaded (but possibly before the engine is fully initialized). You can use this function to install hooks and perform other initialization tasks.
OnEngineInitialized(): Called when the engine is fully initialized and can be interacted with. You can usually safely call engine functions (like GameLookpManager::RegisterFrameUpdate) here.
OnDrawUI(): You can use this function to draw custom UI elements using ImGui.
OnDrawMenu(): You can use this function to draw custom menu elements in the SDK's menu using ImGui.
OnDraw3D(): You can use this function to draw custom 3D elements using the provided IRenderer instance.
You can find more information about these functions in IPluginInterface.h.

All plugins also have access to the global SDK() function, which can be used to access various SDK features. For example, you can use SDK()->ScreenToWorld() to convert a screen position to a world position. You can find more information about the SDK interface in IModSDK.h.

Engine functionality is exposed via Globals, Hooks, and Functions, which are briefly explained below:

Globals
These are global engine objects that are exposed by the SDK. You can see all the ones that are available in Globals.h.

You can use globals by accessing them through the Globals instance. For example, to access the ActorManager you can use Globals::ActorManager.

Hooks
Hooks are used to intercept calls to engine functions. You can see all the ones that are available in Hooks.h.

Hooks are generally installed by overriding the Init() function of your plugin. For example, to install a hook on ZEntitySceneContext_LoadScene (which gets called when the game tries to load a new scene) you must do the following:

1. Declare the hook in your plugin's header file.
class MyMod : public IPluginInterface {
// ...
    DECLARE_PLUGIN_DETOUR(MyMod, void, OnLoadScene, ZEntitySceneContext*, ZSceneData&);
};
2. Install the hook in your plugin's Init() function.
void MyMod::Init() {
    Hooks::ZEntitySceneContext_LoadScene->AddDetour(this, &MyMod::OnLoadScene);
}
3. Implement the hook detour function.
DEFINE_PLUGIN_DETOUR(MyMod, void, OnLoadScene, ZEntitySceneContext* th, ZSceneData& p_SceneData) {
    Logger::Trace("Loading scene: {}", p_SceneData.m_sceneName);
    return HookResult<void>(HookAction::Continue());
}
From within this function you can control the flow of the original function. You can either call the original function, skip it, or replace it with your own implementation. You can also modify the arguments of the original function before calling it.

The DEFINE_PLUGIN_DETOUR macro will automatically provide an additional p_Hook parameter that can be used to call the original function. For example, to call the original function you can do the following:

p_Hook->CallOriginal(th, p_SceneData);
Using the HookResult structure, you can control the flow of the original function. For example, to entirely skip calling the original function and return early, you can do the following:

return HookResult<void>(HookAction::Return());
If the hook returns a value, you can return a custom value by doing the following:

return HookResult(HookAction::Return(), 42);
Keep in mind that returning from a hook detour in this way will prevent further detours from other mods from being called.

Functions
Functions are used to call engine functions. You can see all the ones that are available in Functions.h.

Engine functions can generally be called at any time after OnEngineInitialized() has been called. For example, to get the currently active camera entity you can do the following:

const auto s_CurrentCamera = Functions::GetCurrentCamera->Call();
NOTE This part of the wiki is in need of improvements. For now, you can check the various sample mods for reference on how to use the SDK.

4. Publish your mod.
To publish your mod, build and install the x64-Release-Install configuration of your mod project. This will create an _install/x64-Release-Install/bin directory which will contain your mod's DLL file. You can distribute this file to other people. Keep in mind that your mod will only work with the version of the SDK it was compiled with.

5. Update the SDK your mod is using.
As mentioned above, your mod will only work with the version of the SDK it was compiled with. If you want to update your mod to use a newer version of the SDK, open your mods CMakeLists.txt file and change the ZHMMODSDK_VER variable to the latest version found in the releases page


Hooks.h: https://github.com/OrfeasZ/ZHMModSDK/blob/master/ZHMModSDK/Include/Hooks.h
Globals.h: https://github.com/OrfeasZ/ZHMModSDK/blob/master/ZHMModSDK/Include/Globals.h
IPluginInterface.h: https://github.com/OrfeasZ/ZHMModSDK/blob/master/ZHMModSDK/Include/IPluginInterface.h
IModSDK.h: https://github.com/OrfeasZ/ZHMModSDK/blob/master/ZHMModSDK/Include/IModSDK.h
Functions.h: https://github.com/OrfeasZ/ZHMModSDK/blob/master/ZHMModSDK/Include/Functions.h


For types: https://github.com/OrfeasZ/ZHMModSDK/tree/master

Also check folder ZHMModSDK-master

## Mod Analysis & Best Practices

Based on the analysis of the `Mods` folder (specifically `Editor` mod), here are key insights for development:

### Entity Property System
The game uses a reflection-like system for entity properties.
- **Accessing Properties**: Use `ZEntityRef::GetProperty<T>(ZString(name))`
- **Property Types**: Common types include `ZString`, `bool`, `float32`, `SVector3`, `ZEntityRef`, `TEntityRef`, `ZRepositoryID`.
- **Validity Check**: Always check `prop.IsEmpty()` before accessing.
- **Entity References**: When retrieving an entity property (`ZEntityRef`), check `ref.GetEntityIndex().IsValid()` before calling `GetEntity()`.

### Actor Management
- **Iterating Actors**: `Globals::ActorManager->m_aActiveActors` contains the list of active actors.
- **Actor ID**: `Globals::NextActorId` holds the count/next ID.
- **Filtering**: Actors can be filtered by name (`m_sActorName`) or other properties.

### UI & Interaction
- **ImGui Integration**: The SDK provides extensive ImGui support (`OnDrawUI`, `OnDrawMenu`).
- **Selection**: The Editor mod demonstrates how to handle entity selection and manipulation.
- **Resource IDs**: `ZRepositoryID` is used for identifying resources (outfits, items).

### Common Patterns
- **Safety**: Always use `IsValidPtr` or similar checks before accessing pointers.
- **Type Casting**: Use `QueryInterface<T>()` for safe downcasting (e.g., `ZEntityImpl` -> `ZSpatialEntity`).
- **Math**: The game uses `SMatrix`, `SVector3`, etc. Ensure proper inclusion of `ZMath.h` and `ZPrimitives.h`.

## Critical Distinction: Blueprint Properties vs C++ Members

### ❌ WRONG: Using GetProperty for C++ struct members
```cpp
// This will NOT work for ZHitman5 members!
player:GetFloat("m_fHealth")     // FAILS - m_fHealth is not a Blueprint property
player:GetVector3("m_vPosition") // FAILS - Position comes from ZSpatialEntity
```

### ✅ CORRECT: Direct struct member access
```cpp
// Access C++ struct members directly
self->m_bIsInvincible           // Works! (offset 0xE98 in ZHitman5)
self->m_nOutfitCharset          // Works! (offset 0xFC0)
self->m_rOutfitKit.m_pInterfaceRef->m_sCommonName // Works!

// For position, use QueryInterface to get ZSpatialEntity
ZEntityRef ref;
self->GetID(ref);
auto* spatial = ref.QueryInterface<ZSpatialEntity>();
SMatrix worldMatrix = spatial->GetWorldMatrix();
SVector3 pos = {worldMatrix.Trans.x, worldMatrix.Trans.y, worldMatrix.Trans.z};
```

### When to use GetProperty
- **Blueprint Properties**: Properties defined in Entity Blueprints (TEMP/TBLU files)
- **Runtime Properties**: Dynamic properties set by the game at runtime
- **Examples**: `m_PrimitiveScale`, `m_bRemovePhysics` on ZGeomEntity

### When to use Direct Member Access
- **C++ Class Members**: Members defined in header files (ZHitman5.h, ZActor.h, etc.)
- **Fixed Offset Members**: Members with known memory offsets
- **Examples**: `m_bIsInvincible`, `m_rOutfitKit`, `m_nOutfitCharset`

## Key ZHitman5 Members (from ZHitman5.h)
| Member | Offset | Type | Description |
|--------|--------|------|-------------|
| `m_InitialOutfitId` | 0x710 | ZRepositoryID | Initial outfit ID |
| `m_bIsInvincible` | 0xE98 | bool | Invincibility flag |
| `m_pCharacter` | 0xEF0 | TEntityRef<ZCharacter> | Character reference |
| `m_rOutfitKit` | 0xFB0 | TEntityRef<ZGlobalOutfitKit> | Current outfit kit |
| `m_nOutfitCharset` | 0xFC0 | int32 | Outfit character set index |
| `m_nOutfitVariation` | 0xFC4 | int32 | Outfit variation index |

## Position Access Pattern
Position is NOT stored in ZHitman5 directly. Use this pattern:
```cpp
ZEntityRef ref;
entity->GetID(ref);
auto* spatial = ref.QueryInterface<ZSpatialEntity>();
if (spatial) {
    SMatrix worldMatrix = spatial->GetWorldMatrix();
    // Position is in worldMatrix.Trans (x, y, z)
    // Forward direction is worldMatrix.ZAxis
}
```

## Invincibility System (Important!)

**Direct flag access (`m_bIsInvincible`) does NOT fully work!**

The game uses a special entity system for invincibility:

### Proper Method (from Player mod):
1. Spawn a `ZAICrippleEntity` using `[modules:/zaicrippleentity.class].pc_entitytype`
2. Signal it with `SetHeroInvincible` or `SetHeroVulnerable` pin

```cpp
// In Player.cpp:
m_AICrippleEntity.SignalInputPin("SetHeroInvincible");  // Enable
m_AICrippleEntity.SignalInputPin("SetHeroVulnerable"); // Disable
```

### Why Direct Flag Doesn't Work:
- `m_bIsInvincible` is read by some systems but not all
- Damage calculation may bypass this flag
- The game's health/damage system uses multiple checks

### Current Limitation:
ScriptBridge's `SetInvincible()` only sets the flag directly, which may not provide full invincibility. For reliable invincibility, use the Player mod or implement the ZAICrippleEntity spawning system.
