#include "buzzer.hpp"
#include "network_identity.hpp"
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_timer.h"
#include "nvs.h"

namespace openosc::companion {
namespace {
constexpr auto Pin = GPIO_NUM_1;
constexpr auto Speed = LEDC_LOW_SPEED_MODE;
constexpr auto Timer = LEDC_TIMER_0;
constexpr auto Channel = LEDC_CHANNEL_0;
constexpr auto Resolution = LEDC_TIMER_10_BIT;
constexpr unsigned Duty = (1u << Resolution) / 4;

void releaseTimer() {
    ledc_timer_pause(Speed, Timer);
    ledc_timer_config_t timer{};
    timer.speed_mode = Speed;
    timer.timer_num = Timer;
    timer.deconfigure = true;
    ledc_timer_config(&timer);
}
}

bool Buzzer::play(const uint8_t *data, size_t size, uint32_t now) {
    if (!size) { stop(); return true; }
    const size_t count = size / BuzzerNoteBytes;
    if (size % BuzzerNoteBytes || count > MaxBuzzerNotes) return false;

    for (size_t index = 0; index < count; ++index)
        if (!validBuzzerNote(readBuzzerNote(data + index * BuzzerNoteBytes))) return false;
    for (size_t index = 0; index < count; ++index) notes_[index] = readBuzzerNote(data + index * BuzzerNoteBytes);

    count_ = count;
    index_ = 0;
    heldFrequency_ = 0;
    return startNote(now);
}

bool Buzzer::hold(const uint8_t *data, size_t size, uint32_t now) {
    if (!size) {
        if (heldFrequency_) stop();
        return true;
    }
    if (size != BuzzerNoteBytes) return false;
    const auto note = readBuzzerNote(data);
    if (!note.frequencyHz || !validBuzzerNote(note)) return false;
    if (count_) return true; // A melody already owns playback.
    if (heldFrequency_ != note.frequencyHz && !output(note.frequencyHz)) { stop(); return false; }
    heldFrequency_ = note.frequencyHz;
    deadline_ = now + note.durationMs;
    return true;
}

void Buzzer::poll(uint32_t now) {
    if (!playing() || int32_t(now - deadline_) < 0) return;
    if (heldFrequency_ || ++index_ == count_) stop();
    else startNote(now);
}

void Buzzer::stop() {
    count_ = 0;
    heldFrequency_ = 0;
    if (!configured_) return;
    ledc_stop(Speed, Channel, 0);
    ledc_timer_pause(Speed, Timer);
}

bool Buzzer::startNote(uint32_t now) {
    const auto &note = notes_[index_];
    if (!output(note.frequencyHz)) { stop(); return false; }
    deadline_ = now + note.durationMs;
    return true;
}

void Buzzer::load() {
    alerts_ = bootCue_ = false;
    nvs_handle_t nvs;
    if (nvs_open(SettingsNamespace, NVS_READONLY, &nvs) != ESP_OK) return;
    uint8_t value = 0;
    if (nvs_get_u8(nvs, "alerts", &value) == ESP_OK) alerts_ = value == 1;
    if (nvs_get_u8(nvs, "buzz_boot", &value) == ESP_OK) bootCue_ = value == 1;
    nvs_close(nvs);
}
bool Buzzer::setAlerts(bool enabled) {
    nvs_handle_t nvs;
    if (nvs_open(SettingsNamespace, NVS_READWRITE, &nvs) != ESP_OK) return false;
    const bool saved = nvs_set_u8(nvs, "alerts", enabled ? 1 : 0) == ESP_OK && nvs_commit(nvs) == ESP_OK;
    nvs_close(nvs);
    if (saved) alerts_ = enabled;
    return saved;
}
bool Buzzer::markBoot() {
    nvs_handle_t nvs;
    if (nvs_open(SettingsNamespace, NVS_READWRITE, &nvs) != ESP_OK) return false;
    const bool saved = nvs_set_u8(nvs, "buzz_boot", 1) == ESP_OK && nvs_commit(nvs) == ESP_OK;
    nvs_close(nvs);
    return saved;
}
bool Buzzer::takeBoot() {
    const bool due = bootCue_;
    bootCue_ = false;
    if (!due) return false;
    nvs_handle_t nvs;
    if (nvs_open(SettingsNamespace, NVS_READWRITE, &nvs) == ESP_OK) {
        nvs_erase_key(nvs, "buzz_boot");
        nvs_commit(nvs);
        nvs_close(nvs);
    }
    return alerts_;
}
bool Buzzer::cue(Cue cue) {
    if (cue != Cue::Find && (!alerts_ || playing())) return false;
    static constexpr BuzzerNote connected[] = {{880, 70}, {1175, 120}};
    static constexpr BuzzerNote disconnected[] = {{440, 120}};
    static constexpr BuzzerNote update[] = {{660, 80}, {880, 80}};
    static constexpr BuzzerNote ready[] = {{988, 70}, {1318, 140}};
    static constexpr BuzzerNote find[] = {{1760, 100}, {0, 80}, {1760, 100}, {0, 80}, {1760, 180}};
    const BuzzerNote *notes = connected;
    size_t count = 2;
    switch (cue) {
    case Cue::Connected: break;
    case Cue::Disconnected: notes = disconnected; count = 1; break;
    case Cue::Update: notes = update; break;
    case Cue::Ready: notes = ready; break;
    case Cue::Find: notes = find; count = 5; break;
    }
    uint8_t data[5 * BuzzerNoteBytes];
    for (size_t i = 0; i < count; ++i) writeBuzzerNote(data + i * BuzzerNoteBytes, notes[i]);
    return play(data, count * BuzzerNoteBytes, uint32_t(esp_timer_get_time() / 1000));
}
bool Buzzer::output(unsigned frequencyHz) {
    if (configured_) {
        if (ledc_stop(Speed, Channel, 0) != ESP_OK) return false;
        if (!frequencyHz) return ledc_timer_pause(Speed, Timer) == ESP_OK;
        if (ledc_set_freq(Speed, Timer, frequencyHz) != ESP_OK || ledc_timer_resume(Speed, Timer) != ESP_OK) return false;
    } else {
        if (!frequencyHz) return true;
        ledc_timer_config_t timer{};
        timer.speed_mode = Speed;
        timer.duty_resolution = Resolution;
        timer.timer_num = Timer;
        timer.freq_hz = frequencyHz;
        timer.clk_cfg = LEDC_USE_XTAL_CLK;
        if (ledc_timer_config(&timer) != ESP_OK) return false;
        ledc_channel_config_t channel{};
        channel.gpio_num = Pin;
        channel.speed_mode = Speed;
        channel.channel = Channel;
        channel.timer_sel = Timer;
        if (ledc_channel_config(&channel) != ESP_OK) { releaseTimer(); return false; }
        configured_ = true;
    }
    return ledc_set_duty(Speed, Channel, Duty) == ESP_OK && ledc_update_duty(Speed, Channel) == ESP_OK;
}
}
