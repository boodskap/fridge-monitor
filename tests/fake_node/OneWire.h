// A one-wire bus with pretend DS18B20 probes on it.
#pragma once
#include <vector>

#include "Arduino.h"

struct FakeProbe {
  uint8_t address[8];
  int16_t raw;          // sixteenths of a degree
  bool damaged = false;  // answers with a wrong checksum
};
extern std::vector<FakeProbe> fakeProbes;

class OneWire {
 public:
  explicit OneWire(uint8_t) {}
  bool reset() { at_ = 0; chosen_ = nullptr; return !fakeProbes.empty(); }
  void skip() {}
  void select(const uint8_t a[8]) {
    for (FakeProbe& p : fakeProbes) if (!memcmp(p.address, a, 8)) chosen_ = &p;
  }
  void write(uint8_t) {}
  uint8_t read() {
    if (!chosen_) return 0xFF;
    uint8_t d[9] = {uint8_t(chosen_->raw & 0xFF), uint8_t(chosen_->raw >> 8), 0, 0, 0x5F, 0xFF, 0, 0x10, 0};
    d[8] = crc8(d, 8) ^ (chosen_->damaged ? 1 : 0);
    return d[at_++];
  }
  void reset_search() { next_ = 0; }
  bool search(uint8_t* a) {
    if (next_ >= fakeProbes.size()) return false;
    memcpy(a, fakeProbes[next_++].address, 8);
    return true;
  }
  static uint8_t crc8(const uint8_t* data, uint8_t length) {
    uint8_t crc = 0;
    while (length--) {
      crc ^= *data++;
      for (int i = 0; i < 8; i++) crc = crc & 1 ? (crc >> 1) ^ 0x8C : crc >> 1;
    }
    return crc;
  }

 private:
  size_t next_ = 0;
  int at_ = 0;
  FakeProbe* chosen_ = nullptr;
};
