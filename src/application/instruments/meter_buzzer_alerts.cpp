#include "openosc/application/controller.hpp"
#include "openosc/companion/alert_tones.hpp"
#include "openosc/companion/link.hpp"
#include <iterator>

namespace openosc {
void ApplicationController::serviceBuzzerAlerts(uint32_t now) {
    auto &link = companion::link();
    const bool master = prefs_.meter.buzzerAlerts;
    const bool meter = state_.mode == MeasurementMode::Multimeter && data_.meterEnabled();
    const bool warning = meter && meterWarning_.update(prefs_.meter.voltageWarning, data_.meter().latest());
    const bool free = link.buzzerStatus().available;
    if (alertTones_.warningDue(master, warning, now) && free &&
        link.playBuzzer(companion::WarningChirp, std::size(companion::WarningChirp), false))
        alertTones_.warningSent(now);
    if (alertTones_.captureDue(master, prefs_.scope.captureTone, data_.scopeSingleDone(), now) && free &&
        link.playBuzzer(companion::CaptureChirp, std::size(companion::CaptureChirp), false))
        alertTones_.captureSent();
}
}
