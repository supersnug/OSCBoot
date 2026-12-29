#include "openosc/usb/usb_device.hpp"
#include "openosc/usb/supply_ready.hpp"

extern "C" void HAL_PCD_MspInit(PCD_HandleTypeDef* handle) {
    // Display::initialize() already locked PLL3Q to 48 MHz from the 25 MHz crystal.
    // Only touch the USB kernel clock mux (HAL_RCCEx_PeriphCLKConfig would reprogram PLL3).
    if (__HAL_RCC_GET_FLAG(RCC_FLAG_PLL3RDY)) {
        __HAL_RCC_USB_CONFIG(RCC_USBCLKSOURCE_PLL3);
    } else {
        __HAL_RCC_USB_CONFIG(RCC_USBCLKSOURCE_HSI48);
    }
    HAL_PWREx_EnableUSBVoltageDetector();
    __HAL_RCC_USB1_OTG_HS_CLK_ENABLE();
    __HAL_RCC_USB1_OTG_HS_FORCE_RESET();
    __DSB();
    __HAL_RCC_USB1_OTG_HS_RELEASE_RESET();
    GPIO_InitTypeDef gpio{};
    gpio.Pin = GPIO_PIN_11 | GPIO_PIN_12;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio.Alternate = GPIO_AF10_OTG1_HS;
    HAL_GPIO_Init(GPIOA, &gpio);
    // Recovery services HAL_PCD_IRQHandler in thread mode so NOR flash I/O feeds the watchdog.
    HAL_NVIC_DisableIRQ(OTG_HS_IRQn);
    HAL_NVIC_ClearPendingIRQ(OTG_HS_IRQn);
}

extern "C" USBD_StatusTypeDef USBD_LL_Init(USBD_HandleTypeDef* device) {
    auto& pcd = openosc::usbPcd;
    pcd = {};
    pcd.Instance = USB1_OTG_HS;
    pcd.Init.dev_endpoints = 9;
    pcd.Init.speed = PCD_SPEED_FULL;
    pcd.Init.phy_itface = PCD_PHY_EMBEDDED;
    pcd.Init.ep0_mps = EP_MPS_64;
    pcd.Init.dma_enable = DISABLE;
    pcd.Init.vbus_sensing_enable = DISABLE;
    pcd.pData = device;
    device->pData = &pcd;
    // VDD33USB from the board (USBREGEN stays 0): its detector, then USB33RDY, before the PHY
    // is used. 10 ms, or 2M register reads should the tick not advance.
    HAL_PWREx_EnableUSBVoltageDetector();
    if (!openosc::usb::supplyReady([] { return (PWR->CR3 & PWR_CR3_USB33RDY) != 0; }, HAL_GetTick, 10, 2000000))
        return USBD_FAIL;
    if (HAL_PCD_Init(&pcd) != HAL_OK
        || HAL_PCDEx_SetRxFiFo(&pcd, 256) != HAL_OK
        || HAL_PCDEx_SetTxFiFo(&pcd, 0, 64) != HAL_OK
        || HAL_PCDEx_SetTxFiFo(&pcd, 1, 128) != HAL_OK) return USBD_FAIL;
    return USBD_OK;
}
extern "C" void OTG_HS_IRQHandler() { HAL_PCD_IRQHandler(&openosc::usbPcd); }

