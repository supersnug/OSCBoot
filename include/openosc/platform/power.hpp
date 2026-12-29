#pragma once
namespace openosc {
class PowerControl {
public:
    static void backlight(bool enabled);
    [[noreturn]] static void powerOff();
};
}
