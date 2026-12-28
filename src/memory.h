#pragma once

#include <cstdint>
#include <cstring>

// Game script memory. Locals are 4 bytes each, so Local_N is at statics + local(N).
// Arrays start with an 8-byte header that holds their length.
namespace memory {

constexpr int kArrayHeader = 8;

constexpr int local(int index) { return index * 4; }
constexpr int element(int array, int stride, int index) { return array + kArrayHeader + stride * index; }

template <typename T = int32_t>
T read(const uint8_t* base, int offset) {
    T value;
    std::memcpy(&value, base + offset, sizeof value);
    return value;
}

template <typename T>
void write(uint8_t* base, int offset, T value) {
    std::memcpy(base + offset, &value, sizeof value);
}

} // namespace memory
