#pragma once
#include "openosc/companion/buzzer.hpp"

namespace openosc::companion {
class Buzzer {
public:
    enum class Cue : uint8_t { Connected, Disconnected, Update, Ready, Find };
    bool play(const uint8_t *data, size_t size, uint32_t now);
    bool hold(const uint8_t *data, size_t size, uint32_t now);
    bool playing() const { return count_ || heldFrequency_; }
    void poll(uint32_t now);
    void stop();
    void load();
    bool alerts() const { return alerts_; }
    bool setAlerts(bool enabled);
    // Set before restarting into an update. The next application boot plays Cue::Ready once.
    bool markBoot();
    bool takeBoot();
    // Find plays on request. The others play only while alerts are on and the player is free.
    bool cue(Cue cue);

private:
    bool startNote(uint32_t now);
    bool output(unsigned frequencyHz);

    BuzzerNote notes_[MaxBuzzerNotes]{};
    size_t count_ = 0, index_ = 0;
    uint32_t deadline_ = 0;
    uint16_t heldFrequency_ = 0;
    bool configured_ = false, alerts_ = false, bootCue_ = false;
};
}
