"""Fridge monitor board for the shared indoor case. x and y are the case's own (as in case.part.txt)."""
from boardkit import Board, run
b = Board("fridge_monitor", "Fridge and freezer monitor board",
          outline=[(-32.4, 41.7), (-31.2, 41.7, .5), (-31.2, 44.2), (-25.2, 44.2), (-25.2, 41.7, .5), (32.4, 41.7), (32.4, 70.7), (-32.4, 70.7)],
          radius=0.6, holes=[(29.6, 43.9, 2.2), (-21.0, 43.9, 2.2), (-20.2, 59.6, 2.2)],
          texts=[("PROBE 1", -26.9, 69.8, {"size": 0.8})],
          notes=["Pins as in fridge_monitor.ino: D0 probes, D6 buzzer (LOW = on), D7 door contact."])
b.core(xiao=(4.5, 57.0), wio=(23.1, 57.0), rot=0, d0="PROBES", d6="BUZZER", d7="DOOR")
b.battery(plug=(-29.2, 48.0), fet=(19.6, 64.2), res=(24.4, 64.2))
b.radio_caps(c10u=(19.6, 60.4), c100n=(24.4, 60.4))
B = "Temperature probes (DS18B20)"
for ref, x in (("J2", -29.4), ("J3", -18.4)):
    b.jst(ref, "XH", 3, "PROBE " + ("1" if ref == "J2" else "2"), {1: "+3V3", 2: "PROBES", 3: "GND"}, (x, 66.3), 0, {1: "3V", 2: "D", 3: "G"}, B)
b.res("R2", "4.7k", {1: "+3V3", 2: "PROBES"}, (-8.0, 65.6), 90, block=B)
B = "Door contact (optional)"
b.jst("J4", "XH", 2, "DOOR", {1: "DOOR_IN", 2: "GND"}, (-28.4, 55.6), 0, None, B)
b.res("R3", "1k", {1: "DOOR", 2: "DOOR_IN"}, (-26.6, 59.8), 0, block=B)
B = "Buzzer"
b.pnp_switch(2, "BUZZER", "BUZZ+", q=(-8.4, 60.6), rb=(2.2, 51.0), rp=(6.8, 51.0), block=B)
b.add("BZ1", "Device:Buzzer", "Buzzer_Beeper:Buzzer_12x9.5RM7.6", "3V active", {1: "BUZZ+", 2: "GND"}, (-15.8, 51.5), 0, "Active 3 V, 12 x 9.5 mm, pins 7.6 mm", "Active buzzer 3 V, 12 mm, at most 30 mA", B, {1: "+"})
b.add("D1", "Diode:1N4148W", "Diode_SMD:D_SOD-123", "1N4148W", {1: "BUZZ+", 2: "GND"}, (-21.6, 53.2), 90, "1N4148W", "Diode, SOD-123, takes the buzzer coil's kick", B)
run(b)
