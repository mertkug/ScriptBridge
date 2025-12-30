#pragma once

/**
 * @brief Tracks ImGui Begin/End call balance for Lua script safety
 * 
 * This helps detect scripts that forget to call ImGui.End() after Begin(),
 * which can corrupt ImGui's internal state.
 */
class ImGuiStackTracker {
public:
    // Track window Begin/End pairs
    static void OnBegin() { s_WindowDepth++; }
    static void OnEnd() { if (s_WindowDepth > 0) s_WindowDepth--; }
    static int GetWindowDepth() { return s_WindowDepth; }
    
    // Track child window Begin/End pairs
    static void OnBeginChild() { s_ChildDepth++; }
    static void OnEndChild() { if (s_ChildDepth > 0) s_ChildDepth--; }
    static int GetChildDepth() { return s_ChildDepth; }
    
    // Track popup Begin/End pairs
    static void OnBeginPopup() { s_PopupDepth++; }
    static void OnEndPopup() { if (s_PopupDepth > 0) s_PopupDepth--; }
    static int GetPopupDepth() { return s_PopupDepth; }
    
    // Track combo/listbox/menu/tree pairs
    static void OnBeginCombo() { s_ComboDepth++; }
    static void OnEndCombo() { if (s_ComboDepth > 0) s_ComboDepth--; }
    static int GetComboDepth() { return s_ComboDepth; }
    
    // Reset all counters (call before each script's OnDrawUI)
    static void Reset() {
        s_WindowDepth = 0;
        s_ChildDepth = 0;
        s_PopupDepth = 0;
        s_ComboDepth = 0;
    }
    
    // Check if all stacks are balanced
    static bool IsBalanced() {
        return s_WindowDepth == 0 && 
               s_ChildDepth == 0 && 
               s_PopupDepth == 0 &&
               s_ComboDepth == 0;
    }
    
    // Get total imbalance count (for error reporting)
    static int GetTotalImbalance() {
        return s_WindowDepth + s_ChildDepth + s_PopupDepth + s_ComboDepth;
    }

private:
    static inline int s_WindowDepth = 0;
    static inline int s_ChildDepth = 0;
    static inline int s_PopupDepth = 0;
    static inline int s_ComboDepth = 0;
};
