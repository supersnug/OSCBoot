#include "openosc/platform/board.hpp"
#include "openosc/platform/clocks.hpp"
#include "openosc/platform/control_latch.hpp"
#include "openosc/platform/input.hpp"
#include "openosc/platform/watchdog.hpp"
uint32_t SystemCoreClock = 64000000U;
uint32_t SystemD2Clock = 64000000U;
extern "C" const uint8_t D1CorePrescTable[16] = {0,0,0,0,1,2,3,4,1,2,3,4,6,7,8,9};
extern "C" { volatile openosc::Diagnostics boot_diagnostics = {}; }

namespace openosc {
bool Board::initialize(bool keepBootDisplay) {
    boot_diagnostics.magic = 0x4f534342;
    boot_diagnostics.stage = 1;
    // First: from here on this image owns the watchdog (docs/WATCHDOG.md), and the previous run's
    // cause is read before anything else can overwrite it.
    Watchdog::start();
    ResetDiagnostics::capture(false);
    // Discard interrupt configuration inherited from the previous firmware.
    for (unsigned n = 0; n < 8; ++n) { NVIC->ICER[n] = 0xffffffff; NVIC->ICPR[n] = 0xffffffff; }
    SysTick->CTRL = 0;
    __HAL_RCC_GPIOA_CLK_ENABLE(); __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE(); __HAL_RCC_GPIOE_CLK_ENABLE();
#ifndef OPENOSC_GD32H737
    // Quiesce factory acquisition before reusing RAM and changing clocks.
    for (unsigned controller = 0; controller < 2; ++controller) {
        const uint32_t base = 0x40020000U + controller * 0x400;
        for (unsigned stream = 0; stream < 8; ++stream)
            *reinterpret_cast<volatile uint32_t*>(base + 0x10 + stream * 0x18) &= ~1U;
    }
    TIM1->CR1 &= ~TIM_CR1_CEN; TIM3->CR1 &= ~TIM_CR1_CEN; TIM14->CR1 &= ~TIM_CR1_CEN;
#endif
    // Take over power in both images before clock, display and storage initialization.
    ControlLatch::holdPowerAtBoot();
    if (!keepBootDisplay) LTDC->GCR &= ~LTDC_GCR_LTDCEN;
    HAL_Init();
    __enable_irq();
    if (!ClockControl::configure(keepBootDisplay)) { boot_diagnostics.error = 1; return false; }
    boot_diagnostics.stage = 2;
    Keypad::initialize();
    return true;
}


// Servicing while waiting: not a proof of progress (Watchdog::heartbeat/progress are).
void Board::service() {
    Watchdog::service(HAL_GetTick(), reinterpret_cast<uintptr_t>(__builtin_return_address(0)));
    ++boot_diagnostics.heartbeat;
}
uint32_t Board::milliseconds() { return HAL_GetTick(); }
void Board::delay(uint32_t ms) {
    const auto start = milliseconds();
    while (milliseconds() - start < ms) service();
}
}
extern "C" void SysTick_Handler() {
    HAL_IncTick();
}
extern "C" void HAL_Delay(uint32_t ms) { openosc::Board::delay(ms); }
