#pragma once
#include "openosc/board/generated/zt706s.hpp"
#include "openosc/board/gpio.hpp"

namespace openosc::board {
// Not yet run on hardware. See https://github.com/supersnug/OSCBoot/wiki/ZT-706S.
struct Zt706s : Zt706sIdentity {
    // Active high on both boards.
    static constexpr InputPin PowerKey{{Port::A, 6}, Pull::None};
    static constexpr uint16_t BootPowerControlWord = 0x1000;
};
} // namespace openosc::board
