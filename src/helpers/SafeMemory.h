#pragma once

#include <string>
#include <cstring>

#ifdef _WIN32
#include <Windows.h>
#endif

namespace SafeMemory {

#ifdef _WIN32
inline bool IsRangeReadable(const void* ptr, size_t size) {
    if (!ptr || size == 0) return false;
    __try {
        const auto* start = static_cast<const volatile char*>(ptr);
        const auto* end = start + size - 1;
        volatile char test = *start;
        test = *end;
        (void)test;
        return true;
    }
    __except(EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

inline bool IsPtrReadable(const void* ptr) {
    return IsRangeReadable(ptr, 1);
}

inline bool Copy(void* dest, const void* src, size_t size) {
    __try {
        std::memcpy(dest, src, size);
        return true;
    }
    __except(EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
#else
inline bool IsRangeReadable(const void* ptr, size_t size) {
    return ptr != nullptr && size > 0;
}

inline bool IsPtrReadable(const void* ptr) {
    return ptr != nullptr;
}

inline bool Copy(void* dest, const void* src, size_t size) {
    if (!dest || !src) return false;
    std::memcpy(dest, src, size);
    return true;
}
#endif

inline std::string ReadCString(const char* ptr, const std::string& fallback = "") {
    if (!ptr || reinterpret_cast<uintptr_t>(ptr) < 0x10000) {
        return fallback;
    }

#ifdef _WIN32
    if (!IsPtrReadable(ptr)) {
        return fallback;
    }
#endif

    return std::string(ptr);
}

} // namespace SafeMemory
