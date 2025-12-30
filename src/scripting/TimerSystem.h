#pragma once

#include <string>
#include <functional>
#include <unordered_map>
#include <vector>
#include <cstdint>

#define SOL_ALL_SAFETIES_ON 1
#include <sol/sol.hpp>

class TimerSystem {
public:
    static TimerSystem& Get();

    using TimerId = uint32_t;

    void Initialize(sol::state& lua);
    void Shutdown();
    void Update(float deltaTime);

    // Create a one-shot timer
    TimerId After(float delay, sol::function callback, const std::string& scriptName);

    // Create a repeating timer
    TimerId Every(float interval, sol::function callback, const std::string& scriptName);

    // Cancel a specific timer
    bool Cancel(TimerId id);

    // Cancel all timers for a script (called on script unload)
    void CancelAllForScript(const std::string& scriptName);

    // Get active timer count
    size_t GetActiveCount() const { return m_Timers.size(); }

private:
    TimerSystem() = default;
    ~TimerSystem() = default;
    TimerSystem(const TimerSystem&) = delete;
    TimerSystem& operator=(const TimerSystem&) = delete;

    struct Timer {
        TimerId id;
        float delay;
        float elapsed;
        bool repeating;
        sol::function callback;
        std::string scriptName;
        bool markedForRemoval = false;
    };

    TimerId m_NextId = 1;
    std::unordered_map<TimerId, Timer> m_Timers;
    bool m_IsUpdating = false;
    std::vector<TimerId> m_PendingRemovals;
};
