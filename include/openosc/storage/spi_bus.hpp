#pragma once
#include <cstddef>
#include <cstdint>
#include "stm32h7xx_hal.h"

namespace openosc {
class SpiBus {
public:
    bool initialize();
    bool transaction(const uint8_t* command, uint16_t commandSize,
                     const uint8_t* write, uint8_t* read, size_t size);
private:
    bool transfer(const uint8_t* write, uint8_t* read, uint16_t size);
    SPI_HandleTypeDef handle_{};
};
}

