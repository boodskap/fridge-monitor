# Fridge Monitor

A battery monitor for a home fridge and freezer that you can print and build yourself. It warns when food or medicine is getting too warm, after a power cut, a failed compressor or a door left open.

| Closed, with the two probe stands | Battery pack tipped out to charge |
|---|---|
| ![The monitor closed, next to two probe stands](docs/images/closed.png) | ![The battery pack tipped out of the case](docs/images/pack_out.png) |

The case is 84 × 75 × 24 mm. The probe cables, which leave at the left end, are not drawn.

![Top and bottom of the circuit board](docs/images/pcb.png)

![The board with the radio boards on it](docs/images/pcb_assembled.png)

> [!NOTE]
> This is an open-source prototype, shared for you to build, learn from and improve. The programs are tested on a computer, and trying them on real boards is the next step. Please review the design for your own needs and use it at your own discretion. If you build one, we'd love to hear how it goes.

## What it does

- **Beeps by itself.** In a power cut the receiver and the Wi-Fi are off too, so the monitor decides and beeps on its own battery.
- **Tells you what happened.** When the power is back, it reports how long it was too warm and how warm it got, for a day. That helps you decide what to throw away.
- **Watches a fridge, a freezer or both,** with one or two steel probes. It works out by itself which probe is in the freezer.
- **Warns about an open door** after three minutes, with an optional magnetic contact.
- **Runs for a long time on one charge.** The battery pack snaps out and charges from any USB-C charger. [More below](#battery).
- **Uses the home receiver or LoRaWAN.** It reports to the [LoRa Receiver](https://github.com/boodskap/lora-receiver), which can pass the readings on to [Boodskap](https://boodskap.io), an IoT platform. It can also report to a LoRaWAN gateway. You can switch later without opening it.

Only the thin probes go inside the cabinet. The battery and the radio stay outside, because cold weakens a lithium battery and a steel cabinet blocks radio.

```mermaid
flowchart LR
  P[Probes in fridge and freezer] --> M[Fridge monitor]
  D[Door contact] --> M
  M --> Z[Its own beeper]
  M -- LoRa --> R[Home receiver]
  M -- LoRaWAN --> G[Gateway and network server]
  R -- home Wi-Fi --> S[Boodskap]
  G --> S
```

## How it fits together

![Cutaway of the monitor on top of a fridge, with its probe on a shelf inside](docs/images/cutaway.png)

![Exploded view of the monitor with every printed part and board named](docs/images/exploded.png)

The pictures are drawn from the 3D model and show the version with the [circuit board](#circuit-board). You can also [wire it by hand](#wiring). Small details on the bought boards are simplified, and the magnetic contacts, screws and most wires are not drawn. The case can also go on the fridge's side.

## When it warns

| What | First setting | Beeps |
|---|---|---|
| Fridge above 8 °C | for 30 minutes | 3 |
| Fridge below 0 °C | for 30 minutes | 3 |
| Freezer above −9 °C | for 30 minutes | 3 |
| A probe stops answering | for 10 minutes | 3 |
| Never got cold after it was switched on | for 4 hours | 3 |
| Door open | for 3 minutes | 2 |

It beeps every minute at first (every half minute for the door), and every ten minutes after a quarter of an hour. Opening the door silences a temperature warning for an hour, if you have fitted the door contact. All the limits and the beeper can be changed from the receiver's web page.

The probes measure the air, which warms faster than the food. The 30 minutes keep it quiet while you put shopping away or a freezer defrosts. If yours beeps during a defrost, choose a longer time.

> [!CAUTION]
> For medicine, follow the storage limits on its label. Insulin, for example, is usually kept at 2 to 8 °C and must not freeze, so set the lower limit to 2 °C. This is not a certified medical or vaccine monitor, and a reading in range does not prove that food or medicine is safe.

## Parts and cost

About **₹2,500** for one monitor with two probes, before delivery. Prices were on Indian shops' pages in December 2026, and those marked "est." are our estimates. The home receiver is separate and costs about ₹3,100. One receiver serves all your sensors. The list is for the hand-wired version. The [circuit board](#circuit-board) and its small parts come on top, and we have no price for them yet.

| Part | About ₹ |
|---|---|
| Seeed XIAO nRF52840 with Wio-SX1262 radio and antenna, sold as a kit ([Robocraze](https://robocraze.com/products/seeed-studio-xiao-nrf52840-module-wio-sx1262-kit-for-meshtastic)) | 1,519 |
| 2 × DS18B20 steel probe, 1 m cable ([Robocraze](https://robocraze.com/products/ds18b20-waterproof-digital-thermometer-sensor-probe)). One is enough for a fridge alone | 128 |
| Active buzzer board, 3.3 to 5 V ([Robocraze](https://robocraze.com/products/active-buzzer-module)) | 25 |
| MC-38 door contact with magnet, optional ([Robocraze](https://robocraze.com/products/mc-38-wired-magnetic-house-security-alarm-sensor-for-door-and-windows)) | 32 |
| LiPo cell 103450, 3.7 V 1800 mAh, with protection board, at most 50.5 mm long over everything ([Probots](https://probots.co.in/3-7v-1800mah-lipo-battery-103450-open-ended.html)) | 339 |
| TP4056 charger board, USB-C, with protection: B+, B−, OUT+ and OUT− pads ([Robocraze](https://robocraze.com/products/tp4056-battery-charger-c-type-module-with-protection-1)). Or our own [board with a temperature sensor](https://github.com/boodskap/lora-receiver/tree/main/hardware/battery-pack-pcb), which stops charging when the cell is too hot or cold. Nobody has made or tested that one yet | 18 |
| Magnetic spring contact pair, 2-pin ([Probots](https://probots.co.in/2p-magnetic-spring-loaded-pogo-pin-male-female-connector-socket-2-54-mm-pitch-dip.html)) | 149 |
| Resistors 4.7 kΩ and 1 kΩ | 5 (est.) |
| M2.5 × 8 mm screws: 3 pan head, 4 countersunk | 30 (est.) |
| About 70 g of PETG or ASA filament | 80 (est.) |
| Three M2 × 5 mm screws, only with the circuit board | 10 (est.) |
| Wire, heat-shrink tube, foam and mounting tape, small cable ties, epoxy | 170 (est.) |

> **The battery cell's length:** ask the shop for it or measure it before you buy several: many are 51 to 54 mm and do not fit. Never press, bend or fold a cell to make it fit. If yours is longer, take type 103048 (48 x 30 x 10 mm, about 1500 mAh) or 103040 (40 x 30 x 10 mm, 1200 mAh), also with a protection board. The battery then lasts about a sixth or a third less.

## Printing

> [!TIP]
> Measure the spring contacts, the charger board and the battery cell before you print. Their sellers do not state every size. If yours differ, change `contact_l` and `contact_w` in [`case.part.txt`](hardware/source/case.part.txt) and `board_l` in [`pack.part.txt`](hardware/source/pack.part.txt). The pack is made for a cell of 50 × 34 × 10 mm and leaves about 2 mm above it, because these cells vary and swell a little with age. Do not press in a larger one.

Use PETG or ASA with 4 walls and 0.2 mm layers. Nothing needs supports, and the files already lie the right way up. PLA is not a good choice, because the charger gets warm and the latch bends often. Print one battery pack first and try its latch, because its strength and release were only calculated.

| File in [`hardware/stl`](hardware/stl) | Copies |
|---|---|
| `case.stl`, `lid.stl` | 1 each |
| `pack_shell.stl`, `pack_cover.stl` | 1 each, and 1 more of each for a spare pack |
| `probe_stand.stl` | 1 for each probe |

[`fridge_monitor_plate.3mf`](hardware/fridge_monitor_plate.3mf) holds the parts together, and [`fridge_monitor.step`](hardware/fridge_monitor.step) is for changing them in a CAD program.

## Wiring

![Wiring diagram with every part named](docs/images/wiring.png)

| From | To |
|---|---|
| Battery pack +, − | XIAO BAT+, BAT− pads |
| Probes, red | 3V3 |
| Probes, black | GND |
| Probes, yellow | D0 |
| 4.7 kΩ resistor | Between D0 and 3V3 |
| Buzzer board VCC, GND | 3V3, GND |
| Buzzer board I/O | D6 |
| Door contact, one wire | D7 through 1 kΩ |
| Door contact, other wire | GND |

> [!IMPORTANT]
> **Cut the XIAO's D0 pin before you join the two boards.** By Seeed's board files, the radio board has a button from D0 to GND and a 10 kΩ resistor from D0 to 3V3. Pressing that button would cut off the temperature reading.
>
> 1. D0 is the first pin on the left with the USB socket at the top. Cut it flush with its black strip, so that it can't enter the radio board. If the strip isn't soldered yet, pull that one pin out of it instead.
> 2. Join the boards. With no battery, no USB and nothing else on D0, measure between D0 and 3V3 on the XIAO. If the meter shows about 10 kΩ, the pin still touches.
> 3. Only then solder the D0 wire to the XIAO itself.

The radio board uses D1 to D5 and D8 to D10, so leave those free. The BAT pads are under the XIAO: solder that lead before the radio board covers them. The door contact has to be closed while its magnet is near. Sellers call this type normally closed (NC) or normally open (NO), so check yours with a meter.

## Circuit board

The pictures of the board are [at the top of this page](#fridge-monitor).

The board replaces the wiring above. The radio boards are the same bought ones, and the program does not change. The pictures of the radio boards are simplified.

> [!IMPORTANT]
> This board has been designed and checked on a computer only. Nobody has made or tested one. Have someone qualified review it before you order it.

**Try its shape on paper first.** Print the [paper template](hardware/pcb/fabrication/fridge_monitor_paper_template.pdf) on A4 at 100 % ("Actual size"), check its rulers, stick it on card, cut it out and lay it in the printed case. It shows the outline, the screw holes and the height, not the circuit.

**Differences from the hand wiring.** The buzzer sits on the board, so you don't need the bought buzzer board. A transistor protects the XIAO against a reversed battery. The XIAO and the LoRa board lie side by side, and D0 isn't joined to the LoRa board, so **the D0 pin stays whole**.

**Ordering.** Everything is in [`hardware/pcb`](hardware/pcb): the KiCad 9 project, and in [`fabrication`](hardware/pcb/fabrication) the Gerber files, parts list, placement file, schematic and assembly drawing. Order 2 layers, 1.6 mm, with a lead-free finish. The shop's part numbers are left empty, because we could not check them. Look at the maker's preview for each part's direction. Measure your radio kit first: the height of its sockets and pins is our estimate. Also compare the pins of your buzzer and of the SS8550 transistor with the parts list.

| Socket | What plugs in |
|---|---|
| J1, JST PH, 2 pins | The lead from the case's battery contacts. The board shows + and − |
| J2 and J3, JST XH, 3 pins | Probes: 3V red, D yellow, G black. One probe can go in either |
| J4, JST XH, 2 pins | Door contact, either way round. Its 1 kΩ resistor is on the board |

**Putting it together.** These steps replace steps 3 and 4 [below](#putting-it-together).

1. Solder the small parts, or have the board maker do it. Then solder the sockets and the buzzer.
2. Solder a short stiff wire to each BAT pad under the XIAO, standing straight down. Put the XIAO on with these wires through the two inner holes, plus to plus. Check that they touch nothing else, solder the 14 pins and the two wires, and cut them short.
3. Solder two 1 × 7 pin rows for the LoRa board. Plug it on **face down, with its button at the end marked BUTTON**. The wrong way round puts the supply on the wrong pins. Fit the antenna.
4. Before any power, check with a meter that BAT+ and GND, 3V3 and GND, and 5V and GND are not joined.
5. Power it from USB only and load the program. Then take USB off.
6. Screw the board onto the three posts in the case with **M2 × 5 mm screws**. Longer ones can come through the floor. Plug in the probes and the door contact, and screw on the lid at the end.
7. Check plus and minus of the battery lead with a meter, and only then plug it into J1.

The next step toward a product is one board with its own certified radio module.

## Loading the firmware

The program loads from the Arduino IDE over USB-C. **Fit the antenna before you power the radio.**

1. In Preferences, add this board address: `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
2. In Boards Manager, install **Seeed nRF52 Boards**. In Library Manager, install **RadioLib 8.0.0** and **OneWire 2.3.8**. OneWire prints a "fallback mode" warning for this board, which is expected.
3. Open `firmware/fridge_monitor`, choose **Seeed XIAO nRF52840**, and upload. If the port does not appear, press the reset button twice quickly.

**Then give it the key of your home.** Until then it speaks with a key that is published in this repository, so anybody could pose as your sensor. On the receiver's page, open **Add a sensor** and press **Show the line**. With the sensor on USB, open the Serial Monitor, with line ending "New Line", send that line, and close the Serial Monitor again. You can do this now, before you close the case.

It should beep once when it starts. If it beeps all the time instead, your buzzer board works the other way round: change `BUZZER_ON` in `config.h` to `HIGH`.

## Putting it together

First load the firmware and try everything on the table.

![Inside of the case with the circuit board: cable holes in the left end wall, then sockets, buzzer, XIAO and LoRa board](docs/images/inside.png)

The steps are for hand wiring. With the [circuit board](#circuit-board), its own steps replace steps 3 and 4.

1. Glue the spring half of the contacts into the case's tower, with its wires led out through the opening.
2. Bring the cables in through the three holes in the end wall. Put a cable tie round each one just inside the wall, so that it cannot be pulled out.
3. Lay the buzzer board across the two posts near the cable holes, with foam tape under it, facing up toward the slots in the lid.
4. Cut the D0 pin and check it as described under [Wiring](#wiring). Solder everything as in the wiring diagram, insulate every joint, and stick in the radio. Keep the antenna flat along a side wall, away from the fridge's steel. Screw on the lid.
5. Wire the pack: cell red to B+, black to B−, OUT+ and OUT− to the flat half of the contacts. Keep the cell's bare wires apart all the time, and do not solder onto the cell itself. Hold the cell with one strip of thin foam tape, so that it has room to swell a little.
6. **Before you glue the pack's contacts, check with a meter that plus meets plus, and that the magnets attract.** Let this half find its place on the other one, and then glue it. Screw on the pack's cover.
7. Put the pack's two tabs into the slots, and press the other end down until it clicks. The monitor beeps once.
8. Slide the probes into their stands and put them on a middle shelf, away from the walls and the fan. Cable ties hold a stand on a wire shelf.
9. Stick the case to the top or the side of the fridge with strong mounting tape across its whole underside, away from hot parts. On a wall or a cupboard beside it, use all four screw holes: two 4 mm pan head screws behind the pack, and two 3.5 mm countersunk screws at the ends of the electronics bay, put in before the electronics. With only the two behind the pack, a pull at the lid can crack the floor. The door contact goes on the cabinet and its magnet on the door, less than 15 mm apart when closed.

## Setting it up

1. Set up the [LoRa Receiver](https://github.com/boodskap/lora-receiver) and open its web page. The monitor has its own card there.
2. Put the probes in while the fridge and the freezer are already cold, and the monitor on its battery. A probe that falls below −8 °C is taken for the freezer's at once. The fridge's is recognised after half an hour within its limits, and warnings start from then.
3. Open the card's settings to give it a name and to change its limits.

If you move a probe from the freezer to the fridge, take the battery pack out for a moment, so that the monitor starts afresh.

It reports every half hour, and at once when a warning starts or ends:

| Name | Meaning |
|---|---|
| `temperature_c` | the fridge |
| `freezer_temperature_c` | the freezer |
| `alarm` | whether something is wrong |
| `open` | the door, once the contact has been seen closed |
| `warm_min`, `warmest_c` | how long the latest warm spell lasted and its highest temperature, for a day after it. If the fridge and the freezer both had one, the freezer's are `warm_2_min` and `warmest_2_c` |
| `battery_mv`, `battery_low` | its battery |

### Settings

| Name | First value | Meaning |
|---|---|---|
| `period_s` | 1800 | Time between reports |
| `fridge_high_c`, `fridge_low_c` | 8, 0 | Limits of the fridge |
| `freezer_high_c` | −9 | Limit of the freezer |
| `alarm_delay_min` | 30 | How long outside a limit before it warns |
| `door_delay_min` | 3 | How long the door may stay open, 0 for no warning |
| `buzzer` | 1 | 0 for no beeps |

Change them on the receiver's web page, over LoRaWAN, or by USB: connect the XIAO, open the Arduino IDE's Serial Monitor with line ending "New Line", and type `help`. Closing the Serial Monitor starts the monitor again.

## Using a LoRaWAN gateway

You need a LoRaWAN gateway in range and a network server, such as The Things Stack or ChirpStack 4. The firmware is set to India's IN865 band.

1. Over USB, type `show` to see the DevEUI. Register it on your network server as an OTAA device, Class A, LoRaWAN 1.0.4 with regional parameters RP002-1.0.4, and then type:
   ```
   joineui 0000000000000000
   appkey  <the 32 digits from the network server>
   link lorawan
   ```
2. Paste [`lorawan/payload_formatter.js`](lorawan/payload_formatter.js) into the network server, for uplinks and downlinks.
3. To change a setting, send a downlink on port 1, such as `{"fridge_low_c": 2}`. `{"link": "receiver"}` goes back to the home receiver.

A gateway with mains power is off in a power cut too. The monitor beeps all the same.

## Battery

**Expected life: a little over a year on one charge.** This is a calculation and not a measurement. It takes about 3 mAh a day, half of it the cell's own loss, from about 1500 usable mAh, with a measurement every 2 minutes and a report every half hour. Long warnings, a weak radio link and a hot kitchen shorten it.

There is no solar panel, because kitchens are too dark for one. To charge:

1. Press the button at the pack's end toward the pack, and lift that end out. The cables and probes stay where they are.
2. Plug a standard USB-C cable and charger into the pack. It takes two to three hours.
3. Tabs in first, then press the other end down until it clicks.

The monitor does not watch anything while the pack is out. A second pack avoids that gap, or you can charge the pack in place. The receiver says when the battery is low. It cannot show that the pack is charging: the light on the charger board does that.

> [!WARNING]
> - Charge where you can see it, on a hard surface, at room temperature. The charger gets warm, so keep its slots open.
> - Do not carry a loose pack with keys or coins. Its contacts are live.
> - Some of these charger boards do not charge from a USB-C to USB-C cable. A USB-A to USB-C cable works.

## Limits and cautions

- **You have to hear it.** The beeper is small, and nobody hears it in an empty house. Messages need the receiver, its power and your internet.
- **A restart forgets.** After the battery pack was out, a freezer that has already warmed up is not recognised. The monitor then warns after four hours without cold.
- **Accuracy.** The DS18B20's maker states ±0.5 °C from −10 to 85 °C, and less accuracy below that. Many probes sold cheaply hold copies of the chip. Check yours in a glass of melting ice, which should read about 0 °C.
- **The door seal.** Lead the cable through at the hinge side and check that the seal closes round it. A gap lets in damp air and makes frost.
- **Battery.** Do not use a swollen, dented or unprotected cell, stop using a pack whose cover no longer sits flat, and keep the pack out of the fridge and the freezer.
- **Food.** The printed stand is not certified for contact with food.
- **Privacy.** Readings to the home receiver are signed, so they cannot be forged without your key, but they are not encrypted. LoRaWAN encrypts them.
- **Radio rules.** The home link uses 865.4 MHz, in India's licence-exempt 865 to 868 MHz band. Other countries have other rules. Selling these units would need equipment type approval.

## Packaging

![The open box from above, with the fridge monitor and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 230 x 220 x 75 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide, with notes on sending the battery. It is a design: nothing has been cut or drop-tested yet.

## In this repository

| Folder | What is in it |
|---|---|
| [`firmware/fridge_monitor`](firmware/fridge_monitor) | The program. `fridge_monitor.ino` and `fridge_logic.h` are about fridges. `sensor_node.h` and `sensor_link.h` are shared with other sensor products and come from the [receiver's repository](https://github.com/boodskap/lora-receiver) |
| [`lorawan`](lorawan) | Payload formatter for The Things Stack and ChirpStack |
| [`hardware`](hardware) | STL, 3MF and STEP files, the source of the 3D model in `source`, and the circuit board in `pcb` |
| [`docs`](docs) | Wiring diagram and pictures |
| [`tests`](tests) | Checks that need no hardware: `tests/run.sh` |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide |

## License

[MIT](LICENSE). The 3D models of the board's standard parts come from KiCad's library (CC BY-SA 4.0 with an exception for designs). The program uses [RadioLib](https://github.com/jgromes/RadioLib) and [OneWire](https://github.com/PaulStoffregen/OneWire), which have MIT-style licenses too.
