#pragma once
namespace openosc {
class ClockControl {
public:
    static bool configure(bool keepBootDisplay);
    static bool configureDisplayClock();
private:
    static bool configureCoreClock();
};
}
