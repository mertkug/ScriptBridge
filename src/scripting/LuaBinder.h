#pragma once

#include <sol/sol.hpp>

class LuaBinder {
public:
    static void BindAll(sol::state& lua);

private:
    static void BindGlobals(sol::state& lua);
    static void BindCamera(sol::table& gameTable);
    static void BindActors(sol::table& gameTable); // Placeholder for the future
};