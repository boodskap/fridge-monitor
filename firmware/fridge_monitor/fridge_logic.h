// What the fridge monitor decides: which probe is in the freezer, when to warn and when to beep.
// It uses no Arduino code, so it can also be tested on a computer. Times are millis(), and only
// differences are used, so it does not matter that they start again after 49 days.
#pragma once
#include <stdint.h>

namespace fridge {

constexpr uint32_t kMinute = 60000;
constexpr int16_t kFreezerBelow = -80;                // tenths of a degree: only a freezer gets this cold
constexpr int16_t kBackBy = 5;                        // this far inside a limit before a warning ends
constexpr uint32_t kSettleTime = 30 * kMinute;        // cold for this long: the probe is in place
constexpr uint32_t kNeverColdTime = 240 * kMinute;    // not cold by then: something is wrong
constexpr uint32_t kFreshTime = 5 * kMinute;          // how long a reading counts as the present one
constexpr uint32_t kLostTime = 10 * kMinute;          // no answer from a probe for this long
constexpr uint32_t kRememberTime = 1440 * kMinute;    // how long a past warm spell is still told

struct Limits {
  int16_t fridgeHigh, fridgeLow, freezerHigh;  // tenths of a degree
  uint32_t delayMs;
};

enum class Place : uint8_t { kUnknown, kFridge, kFreezer };

// One temperature probe. It warns only once the probe has been cold, so that putting it in is quiet.
class Probe {
 public:
  // A new reading, in tenths of a degree.
  void read(int16_t t, uint32_t now, const Limits& limits) {
    if (!started_) start(now);
    answeredAt_ = now;
    lost_ = false;
    temperature_ = t;
    if (place_ == Place::kUnknown) findPlace(t, now, limits);
    if (place_ != Place::kUnknown) follow(t, now, limits);
  }

  // Call this instead when the probe did not answer.
  void missed(uint32_t now) {
    if (started_ && now - answeredAt_ >= kLostTime) lost_ = true;
  }

  // Call this after either of them.
  void tick(uint32_t now) {
    if (place_ == Place::kUnknown && started_ && now - startedAt_ >= kNeverColdTime) neverCold_ = true;
    if (hasSpell_ && !(outside_ && tooWarm_) && now - spellEndedAt_ >= kRememberTime) hasSpell_ = false;
  }

  bool used() const { return started_; }
  Place place() const { return place_; }
  int16_t temperature() const { return temperature_; }
  bool hasReading(uint32_t now) const { return started_ && !lost_ && now - answeredAt_ < kFreshTime; }
  // Not lost while it was still being tried out: a probe that is unplugged then is only forgotten.
  bool alarm() const { return warning_ || neverCold_ || (lost_ && place_ != Place::kUnknown); }

  // The present warm spell, or the last one of the past day, if it was long enough for a warning.
  bool hasSpell() const { return hasSpell_; }
  uint32_t spellMinutes() const { return spellMs_ / kMinute; }
  int16_t warmest() const { return warmest_; }

 private:
  void start(uint32_t now) {
    started_ = true;
    startedAt_ = now;
  }

  void findPlace(int16_t t, uint32_t now, const Limits& limits) {
    if (t <= kFreezerBelow) {
      place_ = Place::kFreezer;
    } else if (t > limits.fridgeHigh || t < limits.fridgeLow) {
      settling_ = false;
    } else if (!settling_) {
      settling_ = true;
      settlingSince_ = now;
    } else if (now - settlingSince_ >= kSettleTime) {
      place_ = Place::kFridge;
    }
    if (place_ != Place::kUnknown) neverCold_ = false;
  }

