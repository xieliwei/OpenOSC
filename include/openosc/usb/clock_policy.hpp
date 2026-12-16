#pragma once
#include <cstdint>

namespace openosc::usb {
// The instrument's USB data link (CDC, USBTMC) runs on the 200 MHz profile and, as an experiment,
// on the 280 MHz profile. The 48 MHz USB clock is PLL3Q and does not follow PLL1; the OTG core's
// AHB clock does become the core clock. At 360 MHz a configured device was reset by the host every
// 5-8 s (usbResets 53 -> 56 in 6 s, address 35 -> 0 -> 36), so that profile stays stopped, as does
// the HSI fallback (activeMode() == RunModeCount). 280 MHz still needs a bench check: enumeration
// and the device address stable over minutes, a long transfer, and an SCPI session, while the
// scope is capturing. Charging, VBUS sensing and the battery do not depend on this device;
// Recovery's MSC is a separate device.
struct ClockPolicy {
    static constexpr uint32_t Mode = 0;             // 200 MHz. Remote still enters only this profile.
    static constexpr uint32_t ExperimentalMode = 1; // 280 MHz. Bench validation outstanding.
    static constexpr bool allows(uint32_t activeMode) {
        return activeMode == Mode || activeMode == ExperimentalMode;
    }
};
} // namespace openosc::usb
