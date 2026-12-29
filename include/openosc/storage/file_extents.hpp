#pragma once
#include "ff.h"
#include <cstdint>

namespace openosc {
// Recovery checks that the Application can map a font pack before publishing it.
class FileExtents {
public:
    // Fragments; a more scattered file is not mapped (Recovery publishes the font pack within them).
    static constexpr unsigned MaxRuns = 8;
    // Scattered: more runs than the map holds, or a chain that loops or leaves the volume (the file is
    // of no use as it lies). Unreadable: FatFs could not read the chain (nothing is known of the file).
    enum class Result : uint8_t { Mapped, Scattered, Unreadable };
    static Result map(FIL& file);
};
}
