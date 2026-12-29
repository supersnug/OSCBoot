#include "openosc/gd32h737/usb/controller.hpp"

// USBHS0_IRQn (77) occupies the STM32 OTG_HS_IRQn slot. Recovery leaves the line disabled and
// polls the controller in thread mode; the application services it here.
extern "C" void OTG_HS_IRQHandler() {
    openosc::gd32::usb::controller.service();
}
