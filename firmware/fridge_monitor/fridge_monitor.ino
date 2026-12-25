// Fridge and freezer monitor: Seeed XIAO nRF52840 + Wio-SX1262 + one or two DS18B20 probes, a
// buzzer and an optional door contact. It reads the probes every two minutes, decides by itself and
// beeps by itself, because in a power cut the receiver and the Wi-Fi are off too. Sleeping, radio,
// LoRaWAN and settings are in sensor_node.h, which every sensor product shares.
#include <OneWire.h>

#include "fridge_logic.h"
#include "sensor_node.h"

constexpr uint8_t PIN_PROBES = D0;  // both probes on one wire, with 4.7 k to 3V3
constexpr uint8_t PIN_BUZZER = D6;  // signal pin of the buzzer board
constexpr uint8_t PIN_DOOR = D7;    // door contact to GND: closed while the magnet is near

constexpr size_t MAX_PROBES = 2;
constexpr uint32_t CONVERSION_MS = 400;  // the DS18B20 needs 375 ms for steps of 0.125 °C

struct Slot {
  uint8_t address[8];
  fridge::Probe probe;
};

OneWire bus(PIN_PROBES);
Slot slots[MAX_PROBES];
fridge::Door door;
fridge::Beeper beeper;
bool converting = false;
uint32_t convertingSince = 0;
uint32_t sampledAt = 0;
bool sampledOnce = false;
bool batteryEmpty = false;
bool measuredAlarm = false;  // what the report that is on its way says
bool toldAlarm = false;      // what the last report that arrived said

// ---------- Probes ----------

void startConversion() {
  // 11 bits, for all probes at once: write the scratchpad (two spare bytes and the resolution)
  if (bus.reset()) {
    bus.skip();
    bus.write(0x4E);
    bus.write(0);
    bus.write(0);
    bus.write(0x5F);
    bus.reset();
    bus.skip();
    bus.write(0x44);
  }
  converting = true;
  convertingSince = millis();
}

// Reads one probe. Returns false if it did not answer properly.
bool readProbe(const uint8_t address[8], int16_t& tenths) {
  uint8_t data[9];
  if (!bus.reset()) return false;
  bus.select(address);
  bus.write(0xBE);
  for (uint8_t& b : data) b = bus.read();
  if (OneWire::crc8(data, 8) != data[8] || data[4] == 0) return false;
  const int16_t raw = static_cast<int16_t>(data[1] << 8 | data[0]);
  if (raw == 0x0550) return false;  // 85 °C: it lost power and has not measured
  tenths = fridge::tenths(raw);
  return true;
}

Slot* slotFor(const uint8_t address[8], const bool found[MAX_PROBES]) {
  for (Slot& s : slots) if (s.probe.used() && !memcmp(s.address, address, 8)) return &s;
  // A new one takes a free place, or that of a probe that has gone.
  for (int pass = 0; pass < 2; pass++) {
    for (size_t i = 0; i < MAX_PROBES; i++) {
      if (pass == 0 ? slots[i].probe.used() : found[i]) continue;
      slots[i].probe = fridge::Probe();
      memcpy(slots[i].address, address, 8);
      return &slots[i];
    }
  }
  return nullptr;
}

fridge::Limits limitsNow() {
  fridge::Limits l;
  l.fridgeHigh = setting(sensorlink::kFridgeHighC) * 10;
  l.fridgeLow = setting(sensorlink::kFridgeLowC) * 10;
  l.freezerHigh = setting(sensorlink::kFreezerHighC) * 10;
  l.delayMs = setting(sensorlink::kAlarmDelayMin) * fridge::kMinute;
  return l;
}

void collect() {
  converting = false;
  const uint32_t now = millis();
  uint8_t addresses[MAX_PROBES][8];
  size_t count = 0;
  bus.reset_search();
  while (count < MAX_PROBES && bus.search(addresses[count])) {
    const uint8_t* a = addresses[count];
    if (a[0] == 0x28 && OneWire::crc8(a, 7) == a[7]) count++;
  }
  // First mark the known ones, so that a new probe does not take the place of one that is there.
  bool found[MAX_PROBES] = {};
  for (size_t n = 0; n < count; n++) {
    for (size_t i = 0; i < MAX_PROBES; i++) if (slots[i].probe.used() && !memcmp(slots[i].address, addresses[n], 8)) found[i] = true;
  }
  bool answered[MAX_PROBES] = {};
  for (size_t n = 0; n < count; n++) {
    int16_t t;
    if (!readProbe(addresses[n], t)) continue;
    Slot* s = slotFor(addresses[n], found);
    if (!s) continue;
    const size_t i = s - slots;
    found[i] = answered[i] = true;
    s->probe.read(t, now, limitsNow());
  }
  for (size_t i = 0; i < MAX_PROBES; i++) {
    if (!answered[i]) slots[i].probe.missed(now);
    slots[i].probe.tick(now);
  }
  sampledAt = now;
  sampledOnce = true;
}