  void follow(int16_t t, uint32_t now, const Limits& limits) {
    const bool freezer = place_ == Place::kFreezer;
    const int16_t high = freezer ? limits.freezerHigh : limits.fridgeHigh;
    // Once outside, it has to come a little way back in.
    const int16_t warmFrom = outside_ && tooWarm_ ? high - kBackBy : high;
    const int16_t coldFrom = outside_ && !tooWarm_ ? limits.fridgeLow + kBackBy : limits.fridgeLow;
    const bool warm = t > warmFrom;
    const bool cold = !warm && !freezer && t < coldFrom;

    if (!warm && !cold) {
      outside_ = warning_ = false;
      return;
    }
    if (!outside_ || tooWarm_ != warm) {
      outside_ = true;
      tooWarm_ = warm;
      warning_ = false;
      outsideSince_ = now;
      peak_ = t;
    }
    if (t > peak_) peak_ = t;
    if (now - outsideSince_ < limits.delayMs) return;
    warning_ = true;
    if (!warm) return;
    hasSpell_ = true;
    spellMs_ = now - outsideSince_;
    spellEndedAt_ = now;
    warmest_ = peak_;
  }

  Place place_ = Place::kUnknown;
  bool started_ = false, settling_ = false, neverCold_ = false, lost_ = false;
  bool outside_ = false, tooWarm_ = false, warning_ = false, hasSpell_ = false;
  int16_t temperature_ = 0, peak_ = 0, warmest_ = 0;
  uint32_t startedAt_ = 0, answeredAt_ = 0, settlingSince_ = 0;
  uint32_t outsideSince_ = 0, spellMs_ = 0, spellEndedAt_ = 0;
};

// The door contact, which is optional: it counts only once it has been seen closed.
class Door {
 public:
  // Returns true at the moment the door is opened.
  bool read(bool closed, uint32_t now, uint32_t delayMs) {
    const bool wasOpen = open_;
    if (closed) fitted_ = true;
    open_ = fitted_ && !closed;
    if (open_ && !wasOpen) openedAt_ = now;
    alarm_ = open_ && delayMs > 0 && now - openedAt_ >= delayMs;
    return open_ && !wasOpen;
  }
  bool fitted() const { return fitted_; }
  bool isOpen() const { return open_; }
  bool alarm() const { return alarm_; }

 private:
  bool fitted_ = false, open_ = false, alarm_ = false;
  uint32_t openedAt_ = 0;
};

// When to beep: often at first, then every ten minutes so that the battery lasts.
class Beeper {
 public:
  static constexpr uint32_t kOftenFor = 15 * kMinute;
  static constexpr uint32_t kSeldom = 10 * kMinute;
  static constexpr uint32_t kQuietTime = 60 * kMinute;

  // Opening the door answers a temperature warning: somebody is there. Quiet for an hour.
  void quiet(uint32_t now) {
    quiet_ = true;
    quietSince_ = now;
  }
  // Returns how many times to beep now: 3 for the temperature, 2 for the door, 0 for not now.
  int beeps(bool temperature, bool door, uint32_t now) {
    if (quiet_ && now - quietSince_ >= kQuietTime) quiet_ = false;
    if (!temperature) quiet_ = false;
    const int kind = door ? 2 : (temperature && !quiet_ ? 3 : 0);
    if (kind == 0) {
      kind_ = 0;
      return 0;
    }
    if (kind != kind_) {
      kind_ = kind;
      since_ = now;
    } else {
      const uint32_t often = kind == 2 ? kMinute / 2 : kMinute;
      if (now - lastAt_ < (now - since_ < kOftenFor ? often : kSeldom)) return 0;
    }
    lastAt_ = now;
    return kind;
  }

 private:
  int kind_ = 0;
  bool quiet_ = false;
  uint32_t quietSince_ = 0, since_ = 0, lastAt_ = 0;
};

// Raw DS18B20 reading (sixteenths of a degree) to tenths, rounded.
inline int16_t tenths(int16_t raw) {
  const int32_t scaled = static_cast<int32_t>(raw) * 10;
  return static_cast<int16_t>((scaled + (scaled < 0 ? -8 : 8)) / 16);
}

}  // namespace fridge
