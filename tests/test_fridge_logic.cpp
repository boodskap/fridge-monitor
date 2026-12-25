// Runs on a computer: tests/run.sh
#include <cstdio>
#include <cstdlib>
#include "../firmware/fridge_monitor/fridge_logic.h"

using namespace fridge;
static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)

static const Limits limits = {80, 0, -90, 30 * kMinute};

// A probe with a clock: each step is one reading, one minute apart.
struct Bench {
  Probe p;
  uint32_t now;
  explicit Bench(uint32_t start = 0) : now(start) {}
  void hold(int16_t t, int minutes) {
    for (int i = 0; i < minutes; i++) {
      p.read(t, now, limits);
      p.tick(now);
      now += kMinute;
    }
  }
  void silence(int minutes) {
    for (int i = 0; i < minutes; i++) {
      p.missed(now);
      p.tick(now);
      now += kMinute;
    }
  }
};

int main() {
  // DS18B20 numbers from its data sheet
  CHECK(tenths(0x0191) == 251);
  CHECK(tenths(static_cast<int16_t>(0xFF5E)) == -101);
  CHECK(tenths(static_cast<int16_t>(0xFFF8)) == -5);
  CHECK(tenths(0) == 0);

  {  // Putting a probe in a fridge is quiet, and it finds its place
    Bench b;
    b.hold(300, 5);
    CHECK(b.p.place() == Place::kUnknown && !b.p.alarm());
    b.hold(40, 32);
    CHECK(b.p.place() == Place::kFridge && !b.p.alarm());
    // Loading shopping for 25 minutes is no reason to warn
    b.hold(120, 25);
    CHECK(!b.p.alarm() && !b.p.hasSpell());
    b.hold(40, 5);
    // A power cut is
    b.hold(100, 20);
    b.hold(140, 20);
    CHECK(b.p.alarm() && b.p.hasSpell());
    CHECK(b.p.warmest() == 140 && b.p.spellMinutes() == 39);
    // Just inside the limit is not over yet; a little further is
    b.hold(78, 1);
    CHECK(b.p.alarm());
    b.hold(70, 1);
    CHECK(!b.p.alarm());
    CHECK(b.p.hasSpell() && b.p.warmest() == 140 && b.p.spellMinutes() == 40);
    // It is still told for a day
    b.hold(40, 1430);
    CHECK(b.p.hasSpell());
    b.hold(40, 15);
    CHECK(!b.p.hasSpell());
    // Too cold for medicine
    b.hold(-10, 35);
    CHECK(b.p.alarm() && !b.p.hasSpell());
    // A fridge that freezes hard keeps warning instead of turning into a freezer
    b.hold(-120, 35);
    CHECK(b.p.alarm() && b.p.place() == Place::kFridge);
  }
  {  // A freezer, passing through the fridge's range on its way down
    Bench b;
    b.hold(250, 3);
    b.hold(50, 10);
    b.hold(-30, 5);
    CHECK(b.p.place() == Place::kUnknown);
    b.hold(-180, 60);
    CHECK(b.p.place() == Place::kFreezer && !b.p.alarm());
    b.hold(-60, 20);  // defrosting
    CHECK(!b.p.alarm());
    b.hold(-180, 1);
    b.hold(-60, 31);
    CHECK(b.p.alarm() && b.p.warmest() == -60);
    b.hold(-20, 60);
    CHECK(b.p.place() == Place::kFreezer && b.p.warmest() == -20);
  }
  {  // Started in the middle of a power cut: it was never seen cold, and warns after four hours
    Bench b;
    b.hold(150, 239);
    CHECK(!b.p.alarm());
    b.hold(150, 3);
    CHECK(b.p.alarm());
    b.hold(40, 35);
    CHECK(!b.p.alarm());
  }
  {  // A cable that breaks
    Bench b;
    b.hold(40, 40);
    b.silence(5);
    CHECK(!b.p.alarm());
    b.silence(8);
    CHECK(b.p.alarm() && !b.p.hasReading(b.now));
    b.hold(40, 1);
    CHECK(!b.p.alarm() && b.p.hasReading(b.now));
  }
  {  // The clock starting again after 49 days changes nothing
    Bench b(0u - 20 * kMinute);
    b.hold(40, 35);
    CHECK(b.p.place() == Place::kFridge);
    Bench c(0u - 50 * kMinute);
    c.hold(40, 32);
    c.hold(120, 40);
    CHECK(c.p.alarm() && c.p.spellMinutes() == 39);
  }
  {  // The door: no contact fitted, then one
    Door d;
    CHECK(!d.read(false, 0, 3 * kMinute) && !d.fitted() && !d.isOpen());
    d.read(false, 10 * kMinute, 3 * kMinute);
    CHECK(!d.alarm());
    d.read(true, 11 * kMinute, 3 * kMinute);
    CHECK(d.read(false, 12 * kMinute, 3 * kMinute));
    CHECK(!d.read(false, 14 * kMinute, 3 * kMinute) && !d.alarm());
    d.read(false, 15 * kMinute, 3 * kMinute);
    CHECK(d.alarm());
    d.read(false, 16 * kMinute, 0);
    CHECK(!d.alarm());
    d.read(true, 17 * kMinute, 3 * kMinute);
    CHECK(!d.alarm() && !d.isOpen());
  }
  {  // Beeps in a day of warning: every minute, then every ten
    Beeper b;
    int n = 0;
    for (uint32_t t = 0; t < 1440 * kMinute; t += 2000) n += b.beeps(true, false, t) > 0;
    CHECK(n > 150 && n < 165);
    CHECK(b.beeps(false, false, 1441 * kMinute) == 0);
    CHECK(b.beeps(false, true, 1442 * kMinute) == 2);
    CHECK(b.beeps(false, false, 1443 * kMinute) == 0);
    CHECK(b.beeps(true, false, 1444 * kMinute) == 3);
    b.quiet(1445 * kMinute);
    CHECK(b.beeps(true, false, 1500 * kMinute) == 0);
    CHECK(b.beeps(true, true, 1501 * kMinute) == 2);
    CHECK(b.beeps(true, false, 1506 * kMinute) == 3);
  }

  std::printf(failures ? "%d checks failed\n" : "Fridge logic: all checks passed\n", failures);
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
