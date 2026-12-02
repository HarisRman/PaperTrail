#ifndef PAPERTRAIL_HASHING_H
#define PAPERTRAIL_HASHING_H

#include "Types.h"

inline std::uint32_t hashKey(Id id) {
    return static_cast<std::uint32_t>(id * 2654435761ULL);
}

inline std::uint32_t hashKey(const string& value) {
    std::uint32_t hash = 2166136261U;
    for (unsigned char byte : value) {
        hash ^= byte;
        hash *= 16777619U;
    }
    return hash;
}

inline std::uint32_t secondHash(const string& value) {
    std::uint32_t hash = 5381;
    for (unsigned char byte : value)
        hash = hash * 33 + byte;
    return hash | 1U;
}

inline int bloomPosition(Id first, Id second, int i, int slots) {
    return static_cast<int>((first + static_cast<Id>(i) * second) % slots);
}

#endif
