#pragma once
#include "openosc/companion/buzzer.hpp"
#include <cstdint>

namespace openosc::companion {
// Automatic tones. Diode tones keep the player while they are sounding: a caller sends with
// playBuzzer(..., false) and only records a send that the link accepted.
inline constexpr BuzzerNote WarningChirp[] = {{1760, 70}, {0, 40}, {1760, 90}};
inline constexpr BuzzerNote CaptureChirp[] = {{880, 50}, {1320, 110}};

// Voltage-warning and single-shot capture tones. Both stay silent until their settings are on.
// A warning that stays on repeats at WarningGapMs, not on every sample. A busy player is retried
// at AttemptGapMs and does not drop the event.
class AlertPolicy {
public:
    static constexpr uint32_t WarningGapMs = 10000, AttemptGapMs = 500;

    bool warningDue(bool enabled, bool on, uint32_t now) {
        if (!enabled || !on) { warningEpisode_ = false; return false; }
        if (warningEpisode_ && uint32_t(now - warningSent_) < WarningGapMs) return false;
        if (uint32_t(now - warningTried_) < AttemptGapMs) return false;
        warningTried_ = now;
        return true;
    }
    void warningSent(uint32_t now) { warningEpisode_ = true; warningSent_ = now; }

    // `done` is scopeSingleDone(). The edge is kept until a send is accepted, and discarded when
    // the setting is off so enabling it later does not sound for an old capture.
    bool captureDue(bool master, bool enabled, bool done, uint32_t now) {
        if (!done) { capturePending_ = false; captureDone_ = false; return false; }
        if (!captureDone_) capturePending_ = true;
        captureDone_ = true;
        if (!capturePending_) return false;
        if (!master || !enabled) { capturePending_ = false; return false; }
        if (uint32_t(now - captureTried_) < AttemptGapMs) return false;
        captureTried_ = now;
        return true;
    }
    void captureSent() { capturePending_ = false; }

private:
    bool warningEpisode_ = false, captureDone_ = false, capturePending_ = false;
    uint32_t warningSent_ = 0, warningTried_ = 0, captureTried_ = 0;
};

// Wi-Fi up/down chirps. The first sample only records the level, so waking does not sound.
// While alerts are off the level still tracks, so turning them on does not replay an old edge.
class StatusChirp {
public:
    static constexpr uint32_t GapMs = 8000;

    bool edge(bool enabled, bool up, uint32_t now, bool &rising) {
        if (!seen_) { seen_ = true; up_ = up; return false; }
        if (up == up_) return false;
        if (!enabled) { up_ = up; return false; }
        if (last_ && uint32_t(now - last_) < GapMs) return false;
        up_ = up;
        last_ = now;
        rising = up;
        return true;
    }

private:
    bool seen_ = false, up_ = false;
    uint32_t last_ = 0;
};
}
