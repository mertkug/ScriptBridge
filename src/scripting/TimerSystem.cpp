#include "TimerSystem.h"
#include <Logging.h>

TimerSystem& TimerSystem::Get() {
    static TimerSystem instance;
    return instance;
}

void TimerSystem::Initialize(sol::state& lua) {
    sol::table timerTable = lua.create_table();

    timerTable.set_function("After", [](sol::this_state s, float delay, sol::function callback) -> TimerId {
        sol::state_view lua(s);

        // Get script name from environment
        std::string scriptName = "unknown";
        sol::environment env = sol::get_environment(callback);
        if (env.valid()) {
            sol::optional<std::string> name = env["SCRIPT_NAME"];
            if (name) scriptName = *name;
        }

        return TimerSystem::Get().After(delay, callback, scriptName);
    });

    timerTable.set_function("Every", [](sol::this_state s, float interval, sol::function callback) -> TimerId {
        sol::state_view lua(s);

        std::string scriptName = "unknown";
        sol::environment env = sol::get_environment(callback);
        if (env.valid()) {
            sol::optional<std::string> name = env["SCRIPT_NAME"];
            if (name) scriptName = *name;
        }

        return TimerSystem::Get().Every(interval, callback, scriptName);
    });

    timerTable.set_function("Cancel", [](TimerId id) -> bool {
        return TimerSystem::Get().Cancel(id);
    });

    timerTable.set_function("CancelAll", [](sol::this_state s) {
        sol::state_view lua(s);

        // Get caller's script name
        std::string scriptName = "unknown";
        // Try to get from current environment
        lua_Debug ar;
        if (lua_getstack(s.L, 1, &ar)) {
            lua_getinfo(s.L, "f", &ar);
            sol::function func(s.L, -1);
            lua_pop(s.L, 1);
            sol::environment env = sol::get_environment(func);
            if (env.valid()) {
                sol::optional<std::string> name = env["SCRIPT_NAME"];
                if (name) scriptName = *name;
            }
        }

        TimerSystem::Get().CancelAllForScript(scriptName);
    });

    lua["Timer"] = timerTable;

    Logger::Info("[TimerSystem] Initialized");
}

void TimerSystem::Shutdown() {
    m_Timers.clear();
    m_PendingRemovals.clear();
    m_NextId = 1;
}

void TimerSystem::Update(float deltaTime) {
    if (m_Timers.empty()) return;

    m_IsUpdating = true;

    for (auto& [id, timer] : m_Timers) {
        if (timer.markedForRemoval) continue;

        timer.elapsed += deltaTime;

        if (timer.elapsed >= timer.delay) {
            // Execute callback
            auto result = timer.callback();
            if (!result.valid()) {
                sol::error err = result;
                Logger::Warn("[TimerSystem] Timer callback error in '{}': {}",
                    timer.scriptName, err.what());
            }

            if (timer.repeating) {
                timer.elapsed = 0.0f;
            } else {
                timer.markedForRemoval = true;
                m_PendingRemovals.push_back(id);
            }
        }
    }

    m_IsUpdating = false;

    // Remove completed one-shot timers
    for (TimerId id : m_PendingRemovals) {
        m_Timers.erase(id);
    }
    m_PendingRemovals.clear();
}

TimerSystem::TimerId TimerSystem::After(float delay, sol::function callback, const std::string& scriptName) {
    TimerId id = m_NextId++;

    Timer timer;
    timer.id = id;
    timer.delay = delay;
    timer.elapsed = 0.0f;
    timer.repeating = false;
    timer.callback = callback;
    timer.scriptName = scriptName;

    m_Timers[id] = std::move(timer);

    Logger::Debug("[TimerSystem] Created one-shot timer {} for '{}' ({}s)", id, scriptName, delay);
    return id;
}

TimerSystem::TimerId TimerSystem::Every(float interval, sol::function callback, const std::string& scriptName) {
    TimerId id = m_NextId++;

    Timer timer;
    timer.id = id;
    timer.delay = interval;
    timer.elapsed = 0.0f;
    timer.repeating = true;
    timer.callback = callback;
    timer.scriptName = scriptName;

    m_Timers[id] = std::move(timer);

    Logger::Debug("[TimerSystem] Created repeating timer {} for '{}' (every {}s)", id, scriptName, interval);
    return id;
}

bool TimerSystem::Cancel(TimerId id) {
    auto it = m_Timers.find(id);
    if (it == m_Timers.end()) {
        return false;
    }

    if (m_IsUpdating) {
        it->second.markedForRemoval = true;
        m_PendingRemovals.push_back(id);
    } else {
        m_Timers.erase(it);
    }

    Logger::Debug("[TimerSystem] Cancelled timer {}", id);
    return true;
}

void TimerSystem::CancelAllForScript(const std::string& scriptName) {
    std::vector<TimerId> toRemove;

    for (auto& [id, timer] : m_Timers) {
        if (timer.scriptName == scriptName) {
            toRemove.push_back(id);
        }
    }

    for (TimerId id : toRemove) {
        Cancel(id);
    }

    if (!toRemove.empty()) {
        Logger::Debug("[TimerSystem] Cancelled {} timers for script '{}'", toRemove.size(), scriptName);
    }
}