// ---------- Door and buzzer ----------

bool doorClosed() {
  // The pull-up is on for a moment only: through a closed contact it would drain the battery.
  pinMode(PIN_DOOR, INPUT_PULLUP);
  delayMicroseconds(100);
  const bool closed = digitalRead(PIN_DOOR) == LOW;
  pinMode(PIN_DOOR, INPUT_PULLDOWN);  // no current either way, and never floating
  return closed;
}

void beep(int times, uint32_t ms) {
  for (int i = 0; i < times; i++) {
    if (i > 0) delay(120);
    digitalWrite(PIN_BUZZER, BUZZER_ON);
    delay(ms);
    digitalWrite(PIN_BUZZER, !BUZZER_ON);
  }
}

bool temperatureAlarm() {
  for (const Slot& s : slots) if (s.probe.alarm()) return true;
  return false;
}

bool alarmNow() { return temperatureAlarm() || door.alarm(); }

// ---------- What sensor_node.h asks for ----------

void prepareSensor() {
  digitalWrite(PIN_BUZZER, !BUZZER_ON);
  pinMode(PIN_BUZZER, OUTPUT);
  beep(1, 60);  // the buzzer works
}

// Asked every two seconds while the sensor sleeps.
bool reportNow() {
  const uint32_t now = millis();
  if (converting) {
    if (now - convertingSince >= CONVERSION_MS) collect();
  } else if (!sampledOnce || now - sampledAt >= SAMPLE_EVERY_MS) {
    batteryEmpty = readBatteryMv() < BATTERY_STOP_MV;
    if (batteryEmpty) sampledAt = now;  // look again later
    else startConversion();
  }
  if (batteryEmpty) return false;
  if (door.read(doorClosed(), now, setting(sensorlink::kDoorDelayMin) * fridge::kMinute)) beeper.quiet(now);
  const int beeps = beeper.beeps(temperatureAlarm(), door.alarm(), now);
  if (beeps && setting(sensorlink::kBuzzer)) beep(beeps, 150);
  return alarmNow() != toldAlarm;
}

void measure(sensorlink::Report& report, float) {
  // Normally reportNow() has a recent reading. This is for the first round.
  if (converting || !sampledOnce || millis() - sampledAt > 2 * SAMPLE_EVERY_MS) {
    startConversion();
    delay(CONVERSION_MS);
    collect();
  }
  door.read(doorClosed(), millis(), setting(sensorlink::kDoorDelayMin) * fridge::kMinute);

  // The receiver takes the first value as the main one. A probe that has not found its place yet
  // comes after the alarm, or a freezer would be taken for a fridge for good.
  const uint32_t now = millis();
  const auto addTemperatures = [&](fridge::Place place, uint8_t code) {
    for (const Slot& s : slots) if (s.probe.place() == place && s.probe.hasReading(now)) report.values.add(code, s.probe.temperature());
  };
  addTemperatures(fridge::Place::kFridge, sensorlink::kTemperature);
  addTemperatures(fridge::Place::kFreezer, sensorlink::kFreezerTemperature);
  measuredAlarm = alarmNow();
  report.values.add(sensorlink::kAlarm, measuredAlarm);
  addTemperatures(fridge::Place::kUnknown, sensorlink::kTemperature);
  if (door.fitted()) report.values.add(sensorlink::kOpen, door.isOpen());
  const fridge::Place places[] = {fridge::Place::kFridge, fridge::Place::kFreezer};
  for (const fridge::Place place : places) {
    for (const Slot& s : slots) {
      if (s.probe.place() != place || !s.probe.hasSpell()) continue;
      report.values.add(sensorlink::kWarmMinutes, s.probe.spellMinutes());
      report.values.add(sensorlink::kWarmest, s.probe.warmest());
    }
  }
}

void reported(bool delivered) {
  if (delivered) toldAlarm = measuredAlarm;
}

void setup() { beginNode(); }
void loop() { runNode(); }
