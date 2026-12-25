// Runs the sketch itself against pretend probes, door and buzzer. Runs on a computer: tests/run.sh
#include <cstdio>
#include <cstdlib>

#include "fridge_monitor.ino"

uint32_t fakeMs = 0;
bool fakeDoorClosed = false;
int fakeBeeps = 0;
uint16_t fakeBatteryMv = 4000;
std::vector<FakeProbe> fakeProbes;
void digitalWrite(uint8_t pin, uint8_t level) { fakeBeeps += pin == PIN_BUZZER && level == BUZZER_ON; }

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)

static FakeProbe probe(uint8_t number, float celsius) {
  FakeProbe p;
  const uint8_t a[8] = {0x28, number, 1, 2, 3, 4, 5, 0};
  memcpy(p.address, a, 8);
  p.address[7] = OneWire::crc8(a, 7);
  p.raw = static_cast<int16_t>(celsius * 16);
  return p;
}
static void set(size_t i, float celsius) { fakeProbes[i].raw = static_cast<int16_t>(celsius * 16); }

static int earlyReports = 0;
static bool receiverThere = true;
static sensorlink::Report round() {
  sensorlink::Report r;
  measure(r, 25);
  reported(receiverThere);
  return r;
}
// Sleeps as sensor_node.h does. The report of an early wake is sent at once.
static void sleepMinutes(uint32_t minutes) {
  const uint32_t start = millis();
  while (millis() - start < minutes * 60000) {
    if (reportNow()) {
      earlyReports++;
      round();
    }
    delay(2000);
  }
}

int main() {
  // On the bus the freezer's probe comes first; both are warm from the shop
  fakeProbes = {probe(1, 28), probe(2, 28)};
  setup();
  CHECK(fakeBeeps == 1);
  sensorlink::Report r = round();
  // Before they have found their places the alarm comes first, and nothing is wrong
  CHECK(r.values.list[0].code == sensorlink::kAlarm && r.values.list[0].value == 0);
  CHECK(r.values.count == 3 && r.values.list[1].code == sensorlink::kTemperature && r.values.list[1].value == 280);

  set(0, -18.5f);
  set(1, 4);
  fakeDoorClosed = true;
  sleepMinutes(40);
  r = round();
  CHECK(r.values.list[0].code == sensorlink::kTemperature && r.values.list[0].value == 40);
  CHECK(r.values.list[1].code == sensorlink::kFreezerTemperature && r.values.list[1].value == -185);
  CHECK(r.values.get(sensorlink::kAlarm, 9) == 0 && r.values.get(sensorlink::kOpen, 9) == 0);
  CHECK(!r.values.find(sensorlink::kWarmest));
  CHECK(fakeBeeps == 1 && earlyReports == 0);

  // The door is left open: a warning after three minutes, told at once, and once more when it ends
  fakeDoorClosed = false;
  sleepMinutes(2);
  CHECK(fakeBeeps == 1);
  sleepMinutes(2);
  CHECK(fakeBeeps >= 3 && earlyReports == 1);
  CHECK(round().values.get(sensorlink::kOpen, 0) == 1);
  fakeDoorClosed = true;
  sleepMinutes(1);
  CHECK(earlyReports == 2);

  // A power cut: the receiver is off too, so the monitor has to beep by itself
  receiverThere = false;
  fakeBeeps = 0;
  set(1, 12.5f);
  sleepMinutes(25);
  CHECK(fakeBeeps == 0);
  sleepMinutes(10);
  CHECK(fakeBeeps >= 9);
  // The power comes back, and the receiver hears what happened
  receiverThere = true;
  sleepMinutes(1);
  set(1, 4);
  sleepMinutes(10);
  r = round();
  CHECK(r.values.get(sensorlink::kAlarm, 9) == 0);
  CHECK(r.values.get(sensorlink::kWarmest, 0) == 125);
  CHECK(r.values.get(sensorlink::kWarmMinutes, 0) >= 30);
  CHECK(r.values.count <= sensorlink::kMaxValues);

  // The fridge's probe stops answering: the freezer must not be shown in its place
  fakeProbes[1].damaged = true;
  sleepMinutes(15);
  r = round();
  CHECK(!r.values.find(sensorlink::kTemperature) && r.values.get(sensorlink::kAlarm, 0) == 1);
  CHECK(r.values.get(sensorlink::kFreezerTemperature, 0) == -185);
  // A new probe takes its place
  fakeProbes[1] = probe(9, 4);
  sleepMinutes(40);
  r = round();
  CHECK(r.values.get(sensorlink::kTemperature, 0) == 40 && r.values.get(sensorlink::kAlarm, 9) == 0);

  // An empty battery is left alone: no beeps and no early reports
  fakeBatteryMv = 3200;
  set(1, 20);
  fakeBeeps = earlyReports = 0;
  sleepMinutes(60);
  CHECK(fakeBeeps == 0 && earlyReports == 0);

  std::printf(failures ? "%d checks failed\n" : "Sketch: all checks passed\n", failures);
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
