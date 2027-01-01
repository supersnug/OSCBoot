#pragma once
#include "openosc/update/layout.hpp"
#include "openosc/display/display.hpp"
#include <cstddef>
#include <cstdint>

namespace openosc::loader {
constexpr uint32_t ResetBase = 0x08000000;
#ifdef OPENOSC_GD32H737
constexpr uint32_t ResetBytes = 0x20000, BodyBase = layout::FlashEnd;
#else
constexpr uint32_t ResetBytes = 0x1c000, BodyBase = layout::LoaderBase;
#endif
constexpr uint32_t BodyBytes = 0x20000;
constexpr bool within(uint32_t address, size_t bytes, uint32_t base, uint32_t capacity) {
    return bytes && address >= base && address - base < capacity && bytes <= capacity - (address - base);
}
constexpr bool writable(uint32_t address, size_t bytes) {
    return within(address, bytes, ResetBase, ResetBytes) || within(address, bytes, BodyBase, BodyBytes);
}
static_assert(!writable(layout::CalibrationBase, 1) && !writable(layout::ApplicationBase, 1));
static_assert(!writable(ResetBase + ResetBytes - 16, 32));

// Addresses are fixed by this loader, never taken from the field-update file.
struct Header {
    char magic[8];
    uint32_t board, resetBytes, bodyBytes, resetCrc, bodyCrc, headerCrc;
};
static_assert(sizeof(Header) == 32);
// Optional record in the boot segment, immediately after its integrity header.
struct VersionRecord {
    char marker[8];
    char version[24];
};
struct ImageInfo {
    const char* version;
    uint32_t bytes, crc;
    bool stock = false;
};
bool stockCandidate(const char* path);
bool candidate(const char* path);
bool installedIntact();
const char* stage(const char* path, Display& screen);
const ImageInfo& stagedInfo(); // Valid after stage succeeds, until the next stage or install.
const char* install(Display& screen);
}
