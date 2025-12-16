================================================================================
                        ScriptBridge - Lua Scripts
================================================================================

Welcome to ScriptBridge! This folder contains Lua scripts that extend
HITMAN 3's functionality.

FOLDER STRUCTURE:
-----------------
  scripts/
    ├── autorun/          <- Scripts here load AUTOMATICALLY when a level loads
    │   └── godmode.lua   <- Example: Auto-enables god mode
    ├── camera.lua        <- Camera control (FOV, zoom)

HOW TO USE:
-----------
1. Place your .lua files in this folder (or autorun/ for auto-loading)
2. In-game, press ~ to open the SDK menu
3. Click "ScriptBridge"
4. In the "Lua Scripts" section, click "Load" next to your script

AVAILABLE APIs:
---------------
Game.Player:
  - Game.Player.IsValid()           -- Check if player exists
  - Game.Player.GetPosition()       -- Returns {x, y, z}
  - Game.Player.SetPosition(x,y,z)  -- Teleport player
  - Game.Player.Teleport(x,y,z)     -- Same as SetPosition
  - Game.Player.SetInvincible(bool) -- Toggle invincibility (no damage)
  - Game.Player.IsInvincible()      -- Check invincibility status
  - Game.Player.SetInvisible(bool)  -- Toggle invisibility (NPCs can't see)
  - Game.Player.IsInvisible()       -- Check invisibility status
  - Game.Player.GetOutfitName()     -- Get current outfit name

Game.Camera:
  - Game.Camera.GetCurrent()        -- Get active camera
  - cam.Fov                         -- Field of view (radians)
  - cam.NearZ, cam.FarZ             -- Clip planes

SCRIPT LIFECYCLE:
-----------------
Your script can define these functions:

  function OnLoad()
      -- Called when script is loaded
      print("Hello from my script!")
  end

  function OnUnload()
      -- Called when script is unloaded
      -- Clean up here (disable cheats, etc.)
  end

HOT RELOAD:
-----------
If "Hot Reload" is enabled in the UI, your script will automatically reload
when you save changes to the .lua file. Great for development!

EXAMPLE SCRIPT:
---------------
  -- my_script.lua
  function OnLoad()
      print("Script loaded!")

      if Game.Player.IsValid() then
          -- Enable god mode
          Game.Player.SetInvincible(true)
          Game.Player.SetInvisible(true)
          print("God mode enabled!")
      end
  end

  function OnUnload()
      -- Disable god mode when script unloads
      if Game.Player.IsValid() then
          Game.Player.SetInvincible(false)
          Game.Player.SetInvisible(false)
      end
  end

================================================================================
For more info, visit: https://github.com/mertkug/ScriptBridge
================================================================================

